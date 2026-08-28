#include <iostream>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>

#include "bullet/Bullet.h"
#include "enemyTank/EnemyTank.h"
#include "explosion/Explosion.h"
#include "tank/Tank.h"

int main() {
    system("chcp 65001 > nul");
    srand(static_cast<unsigned>(time(nullptr))); // 随机种子（敌人移动/射击用）
    sf::RenderWindow window(sf::VideoMode(2000, 1400), "Tank");
    Tank playerTank;
    Explosion explosion;
    std::vector<EnemyTank> enemyTanks;  //存放敌方坦克容器
    EnemyTank enemyTank;
    std::vector<Bullet> bullets;  //存放玩家子弹
    std::vector<Bullet> enemyBullets;  //存放敌方子弹
    sf::Vector2f moveDirection; //坦克的移动方向
    sf::Clock clock; //帧计时器（真实帧间隔，秒）
    while (window.isOpen()) {
        // 使用真实帧间隔而不是固定值：帧率越高固定 dt 会让动画/移动越快
        float dateTime = clock.restart().asSeconds();
        if (dateTime > 0.05f) dateTime = 0.05f;   // 卡顿时限制最大步长，避免爆炸/移动瞬间跳变
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::J)) {
                Bullet bullet;
                bullet.setBulletPosition(playerTank.getTankPositon());
                bullet.setBulletDirectionn(playerTank.getTankDirection());
                bullets.push_back(bullet);
            }
        }
        // —— 键盘状态每帧检测（必须在事件循环外！
        //    pollEvent 无事件时不执行循环体，会导致玩家只有事件帧才能移动，
        //    速度看起来极慢；isKeyPressed 是全局键盘状态，与事件无关）——
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) moveDirection = {0.f, -1.f}; //向上
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) moveDirection = {0.f, 1.f}; //向下
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) moveDirection = {-1.f, 0.f}; //向左
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) moveDirection = {1.f, 0.f}; //向右
        // —— 敌方坦克 AI：移动 + 射击 ——
        enemyTank.update(window, dateTime);
        if (enemyTank.shouldShoot(dateTime)) {
            Bullet eb;
            eb.setBulletPosition(enemyTank.getTankPositon());
            eb.setBulletDirectionn(enemyTank.getTankDirection());
            enemyBullets.push_back(eb);
        }
        // 更新玩家子弹 + 碰撞检测（打中敌人）
        for (auto it = bullets.begin(); it != bullets.end();) {
            it->update(dateTime,window); //更新子弹位置
            if (enemyTank.getEnemyTankState() && it->isAtackTarget(it->getBulletSprite(),enemyTank.getEnemyTankSprite())) {
                enemyTank.setHealth(1);
                it->destroy();
                if (!enemyTank.getEnemyTankState()) { // 这一击把敌人打死了：只在死亡瞬间触发一次爆炸
                    explosion.setPosition(enemyTank.getTankPositon());
                    explosion.startPlayAnimation();
                }
            }
            if (!it->getBulletState()) { //判断子弹的状态,死亡则销毁
                it = bullets.erase(it); //销毁子弹
            }else {
                ++it;
            }
        }
        // 更新敌方子弹（飞出窗口即销毁；与玩家的碰撞判定可后续补充）
        for (auto it = enemyBullets.begin(); it != enemyBullets.end();) {
            it->update(dateTime, window);
            if (!it->getBulletState()) {
                it = enemyBullets.erase(it);
            } else {
                ++it;
            }
        }
        // 爆炸动画推进（startPlayAnimation 只在敌人死亡那一帧调用，不会每帧重置）
        explosion.playAnimation(dateTime);
        playerTank.update(moveDirection, window,dateTime);
        window.clear();
        playerTank.draw(window);
        enemyTank.draw(window);
        for (auto& bullet : bullets) {
            bullet.draw(window);
        }
        for (auto& eb : enemyBullets) {
            eb.draw(window);
        }
        explosion.draw(window);
        moveDirection = sf::Vector2f(0.f, 0.f); //重置移动方向向量
        window.display();
    }
    return 0;
}
