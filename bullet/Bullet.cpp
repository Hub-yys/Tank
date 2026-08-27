#include "Bullet.h"
#include <iostream>
#include <SFML/Graphics.hpp>

Bullet::Bullet() {
    if (!bulletTexture.loadFromFile(bulletPath)) {
        std::cerr << "加载图片失败: " << bulletPath << std::endl;
    }
    state = true;
    bulletSprite.setTexture(bulletTexture); //设置坦克纹理
    bulletSprite.setScale(scale,scale);
}

void Bullet::setBulletDirectionn(sf::Vector2f tankDirection) {
    bulletDirection = tankDirection;
}
void Bullet::setBulletPosition(sf::Vector2f tankPosition) {
    bulletSprite.setPosition(tankPosition);
}

void Bullet::update(float dateTime,sf::RenderWindow &window) {
    if (state) {
        bulletSprite.move(bulletDirection.x * bulletSpeed * dateTime, bulletDirection.y * bulletSpeed * dateTime); //移动子弹
        bulletPosition = bulletSprite.getPosition();
        if (isOverOfBounds(window)) {
            state = false;
        }
    }
}

void Bullet::draw(sf::RenderWindow &window) {
    if (state) window.draw(bulletSprite);
}

bool Bullet::isOverOfBounds(sf::RenderWindow& window){
    float margin = 10.f;  // 边界容差
    return  bulletPosition.x < -margin || bulletPosition.x > window.getSize().x + margin
        || bulletPosition.y < -margin || bulletPosition.y > window.getSize().y + margin;
}

bool Bullet::isAtackTarget(sf::Sprite sprite1,sf::Sprite sprite2) {
    return sprite1.getGlobalBounds().intersects(sprite2.getGlobalBounds());
}

sf::Sprite Bullet::getBulletSprite() {
    return this->bulletSprite;
}

void Bullet::destroy() {
    this->state = false;
}

bool Bullet::getBulletState(){
    return this->state;
}


