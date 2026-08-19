#include "Explosion.h"

#include <iostream>

Explosion::Explosion() {
    std::string boomPath1 = "D:/CLionProject/Tank/img/effect/boom/boom1/boom1_1.png";
    std::string boomPath2 = "D:/CLionProject/Tank/img/effect/boom/boom1/boom1_2.png";
    std::string boomPath3 = "D:/CLionProject/Tank/img/effect/boom/boom1/boom1_3.png";
    std::vector<std::string> filePaths = {
        boomPath1,
        boomPath2,
        boomPath3
    };

    // 存储所有纹理
    for (const auto& path : filePaths) {
        sf::Texture texture;
        texture.loadFromFile(path);
        frames.push_back(texture);  // 需要存储纹理，否则会被销毁
    }
    sprite.setScale(scale,scale);
}

void Explosion::playAnimation(float deltaTime) {
    if (!isActive) return;
    frameTimer += deltaTime;
    if (frameTimer >= frameDuration) {
        frameTimer = 0.f;
        currentFrame++;
        if (currentFrame >= frames.size()) {
            isActive = false;
            return;
        }
        sprite.setTexture(frames[currentFrame]);
    }
}

void Explosion::draw(sf::RenderWindow &window) {
    window.draw(sprite);
}

void Explosion::setPosition(sf::Vector2f position) {
    sprite.setPosition(position);
}