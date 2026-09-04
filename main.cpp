#include <cstdlib>
#include <ctime>
#include <memory>
#include <vector>
#include <SFML/Graphics.hpp>

#include "bullet/Bullet.h"
#include "common/GameConfig.h"
#include "enemyTank/EnemyTank.h"
#include "enemyTank/NormalTank.h"
#include "explosion/Explosion.h"
#include "map/Map.h"
#include "tank/Tank.h"
#include "ui/Menu.h"

/**
 *功能: 游戏主入口：初始化窗口与所有对象，进入主循环（事件处理、玩家移动、
 *      敌方 AI、子弹/爆炸更新、各类碰撞检测、绘制）
 *参数: 无
 *返回: int 程序退出码
 *作者: yys
**/
int main() {
    system("chcp 65001 > nul");
    srand(static_cast<unsigned>(time(nullptr))); // 随机种子（敌人移动/射击用）
    sf::RenderWindow window(sf::VideoMode(
            static_cast<unsigned int>(GameConfig::WINDOW_WIDTH),
            static_cast<unsigned int>(GameConfig::WINDOW_HEIGHT)), "Tank");
    // —— 开始菜单：选择"开始游戏"才进入游戏主循环，关闭窗口/按 Esc 直接退出 ——
    Menu menu;
    if (menu.run(window) != Menu::START_GAME) {
        return 0;
    }
    // —— 地图：默认 15×10 战场，居中放在窗口内（坦克/子弹的格子碰撞用它）——
    Map map;
    // —— 窗口边框：沿窗口边缘画一圈黄色边框，标出游戏场地边界 ——
    //    （坦克/子弹的边界钳制也以边框内沿为准，见 GameConfig::BORDER_THICKNESS）
    sf::RectangleShape windowBorder(sf::Vector2f(
            static_cast<float>(window.getSize().x) - 2.f * GameConfig::BORDER_THICKNESS,
            static_cast<float>(window.getSize().y) - 2.f * GameConfig::BORDER_THICKNESS));
    windowBorder.setPosition(sf::Vector2f(GameConfig::BORDER_THICKNESS, GameConfig::BORDER_THICKNESS));
    windowBorder.setFillColor(sf::Color::Transparent); //中间透明，只显示边框
    windowBorder.setOutlineThickness(GameConfig::BORDER_THICKNESS); //边框向内/外各占一半
    windowBorder.setOutlineColor(sf::Color::Yellow); //黄色边框
    Tank playerTank;
    playerTank.setTankPosition(map.cellCenter(7, 7)); // 玩家出生在基地正上方一格（经典位置）
    Explosion explosion;
    //存放敌方坦克容器：必须存指针，直接存 EnemyTank 值会发生"对象切片"，
    //NormalTank 的派生部分会被切掉退化成基类，所以这里用 unique_ptr
    std::vector<std::unique_ptr<EnemyTank>> enemyTanks;
    // —— 随机生成 5 个普通坦克：外观随机，出生点取地图上的空地格 ——
    const int enemyCount = 5;
    // 玩家出生区（外扩一格坦克距离）不允许敌人出生，避免开局叠在玩家身上
    sf::FloatRect playerSpawnZone = playerTank.getTankBounds();
    const float spawnMargin = 130.f; // 约一格大小
    playerSpawnZone.left -= spawnMargin;
    playerSpawnZone.top -= spawnMargin;
    playerSpawnZone.width += 2.f * spawnMargin;
    playerSpawnZone.height += 2.f * spawnMargin;
    for (int i = 0; i < enemyCount; ++i) {
        NormalTank::Skin skin = static_cast<NormalTank::Skin>(rand() % 3); // 0/1/2 → E1/E2/E3
        int c = 0, r = 0;
        if (!map.findFreeSpawnCell(c, r, playerSpawnZone)) break; // 找不到空地就少生成一个
        enemyTanks.emplace_back(std::make_unique<NormalTank>(skin, map.cellCenter(c, r)));
    }
    EnemyTank::resolveOverlap(enemyTanks, window); // 出生后立即推开相互重叠的坦克
    std::vector<Bullet> bullets;  //存放玩家子弹
    std::vector<Bullet> enemyBullets;  //存放敌方子弹
    sf::Vector2f moveDirection; //坦克的移动方向
    float fireCooldown = 0.f; //射击冷却计时器（限制射速，避免一次按键打出多颗子弹）
    sf::Clock clock; //帧计时器（真实帧间隔，秒）
    while (window.isOpen()) {
        // 使用真实帧间隔而不是固定值：帧率越高固定 dt 会让动画/移动越快
        float dateTime = clock.restart().asSeconds();
        if (dateTime > 0.05f) dateTime = 0.05f;   // 卡顿时限制最大步长，避免爆炸/移动瞬间跳变
        map.update(dateTime); // 地图动画（水波纹等）
        // —— 记录本帧各坦克移动前的位置（撞墙/撞坦克时回退用）——
        const sf::Vector2f playerOldPos = playerTank.getTankPositon();
        std::vector<sf::Vector2f> enemyOldPos;
        enemyOldPos.reserve(enemyTanks.size());
        for (const auto& enemy : enemyTanks) enemyOldPos.push_back(enemy->getTankPositon());
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
        }
        // —— 键盘状态每帧检测（必须在事件循环外！
        //    pollEvent 无事件时不执行循环体，会导致玩家只有事件帧才能移动，
        //    速度看起来极慢；isKeyPressed 是全局键盘状态，与事件无关）——
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) moveDirection = {0.f, -1.f}; //向上
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) moveDirection = {0.f, 1.f}; //向下
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) moveDirection = {-1.f, 0.f}; //向左
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) moveDirection = {1.f, 0.f}; //向右
        // —— 射击：J 键改为每帧检测 + 射速限制 ——
        //    原代码把发射放在 pollEvent 事件循环里，按住 J 时队列里每个事件
        //    （按键重复、鼠标移动等）都会生成一颗子弹，一次按键实际打出好几颗
        //    重叠子弹，导致敌人血量掉得比预期快、命中移除后"子弹还在飞"
        fireCooldown -= dateTime; //射击冷却计时
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::J) && fireCooldown <= 0.f) {
            Bullet bullet;
            bullet.setBulletPosition(playerTank.getTankPositon());
            bullet.setBulletDirectionn(playerTank.getTankDirection());
            bullets.push_back(bullet);
            fireCooldown = 0.25f; //射速限制：最多约 4 发/秒（可调）
        }
        // —— 敌方坦克 AI：移动 + 射击（逐个遍历，已死亡的跳过）——
        for (auto& enemy : enemyTanks) {
            if (!enemy->getEnemyTankState()) continue; //已死亡则不再行动
            enemy->update(window, dateTime);
            if (enemy->shouldShoot(dateTime)) {
                Bullet eb;
                eb.setBulletPosition(enemy->getTankPositon());
                eb.setBulletDirectionn(enemy->getTankDirection());
                enemyBullets.push_back(eb);
            }
        }
        EnemyTank::resolveOverlap(enemyTanks, window); //两两检测，重叠的互相推开
        // 敌方坦克 vs 玩家坦克：玩家视为固定障碍，敌方撞上来时被推出玩家包围盒并换方向
        EnemyTank::resolvePlayerOverlap(enemyTanks, playerTank.getTankBounds(), window);
        // 更新玩家子弹 + 碰撞检测（打中敌人）
        for (auto it = bullets.begin(); it != bullets.end();) {
            it->update(dateTime,window); //更新子弹位置
            // 撞到地图实心格（砖/石/基地）即销毁；水/草/冰可穿过
            if (map.rectBlocksBullet(it->getBulletSprite().getGlobalBounds())) {
                it->destroy();
            } else {
                // 与各敌方坦克逐一判定；一颗子弹只结算一次命中，命中后立即跳出
                for (auto& enemy : enemyTanks) {
                    if (!enemy->getEnemyTankState()) continue; //已死亡则跳过
                    if (it->isAtackTarget(it->getBulletSprite(), enemy->getEnemyTankSprite())) {
                        enemy->setHealth(1);
                        it->destroy();
                        if (!enemy->getEnemyTankState()) { // 这一击把敌人打死了：只在死亡瞬间触发一次爆炸
                            explosion.setPosition(enemy->getTankPositon());
                            explosion.startPlayAnimation();
                        }
                        break; // 命中即销毁，不再与其他敌人判定
                    }
                }
            }
            if (!it->getBulletState()) { //判断子弹的状态,死亡则销毁
                it = bullets.erase(it); //销毁子弹
            }else {
                ++it;
            }
        }
        // 更新敌方子弹（飞出窗口/撞墙即销毁；与玩家的碰撞判定可后续补充）
        for (auto it = enemyBullets.begin(); it != enemyBullets.end();) {
            it->update(dateTime, window);
            if (map.rectBlocksBullet(it->getBulletSprite().getGlobalBounds())) {
                it->destroy();
            }
            if (!it->getBulletState()) {
                it = enemyBullets.erase(it);
            } else {
                ++it;
            }
        }
        // 爆炸动画推进（startPlayAnimation 只在敌人死亡那一帧调用，不会每帧重置）
        explosion.playAnimation(dateTime);
        // 玩家坦克移动 + 碰撞：撞到敌方坦克或地图实心格则退回移动前的位置
        playerTank.update(moveDirection, window, dateTime);
        bool playerBlocked = false;
        for (auto& enemy : enemyTanks) {
            if (!enemy->getEnemyTankState()) continue; //已死亡不参与
            if (playerTank.getTankBounds().intersects(enemy->getEnemyTankSprite().getGlobalBounds())) {
                playerBlocked = true; //被敌方坦克挡住
                break;
            }
        }
        // 缩小一点判定框再测地图，避免贴墙/过窄通道时误判
        sf::FloatRect playerMapRect = playerTank.getTankBounds();
        playerMapRect.left += 6.f; playerMapRect.top += 6.f;
        playerMapRect.width -= 12.f; playerMapRect.height -= 12.f;
        if (playerBlocked || map.rectBlocksTank(playerMapRect)) {
            playerTank.setTankPosition(playerOldPos); // 回到移动前的位置
        }
        // 敌方坦克 vs 地图实心格：撞墙退回本帧起点并换方向
        for (size_t i = 0; i < enemyTanks.size(); ++i) {
            if (!enemyTanks[i]->getEnemyTankState()) continue; //已死亡不参与
            sf::FloatRect r = enemyTanks[i]->getEnemyTankSprite().getGlobalBounds();
            r.left += 6.f; r.top += 6.f;
            r.width -= 12.f; r.height -= 12.f;
            if (map.rectBlocksTank(r)) {
                enemyTanks[i]->setTankPosition(enemyOldPos[i]); // 退回本帧起点
                enemyTanks[i]->setRandomDirection();            // 换方向，避免一直顶着墙
            }
        }
        window.clear();
        map.draw(window); //先画地图（瓦片在坦克/子弹下层）
        window.draw(windowBorder); //再画边框，作为场地的背景框架
        playerTank.draw(window);
        for (auto& enemy : enemyTanks) {
            enemy->draw(window);
        }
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
