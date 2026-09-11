#include "Tank.h"

#include <cmath>
#include <iostream>
#include <SFML/Graphics.hpp>

#include "common/GameConfig.h"

/**
 *功能: 计算两个向量的夹角
 *参数: sf::Vector2f sf::Vector2f
 *返回: int
 *作者: yys
**/
static int calAngle(sf::Vector2f vector1, sf::Vector2f vector2) {
    float angle = std::atan2(vector1.x * vector2.y - vector1.y * vector2.x,
                             vector1.x * vector2.x + vector1.y * vector2.y) * 180 / 3.14159f;
    return static_cast<int>(angle);
}

void Tank::preOverBorder(sf::RenderWindow &window) {
    // 以边框内沿为边界，坦克不能越过黄色边框。
    // 边界用场地的宽高（GameConfig::FIELD_*）而不是窗口宽高：
    // 窗口右侧还有信息栏，用窗口宽度会把坦克放进信息栏里
    (void) window; // 边界与窗口无关，保留参数是为了不改动调用方
    if (position.x - scaledSize.x / 2.f < GameConfig::BORDER_THICKNESS)
        position.x = GameConfig::BORDER_THICKNESS + scaledSize.x / 2.f; //左边界
    if (position.x + scaledSize.x / 2.f > GameConfig::FIELD_WIDTH - GameConfig::BORDER_THICKNESS)
        position.x = GameConfig::FIELD_WIDTH - GameConfig::BORDER_THICKNESS - scaledSize.x / 2.f; //右边界
    if (position.y - scaledSize.y / 2.f < GameConfig::BORDER_THICKNESS)
        position.y = GameConfig::BORDER_THICKNESS + scaledSize.y / 2.f; //上边界
    if (position.y + scaledSize.y / 2.f > GameConfig::FIELD_HEIGHT - GameConfig::BORDER_THICKNESS)
        position.y = GameConfig::FIELD_HEIGHT - GameConfig::BORDER_THICKNESS - scaledSize.y / 2.f; //下边界
    tankSprite.setPosition(position);
}


Tank::Tank() {
    if (!tankTexture.loadFromFile(tankPath)) {
        std::cerr << "加载图片失败: " << tankPath << std::endl;
    }
    tankSprite.setTexture(tankTexture); //设置坦克纹理
    tankSprite.setScale(scale,scale);
    tankSprite.setPosition(position); //设置坦克初始位置
    tankSprite.setOrigin(tankTexture.getSize().x / 2.f, tankTexture.getSize().y / 2.f); //设置旋转中心为坦克的精灵的中心
    scaledSize = sf::Vector2f(tankSprite.getGlobalBounds().width, tankSprite.getGlobalBounds().height); //设置缩放后的实际尺寸
    direction = sf::Vector2f(0.f, -1.f); //设置坦克的初始方向 向上
}

void Tank::update(sf::Vector2f moveDirection, sf::RenderWindow &window,float dateTime) {
    if (moveDirection != sf::Vector2f(0.f, 0.f)) {
        int angle = calAngle(direction, moveDirection); //计算2个向量的夹角
        if (angle != 0) {
            tankSprite.setRotation(tankSprite.getRotation() + angle); //旋转坦克
            direction = moveDirection; //设置坦克的方向与按键一致
        }else {
            tankSprite.move(direction.x * moveSpeed * dateTime, direction.y * moveSpeed * dateTime); //移动坦克
            position = tankSprite.getPosition();
            preOverBorder(window);
        }
    }
}

void Tank::draw(sf::RenderWindow &window) {
    window.draw(tankSprite);
}

sf::Vector2f Tank::getTankDirection() {
    return this->direction;
}

sf::Vector2f Tank::getTankPositon() {
    return this->position;
}

sf::FloatRect Tank::getTankBounds() const {
    return tankSprite.getGlobalBounds();
}

void Tank::setTankPosition(sf::Vector2f newPos) {
    position = newPos;
    tankSprite.setPosition(newPos);
}

int Tank::getHealth() {
    return this->health;
}

void Tank::setHealth(int reduce) {
    if (health > 0) health -= reduce;
    if (health < 0) health = 0; // 最低为 0，不出现负数
}

bool Tank::isAlive() {
    return this->health > 0;
}

