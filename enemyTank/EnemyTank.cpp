#include "EnemyTank.h"

#include <cmath>
#include <cstdlib>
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
    std::string enemyPath = "D:/CLionProject/Tank/img/enemy/e1_0_0.png"; //默认加载
    if (!enemyTankTexture.loadFromFile(enemyPath)) {
        std::cerr << "加载图片失败: " << enemyPath << std::endl;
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

void EnemyTank::update(sf::RenderWindow &window, float dateTime) {
    if (!state) return;
    // —— 移动 AI：定时随机更换方向（随机游走）——
    moveTimer -= dateTime;
    if (moveTimer <= 0.f) {
        moveTimer = 1.5f + static_cast<float>(rand() % 20) / 10.f;   // 1.5 ~ 3.5 秒换一次方向
        setRandomDirection();
    }
    // 移动
    sf::Vector2f oldPos = enemyTankPosition;
    enemyTankPosition += enemyTankDirection * enemyTankSpeed * dateTime;
    preOverBorder(window);   // 限制在窗口内（内部会 setPosition）
    // 撞到边界（位置被钳制住没有移动）→ 立即换方向，避免卡在墙边
    if (std::fabs(enemyTankPosition.x - oldPos.x) < 0.01f &&
        std::fabs(enemyTankPosition.y - oldPos.y) < 0.01f) {
        setRandomDirection();
    }
}

void EnemyTank::setRandomDirection() {
    switch (rand() % 4) {
        case 0:  enemyTankDirection = {0.f, -1.f}; break;   // 上
        case 1:  enemyTankDirection = {0.f, 1.f};  break;   // 下
        case 2:  enemyTankDirection = {-1.f, 0.f}; break;   // 左
        default: enemyTankDirection = {1.f, 0.f};  break;   // 右
    }
    // 坦克纹理朝上，SFML 顺时针旋转：上=0° 右=90° 下=180° 左=270°
    float angle = std::atan2(enemyTankDirection.y, enemyTankDirection.x) * 180.f / 3.14159f + 90.f;
    enemyTankSprite.setRotation(angle);
}

bool EnemyTank::shouldShoot(float dateTime) {
    if (!state) return false;
    shootTimer -= dateTime;
    if (shootTimer <= 0.f) {
        shootTimer = 1.5f + static_cast<float>(rand() % 20) / 10.f;   // 1.5 ~ 3.5 秒发射一颗
        return true;
    }
    return false;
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

int EnemyTank::getHealth() {
    return this->health;
}

void EnemyTank::setHealth(int reduce) {
    if (health > 0) health = health - reduce;
    if (health <= 0 && state) destroy();
}

