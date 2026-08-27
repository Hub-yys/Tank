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
    sf::Clock clock; //帧计时器（真实帧间隔，秒）
    while (window.isOpen()) {
        // 使用真实帧间隔而不是固定值：帧率越高固定 dt 会让动画/移动越快
        float dateTime = clock.restart().asSeconds();
        if (dateTime > 0.05f) dateTime = 0.05f;   // 卡顿时限制最大步长，避免爆炸/移动瞬间跳变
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
            it->update(dateTime,window); //更新子弹位置
            if (enemyTank.getEnemyTankState() && it->isAtackTarget(it->getBulletSprite(),enemyTank.getEnemyTankSprite())) {
                enemyTank.destroy();
                it->destroy();
                explosion.setPosition(enemyTank.getTankPositon());
                explosion.startPlayAnimation();
            }
            if (!it->getBulletState()) { //判断子弹的状态,死亡则销毁
                it = bullets.erase(it); //销毁子弹
            }else {
                ++it;
            }
        }
        playerTank.update(moveDirection, window,dateTime);
        explosion.playAnimation(dateTime);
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
