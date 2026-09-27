#include "GameOver.h"

#include <iostream>
#include <SFML/Window.hpp> // sf::Mouse

#include "common/GameConfig.h"
#include "ui/TextTexture.h"
#include "ui/ViewUtil.h"
#include "common/GamePaths.h"

GameOver::GameOver() {
    // —— GAME OVER 图（124×80），放大后居中 ——
    if (overTexture.loadFromFile(GamePaths::resolve("img/ui/gameoverBig.png"))) {
        overTexture.setSmooth(false); // 像素风，不插值
        overSprite.setTexture(overTexture);
        const float scale = 5.f; // 124×80 → 620×400
        overSprite.setScale(scale, scale);
        const sf::Vector2u size = overTexture.getSize();
        overSprite.setOrigin(static_cast<float>(size.x) / 2.f, static_cast<float>(size.y) / 2.f);
        overSprite.setPosition(GameConfig::WINDOW_WIDTH / 2.f, GameConfig::WINDOW_HEIGHT * 0.42f);
    } else {
        std::cerr << "GAME OVER 图片加载失败" << std::endl;
    }

    // —— 中文提示（GDI+ 渲染成纹理）——
    hintTexture = makeTextTexture("点击屏幕任意位置 / 按回车键 返回主菜单", 36, sf::Color(230, 230, 230));
    if (hintTexture.getSize().x > 0) {
        hintSprite.setTexture(hintTexture);
        hintSprite.setOrigin(static_cast<float>(hintTexture.getSize().x) / 2.f,
                             static_cast<float>(hintTexture.getSize().y) / 2.f);
        hintSprite.setPosition(GameConfig::WINDOW_WIDTH / 2.f, GameConfig::WINDOW_HEIGHT * 0.72f);
    }

    // —— 半透明遮罩：压暗下面冻结的游戏画面 ——
    overlay.setSize(sf::Vector2f(GameConfig::WINDOW_WIDTH, GameConfig::WINDOW_HEIGHT));
    overlay.setFillColor(sf::Color(0, 0, 0, 190));
}

int GameOver::run(sf::RenderWindow& window) {
    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return EXIT;
            }
            // 点击屏幕任意位置 → 返回开始菜单
            if (event.type == sf::Event::MouseButtonPressed) {
                return RESTART;
            }
            // Enter / 空格 / Esc → 返回开始菜单
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Enter ||
                    event.key.code == sf::Keyboard::Space ||
                    event.key.code == sf::Keyboard::Escape) {
                    return RESTART;
                }
            }
        }
        ViewUtil::apply(window); // 逻辑坐标适配
        draw(window);
        window.display();
    }
    return EXIT;
}

void GameOver::draw(sf::RenderWindow& window) {
    window.draw(overlay); // 遮罩（不清屏，保留底下最后一帧游戏画面）
    if (overTexture.getSize().x > 0) window.draw(overSprite);
    if (hintTexture.getSize().x > 0) window.draw(hintSprite);
}
