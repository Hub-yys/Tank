#include <iostream>
#include <SFML/Graphics.hpp>

#include "bullet/Bullet.h"
#include "enemyTank/EnemyTank.h"
#include "explosion/Explosion.h"
#include "tank/Tank.h"

int main() {
    system("chcp 65001 > nul");
    sf::RenderWindow window(sf::VideoMode(2000, 1400), "Tank");
    Tank playerTank;
    EnemyTank enemyTank;
    Explosion explosion;
    std::vector<Bullet> bullets;  //存放所有子弹
    sf::Vector2f moveDirection; //坦克的移动方向
    const float dateTime = 0.033f; //设置帧率 120帧
    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) moveDirection = {0.f, -1.f}; //向上
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) moveDirection = {0.f, 1.f}; //向下
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) moveDirection = {-1.f, 0.f}; //向左
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) moveDirection = {1.f, 0.f}; //向右
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::J)) { //攻击 发射子弹
                Bullet bullet;
                bullet.setBulletPosition(playerTank.getTankPositon());
                bullet.setBulletDirectionn(playerTank.getTankDirection());
                bullets.push_back(bullet);
            }
        }
        for (auto it = bullets.begin(); it != bullets.end();) {
            it->update(dateTime); //更新子弹位置
            if (it->isOverOfBounds(window)) { //判断子弹是否是超过边界
                enemyTank.destroy();
                it = bullets.erase(it); //销毁子弹
            }else {
                ++it;
            }
            if (enemyTank.getEnemyTankAlive() && it->isAtackTarget(it->getBulletSprite(),enemyTank.getEnemyTankSprite())) {
                enemyTank.setEnemyTankAlive(false);
                explosion.setPosition(enemyTank.getTankPositon());
                explosion.playAnimation(dateTime);
            }

        }
        playerTank.update(moveDirection, window,dateTime);
        window.clear();
        playerTank.draw(window);
        enemyTank.draw(window);
        for (auto& bullet : bullets) {
            bullet.draw(window);
        }
        explosion.draw(window);
        moveDirection = sf::Vector2f(0.f, 0.f); //重置移动方向向量
        window.display();

    }
    return 0;
}
