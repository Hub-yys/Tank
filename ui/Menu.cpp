#include "Menu.h"

#include <iostream>
#include <SFML/Window.hpp> // sf::Mouse（鼠标悬停/点击检测）

#include "audio/Audio.h"
#include "common/GameConfig.h"
#include "ui/TextTexture.h"
#include "ui/ViewUtil.h"


// 菜单项纵向布局参数：首项中心 30% 高，间距 7% 高（与 draw 保持一致）
static float itemFirstY() { return GameConfig::WINDOW_HEIGHT * 0.30f; }
static float itemStepY() { return GameConfig::WINDOW_HEIGHT * 0.07f; }
static float itemCenterX() { return GameConfig::WINDOW_WIDTH / 2.f; }

float Menu::getItemCenterY(size_t i) const {
    return itemFirstY() + static_cast<float>(i) * itemStepY();
}

Menu::Config Menu::mainMenuConfig() {
    Config cfg;
    cfg.title = "坦克大战";
    cfg.subtitle = "TANK WAR";
    cfg.controlHint = "↑↓ / W S 选择    鼠标悬停选中    回车 / 空格 / 左键 确认    Esc 退出";
    // 除"开始游戏""加载游戏""地图编辑""关卡设计""设置""退出游戏"外，其余功能暂未开放
    cfg.items = {
            {"开始游戏", START_GAME},
            {"加载游戏", LOAD_GAME},
            {"地图编辑", MAP_EDITOR},
            {"关卡设计", LEVEL_DESIGN},
            {"操作说明", NONE},
            {"设置",     SETTINGS},
            {"退出游戏", EXIT},
    };
    return cfg;
}

Menu::Menu() : Menu(mainMenuConfig()) {
}

Menu::Menu(Config cfg) : config(std::move(cfg)) {
    build();
}

void Menu::build() {
    // —— 大标题：红色，致敬经典坦克大战标题风格（黑底红字）——
    titleTexture = makeTextTexture(config.title, 130, sf::Color(232, 60, 50));

    // —— 英文副标题 ——
    subtitleTexture = makeTextTexture(config.subtitle, 36, sf::Color(180, 180, 180));

    // —— 菜单项：未选中白色 / 选中红色 + ">" 前缀（字号略大）——
    const sf::Color itemColor(220, 220, 220);
    const sf::Color selectedColor(232, 60, 50);
    itemTextures.clear();
    itemSelectedTextures.clear();
    for (const auto& item : config.items) {
        itemTextures.push_back(makeTextTexture(item.text, 50, itemColor));
        itemSelectedTextures.push_back(makeTextTexture("> " + item.text, 56, selectedColor));
    }

    // —— 计算每个菜单项的鼠标命中区：以选中纹理（最宽）为准，居中，供悬停/点击检测 ——
    itemHitRects.clear();
    for (size_t i = 0; i < itemSelectedTextures.size(); ++i) {
        const sf::Vector2u s = itemSelectedTextures[i].getSize();
        itemHitRects.emplace_back(itemCenterX() - static_cast<float>(s.x) / 2.f,
                                  getItemCenterY(i) - static_cast<float>(s.y) / 2.f,
                                  static_cast<float>(s.x), static_cast<float>(s.y));
    }

    // —— 底部提示（选择未开放功能时显示；内容变化时才重新生成纹理）——
    hintTexture = makeTextTexture("", 34, sf::Color(255, 150, 80));

    // —— 底部操作说明 ——
    controlHintTexture = makeTextTexture(config.controlHint, 28, sf::Color(150, 150, 150));
}

