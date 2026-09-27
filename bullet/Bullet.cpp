#include "Bullet.h"
#include <iostream>
#include <SFML/Graphics.hpp>

#include "common/GameConfig.h"

Bullet::Bullet() {
    if (!bulletTexture.loadFromFile(bulletPath)) {
        std::cerr << "加载图片失败: " << bulletPath << std::endl;
    }
    state = true;
    bulletSprite.setTexture(bulletTexture); //设置坦克纹理
    bulletSprite.setScale(scale,scale);
}

// 拷贝构造：成员按声明顺序拷贝后，把精灵重新绑定到"自己的"纹理副本。
// 关键点：sf::Sprite 拷贝时只复制纹理指针（指向 other 的纹理），
// 若不重新绑定，源对象销毁后指针悬空，渲染/碰撞会出现"幽灵子弹"
Bullet::Bullet(const Bullet& other)
        : bulletSpeed(other.bulletSpeed),
          bulletPath(other.bulletPath),
          bulletSprite(other.bulletSprite),
          bulletTexture(other.bulletTexture),
          bulletPosition(other.bulletPosition),
          bulletDirection(other.bulletDirection),
          state(other.state),
          scale(other.scale) {
    bulletSprite.setTexture(bulletTexture);
}

Bullet& Bullet::operator=(const Bullet& other) {
    if (this != &other) {
        bulletSpeed = other.bulletSpeed;
        bulletPath = other.bulletPath;
        bulletSprite = other.bulletSprite;
        bulletTexture = other.bulletTexture;
        bulletPosition = other.bulletPosition;
        bulletDirection = other.bulletDirection;
        state = other.state;
        scale = other.scale;
        bulletSprite.setTexture(bulletTexture); //重新绑定到自己的纹理
    }
    return *this;
}

// 移动构造：纹理被移动后对象地址变化，同样需要重新绑定精灵
Bullet::Bullet(Bullet&& other) noexcept
        : bulletSpeed(other.bulletSpeed),
          bulletPath(std::move(other.bulletPath)),
          bulletSprite(std::move(other.bulletSprite)),
          bulletTexture(std::move(other.bulletTexture)),
          bulletPosition(other.bulletPosition),
          bulletDirection(other.bulletDirection),
          state(other.state),
          scale(other.scale) {
    bulletSprite.setTexture(bulletTexture);
}

Bullet& Bullet::operator=(Bullet&& other) noexcept {
    if (this != &other) {
        bulletSpeed = other.bulletSpeed;
        bulletPath = std::move(other.bulletPath);
        bulletSprite = std::move(other.bulletSprite);
        bulletTexture = std::move(other.bulletTexture);
        bulletPosition = other.bulletPosition;
        bulletDirection = other.bulletDirection;
        state = other.state;
        scale = other.scale;
        bulletSprite.setTexture(bulletTexture); //重新绑定到自己的纹理
    }
    return *this;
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
    // 以边框内沿为边界：子弹飞出黄色边框（带容差）即销毁。
    // 边界用场地宽高（GameConfig::FIELD_*），窗口右侧的信息栏不是可打区域
    (void) window; // 边界与窗口无关，保留参数是为了不改动调用方
    float left   = GameConfig::BORDER_THICKNESS - margin;
    float right  = GameConfig::FIELD_WIDTH - GameConfig::BORDER_THICKNESS + margin;
    float top    = GameConfig::BORDER_THICKNESS - margin;
    float bottom = GameConfig::FIELD_HEIGHT - GameConfig::BORDER_THICKNESS + margin;
    return bulletPosition.x < left || bulletPosition.x > right
        || bulletPosition.y < top  || bulletPosition.y > bottom;
}

bool Bullet::isAtackTarget(sf::Sprite sprite1,sf::Sprite sprite2) {
    return sprite1.getGlobalBounds().intersects(sprite2.getGlobalBounds());
}

sf::Sprite Bullet::getBulletSprite() {
    return this->bulletSprite;
}

sf::Vector2f Bullet::getBulletDirection() {
    return this->bulletDirection;
}

void Bullet::setDamage(int dmg) {
    damage = (dmg < 0) ? 0 : dmg;
}

int Bullet::getDamage() const {
    return damage;
}

void Bullet::destroy() {
    this->state = false;
}

bool Bullet::getBulletState(){
    return this->state;
}


