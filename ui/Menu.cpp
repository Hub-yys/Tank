#include "Menu.h"

#include <iostream>
#include <SFML/Window.hpp> // sf::Mouse（鼠标悬停/点击检测）

#include "audio/Audio.h"
#include "common/GameConfig.h"
#include "common/GamePaths.h"
#include "ui/TextTexture.h"
#include "ui/ViewUtil.h"


// 菜单项水平位置（所有菜单都是居中一列）
static float itemCenterX() { return GameConfig::WINDOW_WIDTH / 2.f; }

// 加载一张开始界面用的图（路径相对资源根）。失败就留空纹理，
// 绘制那边会自动跳过背景 / 退回文字标题，不至于开不了游戏
static void loadArt(sf::Texture& texture, const std::string& relPath) {
    if (relPath.empty()) return;
    const std::string full = GamePaths::resolve(relPath);
    if (!texture.loadFromFile(full)) {
        std::cerr << "开始界面图片加载失败: " << full << std::endl;
    }
}

bool Menu::hasTitleArt() const {
    return titleArtTexture.getSize().x > 0;
}

// 标题换成插画后整块内容要往下让：首项 30% → 47%，间距 7% → 6.2%
// （7 个菜单项时底边落在 84% 高，离底部提示还留着空档）
float Menu::itemFirstY() const {
    return GameConfig::WINDOW_HEIGHT * (hasTitleArt() ? 0.47f : 0.30f);
}

float Menu::itemStepY() const {
    return GameConfig::WINDOW_HEIGHT * (hasTitleArt() ? 0.062f : 0.07f);
}

float Menu::getItemCenterY(size_t i) const {
    return itemFirstY() + static_cast<float>(i) * itemStepY();
}

Menu::Config Menu::mainMenuConfig() {
    Config cfg;
    cfg.title = "坦克大战";                       // 仅作图片加载失败时的兜底
    cfg.backgroundImage = "img/ui/menu-bg.png";    // 夜空 + 城墙剪影
    cfg.titleImage = "img/ui/menu-title.png";      // 三辆坦克对峙的像素插画
    cfg.subtitle = "TANK WAR";
    cfg.controlHint = "↑↓ / W S 选择    鼠标悬停选中    回车 / 空格 / 左键 确认    Esc 退出";
    // 除"开始游戏""加载游戏""地图编辑""关卡设计""设置""退出游戏"外，其余功能暂未开放
    cfg.items = {
            {"开始游戏", START_GAME},
            {"加载游戏", LOAD_GAME},
            {"地图编辑", MAP_EDITOR},
            {"关卡设计", LEVEL_DESIGN},
            {"操作说明", HELP},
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
    //    配了插画时这张文字纹理只是兜底，绘制时不会用到
    titleTexture = makeTextTexture(config.title, 130, sf::Color(232, 60, 50));

    // —— 开始界面美术：整屏背景 + 标题插画（由 tools/make_menu_art.py 生成）——
    loadArt(backgroundTexture, config.backgroundImage);
    loadArt(titleArtTexture, config.titleImage);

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

    // —— 整屏背景（配了才画；按逻辑尺寸铺满。底图是照旧的 2300×1320 画的，
    //     现在的逻辑尺寸是 2250×1320，横向压掉 2%，肉眼看不出来）——
    if (backgroundTexture.getSize().x > 0 && backgroundTexture.getSize().y > 0) {
        sf::Sprite bg(backgroundTexture);
        bg.setScale(GameConfig::WINDOW_WIDTH / static_cast<float>(backgroundTexture.getSize().x),
                    GameConfig::WINDOW_HEIGHT / static_cast<float>(backgroundTexture.getSize().y));
        window.draw(bg);
    }

    // —— 标题：有插画就用插画，否则退回那行红字 ——
    if (hasTitleArt()) {
        drawCentered(window, titleArtTexture, cx, GameConfig::WINDOW_HEIGHT * 0.19f);
        drawCentered(window, subtitleTexture, cx, GameConfig::WINDOW_HEIGHT * 0.395f);
    } else {
        drawCentered(window, titleTexture, cx, GameConfig::WINDOW_HEIGHT * 0.14f);
        drawCentered(window, subtitleTexture, cx, GameConfig::WINDOW_HEIGHT * 0.21f);
    }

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

    drawCentered(window, controlHintTexture, cx, GameConfig::WINDOW_HEIGHT - 74.f);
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