int Menu::run(sf::RenderWindow& window) {
    if (config.items.empty()) return EXIT;

    sf::Clock clock; // 菜单自身的帧计时器
    while (window.isOpen()) {
        float dateTime = clock.restart().asSeconds();
        if (dateTime > 0.05f) dateTime = 0.05f; // 与主循环一致，限制最大步长
        if (hintTimer > 0.f) hintTimer -= dateTime; // 提示倒计时

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return EXIT;
            }
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) {
                    selectedIndex = (selectedIndex - 1 + static_cast<int>(config.items.size())) %
                                    static_cast<int>(config.items.size());
                } else if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                    selectedIndex = (selectedIndex + 1) % static_cast<int>(config.items.size());
                } else if (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) {
                    if (config.items[selectedIndex].action != NONE) {
                        Audio::instance().play(Audio::Click);
                        return config.items[selectedIndex].action; // 已实现的功能
                    }
                    // 未开放功能：显示提示，不退出菜单
                    hintText = "「" + config.items[selectedIndex].text + "」功能暂未开放";
                    hintTimer = 1.5f;
                } else if (event.key.code == sf::Keyboard::Escape) {
                    // closeOnEscape=false 的菜单（游戏内的「暂停」）用 Esc 表示"继续游戏"，
                    // 这里只把 EXIT 交回去，关不关窗口由调用方决定
                    if (config.closeOnEscape) window.close();
                    return EXIT;
                }
            }
            // 左键点击：命中哪个菜单项就确认哪个
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f m = ViewUtil::mousePosition(window); // 逻辑坐标（全屏下也不会点偏）
                for (size_t i = 0; i < itemHitRects.size(); ++i) {
                    if (itemHitRects[i].contains(m)) {
                        selectedIndex = static_cast<int>(i);
                        if (config.items[i].action != NONE) {
                            Audio::instance().play(Audio::Click);
                            return config.items[i].action;
                        }
                        hintText = "「" + config.items[i].text + "」功能暂未开放";
                        hintTimer = 1.5f;
                        break;
                    }
                }
            }
        }

        // —— 鼠标悬停选中：鼠标移到某个菜单项上即切换选中 ——
        {
            const sf::Vector2f m = ViewUtil::mousePosition(window); // 逻辑坐标
            for (size_t i = 0; i < itemHitRects.size(); ++i) {
                if (itemHitRects[i].contains(m)) {
                    if (static_cast<int>(i) != selectedIndex) selectedIndex = static_cast<int>(i);
                    break;
                }
            }
        }

        // 提示文字变化时重新生成纹理
        if (!hintText.empty() && hintText != renderedHintText) {
            hintTexture = makeTextTexture(hintText, 34, sf::Color(255, 150, 80));
            renderedHintText = hintText;
        }

        ViewUtil::apply(window);        // 逻辑坐标适配（窗口/全屏切换后自动跟上）
        window.clear(sf::Color::Black); // 纯黑背景，极简风格
        draw(window);
        window.display();
    }
    return EXIT; // 窗口被关闭则退出
}

void Menu::draw(sf::RenderWindow& window) {
    const float cx = GameConfig::WINDOW_WIDTH / 2.f;

    drawCentered(window, titleTexture, cx, GameConfig::WINDOW_HEIGHT * 0.14f);
    drawCentered(window, subtitleTexture, cx, GameConfig::WINDOW_HEIGHT * 0.21f);

    // —— 菜单项：选中项用红色纹理（带 ">" 前缀），未选中用白色纹理 ——
    for (size_t i = 0; i < itemTextures.size(); ++i) {
        const bool selected = (static_cast<int>(i) == selectedIndex);
        const sf::Texture& tex = selected ? itemSelectedTextures[i] : itemTextures[i];
        drawCentered(window, tex, itemCenterX(), getItemCenterY(i));
    }

    // —— 底部提示（未开放功能被选中时短暂显示）——
    if (hintTimer > 0.f && hintTexture.getSize().x > 0) {
        drawCentered(window, hintTexture, cx, GameConfig::WINDOW_HEIGHT - 90.f);
    }

    drawCentered(window, controlHintTexture, cx, GameConfig::WINDOW_HEIGHT - 40.f);
}

void Menu::drawCentered(sf::RenderWindow& window, const sf::Texture& texture, float centerX, float centerY) {
    if (texture.getSize().x == 0 || texture.getSize().y == 0) return; // 纹理生成失败则跳过
    // resetRect=true：同一个精灵反复换纹理时必须重置纹理矩形，
    // 否则会沿用上一张纹理的宽高（字号不同的菜单项会画错大小）
    sprite.setTexture(texture, true);
    const sf::Vector2u size = texture.getSize();
    sprite.setOrigin(sf::Vector2f(static_cast<float>(size.x) / 2.f, static_cast<float>(size.y) / 2.f));
    sprite.setPosition(sf::Vector2f(centerX, centerY));
    window.draw(sprite);
}
