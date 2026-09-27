#include "Tank.h"

#include <algorithm> // std::min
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
    setModel(0); //默认机型 p1（积分商店换机型时同样走 setModel）
    tankSprite.setPosition(position); //设置坦克初始位置
    direction = sf::Vector2f(0.f, -1.f); //设置坦克的初始方向 向上
}

void Tank::setModel(int index) {
    const std::string path = PlayerBuildInfo::modelTexturePath(index);
    // 用 loadFromFile 直接覆盖已有纹理：sf::Texture 不可拷贝，构造新对象再赋值是编不过的
    if (!tankTexture.loadFromFile(path)) {
        std::cerr << "加载图片失败: " << path << std::endl;
        return; //换图失败就继续用原来那台，别把精灵弄成空白
    }
    tankPath = path;
    tankSprite.setTexture(tankTexture, true); //resetRect=true：换贴图必须重置，否则沿用上一张的宽高
    tankSprite.setScale(scale, scale);
    tankSprite.setOrigin(tankTexture.getSize().x / 2.f, tankTexture.getSize().y / 2.f); //旋转中心 = 精灵中心
    // 缩放后的尺寸**固定按 13×13 算**：各档机型贴图尺寸并不一致
    // （13×13 / 13×16 / 13×15 / 14×15 / 13×16），若照贴图包围盒取，
    // 16 高的机型碰撞盒会比一格还高，玩家在一格高的横向通道里会被卡住。
    // 显示上仍然保留贴图原比例（高级机型更长更宽），只有碰撞盒固定。
    scaledSize = sf::Vector2f(13.f * scale, 13.f * scale);

    // 攻击力/防御力：机型Ⅰ固定 1/0（与游戏配置一致），后续机型由 main.cpp 按关卡设定
    attack = GameConfig::PLAYER_BASE_ATTACK;
    defense = GameConfig::PLAYER_BASE_DEFENSE;

    // 最后一档机型（Ⅴ）开启移动拖影；换机型时把旧残影清掉
    trailOn = (index == PlayerBuildInfo::MODEL_COUNT - 1);
    trail.clear();
}

void Tank::update(sf::Vector2f moveDirection, sf::RenderWindow &window, float dateTime, bool onIce) {
    updateTrail(dateTime); // 拖影：淘汰过期残影 + 移动时补新残影

    const bool hasInput = (moveDirection != sf::Vector2f(0.f, 0.f));
    bool turning = false; //本帧是不是"原地转身"（朝向变了、这一帧不位移）

    if (hasInput) {
        const int angle = calAngle(direction, moveDirection); //计算2个向量的夹角
        if (angle != 0) {
            tankSprite.setRotation(tankSprite.getRotation() + angle); //旋转坦克
            direction = moveDirection; //设置坦克的方向与按键一致
            turning = true;
        }
    }

    // —— 速度：目标速度 = 当前朝向 × 移动速度；没按键时目标是 0 ——
    const sf::Vector2f target = hasInput
                                ? sf::Vector2f(direction.x * moveSpeed, direction.y * moveSpeed)
                                : sf::Vector2f(0.f, 0.f);

    if (!onIce && turning) {
        // 普通地面上的转身帧：原地转向、不位移（保持原有手感）
        velocity = sf::Vector2f(0.f, 0.f);
    } else if (!onIce) {
        // 普通地面：速度瞬时贴合目标 —— 按下就走、松手就停
        velocity = target;
    } else {
        // 冰面：速度只能"追"目标速度，追不上就表现为打滑；
        // 而且转弯时旧朝向的残余速度会把坦克往原方向带一点（漂移）
        const float k = std::min(1.f, GameConfig::ICE_RESPONSE * dateTime);
        velocity += (target - velocity) * k;
        // 滑到足够慢就彻底停下，避免留下永远收敛不到 0 的微小速度
        if (std::fabs(velocity.x) < 2.f && std::fabs(velocity.y) < 2.f) {
            velocity = sf::Vector2f(0.f, 0.f);
        }
    }

    if (velocity == sf::Vector2f(0.f, 0.f)) return; //没速度就不用移动/钳制

    tankSprite.move(velocity.x * dateTime, velocity.y * dateTime); //移动坦克
    position = tankSprite.getPosition();
    preOverBorder(window);
}

void Tank::updateTrail(float dt) {
    if (!trailOn) return;
    // 淘汰到期的残影
    for (auto it = trail.begin(); it != trail.end();) {
        it->second -= dt;
        if (it->second <= 0.f) it = trail.erase(it);
        else ++it;
    }
    trailTimer -= dt;
    if (trailTimer > 0.f) return;
    trailTimer = TRAIL_STEP;
    if (velocity == sf::Vector2f(0.f, 0.f)) return; //站着不动不留影
    trail.emplace_back(tankSprite, TRAIL_LIFE);     //记录当前位置/朝向的副本
    if (trail.size() > 6) trail.pop_front();
}

void Tank::draw(sf::RenderWindow &window) {
    // 机型Ⅴ：先画拖影（越老越淡），再画本体
    for (const auto& ghost : trail) {
        const float k = ghost.second / TRAIL_LIFE; // 1 → 0
        sf::Sprite s = ghost.first;
        s.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(110.f * k)));
        window.draw(s);
    }
    window.draw(tankSprite);
}

sf::Vector2f Tank::getTankDirection() {
    return this->direction;
}

sf::Vector2f Tank::getTankPositon() {
    return this->position;
}

sf::FloatRect Tank::getTankBounds() const {
    // **不能取精灵包围盒**：各档机型贴图高度不同（13×13 ~ 14×16），
    // 取包围盒会比一格还高，玩家在一格高的横向通道里会被卡住（买完机型不能上移）。
    // scaledSize 在 setModel 里被固定成 13×13 的缩放尺寸，一律以它为准。
    return sf::FloatRect(position.x - scaledSize.x / 2.f,
                         position.y - scaledSize.y / 2.f,
                         scaledSize.x, scaledSize.y);
}

void Tank::setTankPosition(sf::Vector2f newPos) {
    position = newPos;
    tankSprite.setPosition(newPos);
    // 位置被强制改动（出生 / 撞墙回退）时清掉惯性：否则残余速度会让坦克继续往墙里顶，
    // 贴着墙反复触发碰撞
    velocity = sf::Vector2f(0.f, 0.f);
}

float Tank::getMoveSpeed() const {
    return moveSpeed;
}

void Tank::setMoveSpeed(float speed) {
    moveSpeed = speed;
}

void Tank::addHealth(int add) {
    if (add > 0) health += add;
}

int Tank::getHealth() {
    return health;
}

int Tank::getDefense() const {
    return defense;
}

void Tank::setDefense(int def) {
    defense = (def < 0) ? 0 : def;
}

int Tank::getAttack() const {
    return attack;
}

void Tank::setAttack(int atk) {
    attack = (atk < 0) ? 0 : atk;
}

int Tank::damageFrom(int atk) const {
    int dmg = atk - defense;
    if (dmg < GameConfig::MIN_DAMAGE) dmg = GameConfig::MIN_DAMAGE; // 再怎么防也至少掉 1
    return dmg;
}

void Tank::setHealth(int reduce) {
    if (health > 0) health -= reduce;
    if (health < 0) health = 0; // 最低为 0，不出现负数
}

bool Tank::isAlive() {
    return this->health > 0;
}

