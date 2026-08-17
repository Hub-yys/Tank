#include "Tank.h"

#include <cmath>
#include <iostream>
#include <SFML/Graphics.hpp>

static int calAngle(sf::Vector2f vector1,sf::Vector2f vector2) {
    float angle = std::atan2(vector1.x * vector2.y - vector1.y * vector2.x,
                                vector1.x * vector2.x + vector1.y * vector2.y) * 180 / 3.14159f;
    return static_cast<int>(angle);
}

Tank::Tank() {
    const std::string& texturePath = "D:/CLionProject/Tank/img/tank_player.png";
    if (!tankTexture.loadFromFile(texturePath)) {
        std::cerr << "加载图片失败: " << texturePath << std::endl;
    }
    tankSprite.setTexture(tankTexture); //设置坦克纹理
    tankSprite.setPosition(position); //设置坦克初始位置
    tankSprite.setOrigin(tankTexture.getSize().x / 2.f, tankTexture.getSize().y / 2.f); //设置旋转中心为坦克的精灵的中心
    direction = sf::Vector2f(0.f,-1.f); //设置坦克的初始方向 向上
}

void Tank::update(sf::Vector2f moveDirection) {
    if (moveDirection != sf::Vector2f(0.f,0.f)) move(moveDirection);
}

void Tank::draw(sf::RenderWindow& window) {
    window.draw(tankSprite);
}

void Tank::move(sf::Vector2f moveDirection) {
    int angle = calAngle(direction,moveDirection); //计算2个向量的夹角
    if (angle != 0) {
        tankSprite.setRotation(tankSprite.getRotation() + angle); //旋转坦克
        direction = moveDirection; //设置坦克的方向与按键一致
    }
    tankSprite.move(direction.x * moveSpeed * dateTime, direction.y * moveSpeed * dateTime); //移动坦克
}

