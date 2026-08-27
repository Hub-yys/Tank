#include "EnemyTank.h"

#include <cmath>
#include <iostream>
#include <SFML/Graphics.hpp>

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

/**
 *功能: 防止坦克超过边界
 *参数: param
 *返回: return
 *作者: yys
**/
void EnemyTank::preOverBorder(sf::RenderWindow &window) {
    if (enemyTankPosition.x - scaledSize.x / 2.f < 0.f) enemyTankPosition.x = scaledSize.x / 2.f; //左边界
    if (enemyTankPosition.x + scaledSize.x / 2.f > window.getSize().x)
        enemyTankPosition.x = window.getSize().x - scaledSize.x / 2.f; //右边界
    if (enemyTankPosition.y - scaledSize.y / 2.f < 0.f) enemyTankPosition.y = scaledSize.y / 2.f; //上边界
    if (enemyTankPosition.y + scaledSize.y / 2.f > window.getSize().y)
        enemyTankPosition.y = window.getSize().y - scaledSize.y / 2.f; //下边界
    enemyTankSprite.setPosition(enemyTankPosition);
}


EnemyTank::EnemyTank() {
    if (!enemyTankTexture.loadFromFile(enemyTankPath)) {
        std::cerr << "加载图片失败: " << enemyTankPath << std::endl;
    }
    enemyTankSprite.setTexture(enemyTankTexture); //设置坦克纹理
    state = true;
    enemyTankSprite.setScale(scale, scale);
    enemyTankSprite.setPosition(enemyTankPosition); //设置坦克初始位置
    enemyTankSprite.setOrigin(enemyTankTexture.getSize().x / 2.f, enemyTankTexture.getSize().y / 2.f);
    //设置旋转中心为坦克的精灵的中心
    scaledSize = sf::Vector2f(enemyTankSprite.getGlobalBounds().width, enemyTankSprite.getGlobalBounds().height);
    //设置缩放后的实际尺寸
    enemyTankDirection = sf::Vector2f(0.f, -1.f); //设置坦克的初始方向 向上
}

void EnemyTank::update(sf::Vector2f moveDirection, sf::RenderWindow &window, float dateTime) {
    if (state) {
    }
}

void EnemyTank::draw(sf::RenderWindow &window) {
    if (state) {
        window.draw(enemyTankSprite);
    }
}

sf::Vector2f EnemyTank::getTankDirection() {
    return this->enemyTankDirection;
}

sf::Vector2f EnemyTank::getTankPositon() {
    return this->enemyTankPosition;
}

sf::Sprite EnemyTank::getEnemyTankSprite() {
    return this->enemyTankSprite;
}

void EnemyTank::destroy() {
    state = false;
}

bool EnemyTank::getEnemyTankState() {
    return this->state;
}

