//
// Created by 86176 on 2026/8/12.
//

#include "Tank.h"

#include <cmath>
#include <iostream>
#include <SFML/Graphics.hpp>

static float calAngle(sf::Vector2f vector1,sf::Vector2f vector2) {
    float angle = std::atan2(vector1.x * vector2.y - vector1.y * vector2.x,
                                vector1.x * vector2.x + vector1.y * vector2.y) * 180 / 3.14159f;
    std::cout << angle << std::endl;
    return angle;
}

Tank::Tank() {
    const std::string& texturePath = "D:/CLionProject/Tank/img/tank_player.png";
    if (!tankTexture.loadFromFile(texturePath)) {
        std::cerr << "加载图片失败: " << texturePath << std::endl;
    }
    tankSprite.setTexture(tankTexture);
    tankSprite.setPosition(position);
}

void Tank::update(sf::RenderWindow& window) {
    move();
}

void Tank::draw(sf::RenderWindow& window) {
    window.draw(tankSprite);
}

void Tank::move() {
    sf::Vector2f moveDirection;
    float angle = calAngle(direction,moveDirection);
    if (angle != 0.f) {
        tankSprite.setRotation(angle);
        direction = moveDirection;
    }
    // 移动
    // tankSprite.move(dx * moveSpeed * 0.016f, dy * moveSpeed * 0.016f);
}






