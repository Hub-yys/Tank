#include "EnemyTank.h"

#include <cmath>
#include <cstdlib>
#include <fstream>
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

/**
 *功能: 防止坦克超过边界
 *参数: param
 *返回: return
 *作者: yys
**/
void EnemyTank::preOverBorder(sf::RenderWindow &window) {
    // 以边框内沿为边界，敌方坦克不能越过黄色边框。
    // 边界同样用场地的宽高（GameConfig::FIELD_*）：窗口右侧是信息栏，
    // 若用窗口宽度钳制，敌方坦克会跑到信息栏里
    (void) window; // 边界与窗口无关，保留参数是为了不改动调用方
    if (enemyTankPosition.x - scaledSize.x / 2.f < GameConfig::BORDER_THICKNESS)
        enemyTankPosition.x = GameConfig::BORDER_THICKNESS + scaledSize.x / 2.f; //左边界
    if (enemyTankPosition.x + scaledSize.x / 2.f > GameConfig::FIELD_WIDTH - GameConfig::BORDER_THICKNESS)
        enemyTankPosition.x = GameConfig::FIELD_WIDTH - GameConfig::BORDER_THICKNESS - scaledSize.x / 2.f; //右边界
    if (enemyTankPosition.y - scaledSize.y / 2.f < GameConfig::BORDER_THICKNESS)
        enemyTankPosition.y = GameConfig::BORDER_THICKNESS + scaledSize.y / 2.f; //上边界
    if (enemyTankPosition.y + scaledSize.y / 2.f > GameConfig::FIELD_HEIGHT - GameConfig::BORDER_THICKNESS)
        enemyTankPosition.y = GameConfig::FIELD_HEIGHT - GameConfig::BORDER_THICKNESS - scaledSize.y / 2.f; //下边界
    enemyTankSprite.setPosition(enemyTankPosition);
}


bool EnemyTank::loadTextureWithFallback(const std::string& path) {
    // 先用文件流探测再交给 SFML 加载：直接调 loadFromFile 的话，
    // 相对路径失败时 SFML 会往 stderr 刷一屏红色错误，很难看
    auto readable = [](const std::string& p) {
        std::ifstream f(p, std::ios::binary);
        return f.good();
    };
    if (readable(path) && enemyTankTexture.loadFromFile(path)) return true;
    // 相对路径（如 "img/enemy/e1_0_0.png"）在 CLion 里会加载失败，
    // 因为默认工作目录是 cmake-build-debug 而不是项目根目录，这里回退一次
    const std::string absPath = "D:/CLionProject/Tank/" + path;
    return readable(absPath) && enemyTankTexture.loadFromFile(absPath);
}

void EnemyTank::initTank(const std::string& texturePath, sf::Vector2f position) {
    enemyTankPosition = position; //设置坦克初始位置
    if (!loadTextureWithFallback(texturePath)) {
        std::cerr << "加载图片失败: " << texturePath << std::endl;
    }
    enemyTankSprite.setTexture(enemyTankTexture); //设置坦克纹理
    state = true;
    enemyTankSprite.setScale(scale, scale);
    enemyTankSprite.setPosition(enemyTankPosition);
    enemyTankSprite.setOrigin(enemyTankTexture.getSize().x / 2.f, enemyTankTexture.getSize().y / 2.f);
    //设置旋转中心为坦克的精灵的中心
    scaledSize = sf::Vector2f(enemyTankSprite.getGlobalBounds().width, enemyTankSprite.getGlobalBounds().height);
    //设置缩放后的实际尺寸
    enemyTankDirection = sf::Vector2f(0.f, -1.f); //设置坦克的初始方向 向上
}

