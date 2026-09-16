#include "Victory.h"

#include "common/GameConfig.h"
#include "ui/TextTexture.h"
#include "ui/ViewUtil.h"

Victory::Victory() {
    titleTexture = makeTextTexture("全部通关！", 120, sf::Color(255, 214, 90));
    subtitleTexture = makeTextTexture("ALL LEVELS CLEARED", 40, sf::Color(180, 180, 180));
    hintTexture = makeTextTexture("点击屏幕任意位置 / 按回车键 返回主菜单", 36, sf::Color(230, 230, 230));

    overlay.setSize(sf::Vector2f(GameConfig::WINDOW_WIDTH, GameConfig::WINDOW_HEIGHT));
    overlay.setFillColor(sf::Color(0, 0, 0, 200));
}

int Victory::run(sf::RenderWindow& window, int totalScore, int f1Used) {
    // 分数 / 后门次数每次通关都不同，运行时现生成（只生成一次，不是每帧）
    scoreTexture = makeTextTexture("总积分  " + std::to_string(totalScore), 64, sf::Color::White);
    f1Texture = (f1Used > 0)
                ? makeTextTexture("本局使用了 " + std::to_string(f1Used) + " 次 F1 跳关", 32,
                                  sf::Color(255, 150, 80))
                : sf::Texture();

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return EXIT;
            }
            if (event.type == sf::Event::MouseButtonPressed) return RESTART;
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

void Victory::draw(sf::RenderWindow& window) {
    window.draw(overlay); // 遮罩（不清屏，保留底下最后一帧游戏画面）

    const float cx = GameConfig::WINDOW_WIDTH / 2.f;

    // 用法与 Menu::drawCentered / GameOver 一致：每换一张纹理都要 setTexture(tex, true)
    auto drawCentered = [&](const sf::Texture& tex, float cy) {
        if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
        sprite.setTexture(tex, true);
        sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                      static_cast<float>(tex.getSize().y) / 2.f));
        sprite.setPosition(sf::Vector2f(cx, cy));
        window.draw(sprite);
    };

    drawCentered(titleTexture, GameConfig::WINDOW_HEIGHT * 0.30f);
    drawCentered(subtitleTexture, GameConfig::WINDOW_HEIGHT * 0.40f);
    drawCentered(scoreTexture, GameConfig::WINDOW_HEIGHT * 0.54f);
    drawCentered(f1Texture, GameConfig::WINDOW_HEIGHT * 0.63f);
    drawCentered(hintTexture, GameConfig::WINDOW_HEIGHT * 0.78f);
}
