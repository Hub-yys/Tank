#include "Toast.h"

#include <algorithm>

#include "common/GameConfig.h"
#include "ui/TextTexture.h"

Toast::Toast() {
    overlay.setSize(sf::Vector2f(GameConfig::WINDOW_WIDTH, GameConfig::WINDOW_HEIGHT));
    overlay.setPosition(sf::Vector2f(0.f, 0.f));
    overlay.setFillColor(sf::Color(0, 0, 0, 170)); // 压暗背景，让提示更醒目

    border.setFillColor(sf::Color::Transparent);
    border.setOutlineThickness(5.f);

    hintTexture = makeTextTexture("回车 / 空格 / 点击 关闭        3.5 秒后自动关闭", 28,
                                  sf::Color(170, 170, 170));
}

void Toast::show(const std::string& text, bool ok) {
    success = ok;
    timer = AUTO_HIDE_SECONDS;

    const sf::Color textColor = ok ? sf::Color(150, 240, 150) : sf::Color(255, 140, 130);
    textTexture = makeTextTexture(text, 44, textColor);

    const float boxW = std::max(900.f, static_cast<float>(textTexture.getSize().x) + 160.f);
    const float boxH = static_cast<float>(textTexture.getSize().y) + 170.f;
    const float cx = GameConfig::WINDOW_WIDTH / 2.f;
    const float cy = GameConfig::WINDOW_HEIGHT / 2.f;

    box.setSize(sf::Vector2f(boxW, boxH));
    box.setPosition(sf::Vector2f(cx - boxW / 2.f, cy - boxH / 2.f));
    box.setFillColor(sf::Color(24, 24, 24, 245));

    border.setSize(sf::Vector2f(boxW, boxH));
    border.setPosition(sf::Vector2f(cx - boxW / 2.f, cy - boxH / 2.f));
    border.setOutlineColor(ok ? sf::Color(90, 200, 100) : sf::Color(230, 80, 70));
}

void Toast::dismiss() {
    timer = 0.f;
}

void Toast::update(float dt) {
    if (timer <= 0.f) return;
    timer -= dt;
    if (timer < 0.f) timer = 0.f;
}

void Toast::draw(sf::RenderWindow& window) {
    if (!visible()) return;

    window.draw(overlay);
    window.draw(box);
    window.draw(border);

    const float cx = GameConfig::WINDOW_WIDTH / 2.f;
    const float cy = GameConfig::WINDOW_HEIGHT / 2.f;

    if (textTexture.getSize().x > 0) {
        sprite.setTexture(textTexture, true); // 换纹理必须重置纹理矩形，否则沿用上一张的尺寸
        sprite.setOrigin(sf::Vector2f(static_cast<float>(textTexture.getSize().x) / 2.f,
                                      static_cast<float>(textTexture.getSize().y) / 2.f));
        sprite.setPosition(sf::Vector2f(cx, cy - 24.f));
        window.draw(sprite);
    }
    if (hintTexture.getSize().x > 0) {
        sprite.setTexture(hintTexture, true);
        sprite.setOrigin(sf::Vector2f(static_cast<float>(hintTexture.getSize().x) / 2.f,
                                      static_cast<float>(hintTexture.getSize().y) / 2.f));
        sprite.setPosition(sf::Vector2f(cx, cy + 60.f));
        window.draw(sprite);
    }
}