EnemyTank::EnemyTank() {
    initTank("D:/CLionProject/Tank/img/enemy/e1_0_0.png", enemyTankPosition); //默认加载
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

void EnemyTank::setMoveSpeed(float speed) {
    if (speed > 0.f) enemyTankSpeed = speed;
}

void EnemyTank::setMaxHealth(int hp) {
    health = (hp > 0) ? hp : 1; // 至少留 1 点，否则一出生就是"已死亡"状态
}

void EnemyTank::setShootIntervalRange(float minSeconds, float maxSeconds) {
    shootIntervalMin = (minSeconds > 0.f) ? minSeconds : 0.1f;
    shootIntervalMax = (maxSeconds > shootIntervalMin) ? maxSeconds : shootIntervalMin;
    // 首发的等待时间也压到这个区间内，否则调高难度后敌人还是先愣 2 秒才开火
    if (shootTimer > shootIntervalMax) shootTimer = shootIntervalMax;
}

bool EnemyTank::shouldShoot(float dateTime) {
    if (!state) return false;
    shootTimer -= dateTime;
    if (shootTimer <= 0.f) {
        // 开火间隔在 [shootIntervalMin, shootIntervalMax] 之间随机取（关卡难度可调），
        // 比固定节奏更像人：不然同屏几个敌人的子弹会排成一排同时飞来
        const float span = shootIntervalMax - shootIntervalMin;
        shootTimer = shootIntervalMin +
                     ((span > 0.f) ? span * static_cast<float>(rand() % 1000) / 1000.f : 0.f);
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

void EnemyTank::setTankPosition(sf::Vector2f newPos) {
    enemyTankPosition = newPos;
    enemyTankSprite.setPosition(enemyTankPosition);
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

void EnemyTank::setTankKind(TankKind k) {
    kind = k;
}

EnemyTank::TankKind EnemyTank::getTankKind() const {
    return kind;
}

int EnemyTank::getScoreValue() const {
    // —— 击杀得分表：普通 100 / 精英 300 / 首领 500 ——
    // 目前只刷普通坦克，所以实战中每击毁一只加 100 分；
    // 精英/首领坦克接入后（构造完调用 setTankKind）这里自动生效
    switch (kind) {
        case TankKind::Elite: return 300; // 精英坦克
        case TankKind::Boss:  return 500; // 首领坦克
        case TankKind::Normal:
        default:              return 100; // 普通坦克
    }
}

void EnemyTank::pushBy(sf::Vector2f offset, sf::RenderWindow& window) {
    if (!state) return; //已死亡不再参与挤压
    enemyTankPosition += offset;
    preOverBorder(window); //推开后仍要钳制在窗口内，避免被挤出边界
}

void EnemyTank::resolveOverlap(std::vector<std::unique_ptr<EnemyTank>>& tanks, sf::RenderWindow& window) {
    for (size_t i = 0; i < tanks.size(); ++i) {
        if (!tanks[i]->getEnemyTankState()) continue; //已死亡不参与挤压
        for (size_t j = i + 1; j < tanks.size(); ++j) {
            if (!tanks[j]->getEnemyTankState()) continue;
            sf::FloatRect rectA = tanks[i]->getEnemyTankSprite().getGlobalBounds();
            sf::FloatRect rectB = tanks[j]->getEnemyTankSprite().getGlobalBounds();
            sf::FloatRect overlap;
            if (!rectA.intersects(rectB, overlap)) continue; //没有重叠
            // 两个中心点的相对位置，决定各自往哪边退
            sf::Vector2f centerA(rectA.left + rectA.width / 2.f, rectA.top + rectA.height / 2.f);
            sf::Vector2f centerB(rectB.left + rectB.width / 2.f, rectB.top + rectB.height / 2.f);
            sf::Vector2f delta = centerB - centerA;
            sf::Vector2f push;
            // 沿重叠较小的那个轴分离，位移最小、看起来最自然
            if (overlap.width < overlap.height) {
                float half = overlap.width / 2.f + 0.5f; //+0.5f 留一点间隙，避免贴边反复触发
                push = sf::Vector2f(delta.x >= 0.f ? -half : half, 0.f);
            } else {
                float half = overlap.height / 2.f + 0.5f;
                push = sf::Vector2f(0.f, delta.y >= 0.f ? -half : half);
            }
            // 两个中心完全重合时 delta 为零向量，给个默认方向防止卡死
            if (delta.x == 0.f && delta.y == 0.f) push = sf::Vector2f(-1.f, 0.f);
            tanks[i]->pushBy(push, window);   // A 往反方向退
            tanks[j]->pushBy(-push, window);  // B 往正方向退
            tanks[i]->setRandomDirection();   // 各自换方向，避免继续顶在一起
            tanks[j]->setRandomDirection();
        }
    }
}

void EnemyTank::resolvePlayerOverlap(std::vector<std::unique_ptr<EnemyTank>>& tanks,
                                     const sf::FloatRect& playerBounds, sf::RenderWindow& window) {
    for (auto& tank : tanks) {
        if (!tank->getEnemyTankState()) continue; //已死亡不参与
        sf::FloatRect rect = tank->getEnemyTankSprite().getGlobalBounds();
        sf::FloatRect overlap;
        if (!rect.intersects(playerBounds, overlap)) continue; //没有重叠
        // 两个中心点的相对位置，决定敌方坦克往哪边退
        sf::Vector2f centerTank(rect.left + rect.width / 2.f, rect.top + rect.height / 2.f);
        sf::Vector2f centerPlayer(playerBounds.left + playerBounds.width / 2.f,
                                  playerBounds.top + playerBounds.height / 2.f);
        sf::Vector2f delta = centerTank - centerPlayer;
        sf::Vector2f push;
        // 沿重叠较小的那个轴把敌方坦克整体推出玩家（玩家不可移动，推的距离是完整重叠量）
        if (overlap.width < overlap.height) {
            float dist = overlap.width + 0.5f; //+0.5f 留一点间隙，避免贴边反复触发
            push = sf::Vector2f(delta.x >= 0.f ? dist : -dist, 0.f);
        } else {
            float dist = overlap.height + 0.5f;
            push = sf::Vector2f(0.f, delta.y >= 0.f ? dist : -dist);
        }
        // 两个中心完全重合时 delta 为零向量，给个默认方向防止卡死
        if (delta.x == 0.f && delta.y == 0.f) push = sf::Vector2f(1.f, 0.f);
        tank->pushBy(push, window);   // 把敌方坦克从玩家身上推开
        tank->setRandomDirection();   // 换方向，避免继续顶着玩家
    }
}

