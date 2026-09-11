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
#include "map/MapFile.h"
#include "tank/Tank.h"
#include "ui/GameOver.h"
#include "ui/MapEditor.h"
#include "ui/MapSelect.h"
#include "ui/Menu.h"
#include "ui/Sidebar.h"

static bool runGame(sf::RenderWindow& window); // 前置声明（定义在 main 之后）

/**
 *功能: 地图编辑流程：二级菜单（新建地图 / 修改地图 / 返回主菜单）→
 *      新建则进空白编辑器；修改则先列出已有地图的缩略图，双击某张进入编辑。
 *      任何一层按 Esc / 点「返回」都回到上一级，直到回到主菜单
 *参数: window 窗口
 *返回: void
 *作者: yys
**/
static void runEditorFlow(sf::RenderWindow& window) {
    // 二级菜单（文字纹理走 GDI+，生成较慢，整段流程只构造一次）
    Menu::Config cfg;
    cfg.title = "地图编辑";
    cfg.subtitle = "MAP EDITOR";
    cfg.controlHint = "↑↓ / W S 选择    鼠标悬停选中    回车 / 空格 / 左键 确认    Esc 返回主菜单";
    cfg.items = {
            {"新建地图",   0},
            {"修改地图",   1},
            {"返回主菜单", Menu::EXIT}, // EXIT 在这层表示"回到上一级"
    };
    Menu editorMenu(cfg);

    while (window.isOpen()) {
        const int action = editorMenu.run(window);
        if (action == Menu::EXIT) return; // Esc / 关闭窗口 / 选了「返回主菜单」
        if (action == 0) {
            MapEditor editor; // 新建地图：空白画布
            editor.run(window);
        } else if (action == 1) {
            MapSelect select; // 修改地图：列出现有地图的缩略图
            std::string mapName;
            std::vector<std::string> rows;
            if (!select.run(window, mapName, rows)) continue; // Esc 回二级菜单
            MapEditor editor;
            editor.loadFrom(rows, mapName);
            editor.run(window);
        }
    }
}

/**
 *功能: 游戏主入口：初始化窗口，然后循环「开始菜单 → 一局游戏 → 游戏结束界面」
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
    // 菜单 / 结束界面只构造一次（GDI+ 生成文字纹理较慢），
    // 每一局的游戏状态在 runGame() 里重新初始化
    Menu menu;
    GameOver gameOverScreen;
    // 外层循环：开始菜单 → 一局游戏 → 游戏结束界面 → 回到开始菜单
    while (window.isOpen()) {
        const int action = menu.run(window);
        if (action == Menu::EXIT) break;          // 选中「退出游戏」/ 按 Esc / 关闭窗口 → 结束程序
        if (action == Menu::MAP_EDITOR) {         // 「地图编辑」→ 整套编辑流程
            runEditorFlow(window);
            continue;                             // 从编辑流程出来后回到开始菜单
        }
        if (action != Menu::START_GAME) continue; // 其余情况（理论上不会发生）留在菜单
        const bool playerDead = runGame(window);
        if (!playerDead) break;                          // 游戏途中关闭了窗口 → 退出程序
        if (gameOverScreen.run(window) != GameOver::RESTART) break;
    }
    return 0;
}

/**
 *功能: 运行一局游戏：地图/坦克/子弹等都是局内局部状态，每局重新初始化
 *参数: window 窗口
 *返回: bool true=玩家生命值耗尽（该进结束界面）；false=窗口被关闭（直接退出程序）
 *作者: yys
**/
static bool runGame(sf::RenderWindow& window) {
    // —— 地图：默认 15×10 战场，左上角贴在左边框内沿（坦克/子弹的格子碰撞用它）——
    Map map;
    // —— 场地边框：沿游戏场地（地图区域）画一圈黄色边框 ——
    //    （坦克/子弹的边界钳制也以边框内沿为准，见 GameConfig::BORDER_THICKNESS）
    //    注意尺寸用的是场地大小而不是窗口大小：窗口右边还有信息栏
    sf::RectangleShape windowBorder(sf::Vector2f(
            GameConfig::FIELD_WIDTH - 2.f * GameConfig::BORDER_THICKNESS,
            GameConfig::FIELD_HEIGHT - 2.f * GameConfig::BORDER_THICKNESS));
    windowBorder.setPosition(sf::Vector2f(GameConfig::BORDER_THICKNESS, GameConfig::BORDER_THICKNESS));
    windowBorder.setFillColor(sf::Color::Transparent); //中间透明，只显示边框
    windowBorder.setOutlineThickness(GameConfig::BORDER_THICKNESS); //边框向内/外各占一半
    windowBorder.setOutlineColor(sf::Color::Yellow); //黄色边框
    Tank playerTank;
    // 玩家出生点由地图里的 'P' 标记决定（地图没标 P 时用兜底位置）；
    // P 若在贴边的格子上，出生中心会超出边框，这里再钳制一次到边框内
    playerTank.setTankPosition(map.getPlayerSpawnCenter());
    playerTank.preOverBorder(window);
    Explosion explosion;
    //存放敌方坦克容器：必须存指针，直接存 EnemyTank 值会发生"对象切片"，
    //NormalTank 的派生部分会被切掉退化成基类，所以这里用 unique_ptr
    std::vector<std::unique_ptr<EnemyTank>> enemyTanks;

    // —— 敌方坦克刷新管理 ——
    //    出生点：地图里 'E' 标记（最上方一行 最左/中间/最右）
    //    开局出生 3 只；场上最多同时 5 只；一关总共刷新 20 只
    //    补充节奏看场上数量：>= 3 只时每 7 秒补 1 只（放慢，避免一下挤满），
    //                        < 3 只时每 3 秒补 1 只（加快，避免场面太空）
    const int enemyTotal = 20;               // 本关敌方坦克总数
    const int enemyMaxAlive = 5;             // 场上同时存在的上限
    const int enemyInitial = 3;              // 开局出生数量
    const int enemyCrowdThreshold = 3;       // 场上达到这个数量算"拥挤"
    const float enemySpawnIntervalSlow = 7.f; // 场上 >= 3 只时的补充间隔（秒）
    const float enemySpawnIntervalFast = 3.f; // 场上 < 3 只时的补充间隔（秒）
    const std::vector<sf::Vector2f>& enemySpawnPoints = map.getEnemySpawnPoints();
    int enemySpawnedCount = 0;             // 已刷新数量
    size_t nextSpawnIndex = 0;             // 轮流使用出生点
    float enemySpawnTimer = 0.f;           // 补充计时器

    // 在出生点刷新一辆敌方坦克（三个点轮流用；点被占就换下一个，都被占则放弃本次）
    auto spawnEnemy = [&]() -> bool {
        if (enemySpawnedCount >= enemyTotal || enemySpawnPoints.empty()) return false;
        for (size_t i = 0; i < enemySpawnPoints.size(); ++i) {
            const size_t idx = (nextSpawnIndex + i) % enemySpawnPoints.size();
            const sf::Vector2f pos = enemySpawnPoints[idx];
            bool occupied = false;
            for (const auto& e : enemyTanks) {
                if (!e->getEnemyTankState()) continue; // 已死亡不算占用
                if (e->getEnemyTankSprite().getGlobalBounds().contains(pos.x, pos.y)) {
                    occupied = true;
                    break;
                }
            }
            if (occupied) continue;
            // 目前只刷普通坦克（e1/e2/e3 三种外观随机，击杀各 100 分）。
            // 精英坦克(300 分)/首领坦克(500 分)的贴图与属性还没做，
            // 以后接进来时在这里分出类型即可：NormalTank 换成对应子类，
            // 或构造后调用 setTankKind(EnemyTank::TankKind::Elite / Boss)，
            // 加分逻辑在下面击毁处统一取 getScoreValue()，不用改
            NormalTank::Skin skin = static_cast<NormalTank::Skin>(rand() % 3); // 0/1/2 → E1/E2/E3
            enemyTanks.emplace_back(std::make_unique<NormalTank>(skin, pos));
            enemyTanks.back()->preOverBorder(window); // 出生点在最上行贴边格，钳制进边框
            nextSpawnIndex = (idx + 1) % enemySpawnPoints.size();
            ++enemySpawnedCount;
            return true;
        }
        return false;
    };

    // 开局先出生 3 只（最左/中间/最右 各一只）
    for (int i = 0; i < enemyInitial; ++i) {
        if (!spawnEnemy()) break;
    }
    EnemyTank::resolveOverlap(enemyTanks, window); // 出生后立即推开相互重叠的坦克
    // —— 右侧信息栏：敌方剩余数量 / 玩家生命值 / 玩家积分 ——
    //    文字纹理走 GDI+ 生成较慢，所以只构造一次，循环里只更新数值
    Sidebar sidebar;
    int enemyKilledCount = 0; //已击毁的敌方坦克数量（算剩余数量和积分用）
    int playerScore = 0;      //玩家积分（击毁敌方坦克获得，见 EnemyTank::getScoreValue）
    std::vector<Bullet> bullets;  //存放玩家子弹
    std::vector<Bullet> enemyBullets;  //存放敌方子弹
    sf::Vector2f moveDirection; //坦克的移动方向
    float fireCooldown = 0.f; //射击冷却计时器（限制射速，避免一次按键打出多颗子弹）
    // —— 玩家阵亡收尾 ——
    //    生命值归零后不能立刻弹游戏结束界面，否则那 0.3 秒的爆炸动画根本来不及看清，
    //    所以先让战场继续渲染 deathDelay 秒把爆炸播完，再交回主循环显示结束界面
    bool playerDead = false;      //生命值是否已归零
    float deathDelayTimer = 0.f;  //阵亡后已停留的时间（秒）
    const float deathDelay = 0.6f; //阵亡后停留时长（秒），需大于爆炸动画总时长（2 帧 × 0.15 秒）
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
        //    玩家阵亡后不再响应操作（爆炸动画播放期间只是"收尾"，不接受输入）
        if (!playerDead) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) moveDirection = {0.f, -1.f}; //向上
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) moveDirection = {0.f, 1.f}; //向下
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) moveDirection = {-1.f, 0.f}; //向左
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) moveDirection = {1.f, 0.f}; //向右
        }
        // —— 射击：J 键改为每帧检测 + 射速限制 ——
        //    原代码把发射放在 pollEvent 事件循环里，按住 J 时队列里每个事件
        //    （按键重复、鼠标移动等）都会生成一颗子弹，一次按键实际打出好几颗
        //    重叠子弹，导致敌人血量掉得比预期快、命中移除后"子弹还在飞"
        fireCooldown -= dateTime; //射击冷却计时
        if (!playerDead && sf::Keyboard::isKeyPressed(sf::Keyboard::J) && fireCooldown <= 0.f) {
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
        // —— 敌方坦克补充：场上 >= 3 只时每 7 秒补 1 只，< 3 只时每 3 秒补 1 只
        //    （补到 5 只上限为止，总数上限 20）——
        {
            int aliveCount = 0;
            for (const auto& enemy : enemyTanks) {
                if (enemy->getEnemyTankState()) ++aliveCount;
            }
            const float interval = (aliveCount >= enemyCrowdThreshold)
                                   ? enemySpawnIntervalSlow
                                   : enemySpawnIntervalFast;
            enemySpawnTimer += dateTime;
            if (enemySpawnTimer >= interval) {
                enemySpawnTimer = 0.f; // 到点最多补 1 只
                if (aliveCount < enemyMaxAlive) {
                    spawnEnemy(); // 出生点被占/已刷满时内部会直接返回 false
                }
            }
        }
        EnemyTank::resolveOverlap(enemyTanks, window); //两两检测，重叠的互相推开
        // 敌方坦克 vs 玩家坦克：玩家视为固定障碍，敌方撞上来时被推出玩家包围盒并换方向
        EnemyTank::resolvePlayerOverlap(enemyTanks, playerTank.getTankBounds(), window);
        // 更新玩家子弹 + 碰撞检测（打中敌人）
        for (auto it = bullets.begin(); it != bullets.end();) {
            it->update(dateTime,window); //更新子弹位置
            // 撞到地图实体即销毁：砖墙会打掉受击的半边（第二发才整块消失），
            // 石头/基地只阻挡；水/草/冰可穿过
            if (map.bulletHit(it->getBulletSprite().getGlobalBounds(), it->getBulletDirection())) {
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
                            // —— 加分：普通坦克 100 / 精英坦克 300 / 首领坦克 500 ——
                            //    （得分表在 EnemyTank::getScoreValue 里，按坦克类型取；
                            //      击毁数同时用于信息栏的"敌方坦克剩余数量"）
                            playerScore += enemy->getScoreValue();
                            ++enemyKilledCount;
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
        // 更新敌方子弹（飞出窗口/命中地图即销毁）
        for (auto it = enemyBullets.begin(); it != enemyBullets.end();) {
            it->update(dateTime, window);
            if (map.bulletHit(it->getBulletSprite().getGlobalBounds(), it->getBulletDirection())) {
                it->destroy();
            }
            // 命中玩家坦克：扣 1 点生命值，子弹销毁。
            // 只有生命值掉到 0（本局阵亡）才播放爆炸动画：
            // 之前只要被命中就播爆炸，扣血和爆炸对不上
            if (!playerDead && it->getBulletState() &&
                playerTank.getTankBounds().intersects(it->getBulletSprite().getGlobalBounds())) {
                playerTank.setHealth(1);
                it->destroy();
                if (!playerTank.isAlive()) { // 生命值归零：阵亡，开始播爆炸
                    playerDead = true;
                    deathDelayTimer = 0.f;
                    explosion.setPosition(playerTank.getTankPositon());
                    explosion.startPlayAnimation();
                }
            }
            if (!it->getBulletState()) {
                it = enemyBullets.erase(it);
            } else {
                ++it;
            }
        }
        // 爆炸动画推进（startPlayAnimation 只在敌人死亡/玩家阵亡那一帧调用，不会每帧重置）
        explosion.playAnimation(dateTime);
        // 玩家坦克移动 + 碰撞：撞到敌方坦克或地图实心格则退回移动前的位置
        if (!playerDead) playerTank.update(moveDirection, window, dateTime); //阵亡后不再移动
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
        // 注意：本帧中途可能刷新出新坦克（enemyTanks 会比 enemyOldPos 长），
        //       新坦克没有"移动前位置"记录，所以只遍历帧开始时就存在的那些，
        //       否则 enemyOldPos[i] 会越界（vector 断言失败崩溃）
        for (size_t i = 0; i < enemyTanks.size() && i < enemyOldPos.size(); ++i) {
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
        if (!playerDead) playerTank.draw(window); //阵亡后由爆炸动画取代玩家坦克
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
        // 右侧信息栏：敌方坦克剩余数量 / 玩家生命值 / 玩家积分
        // （剩余数量 = 本关总数 - 已击毁数，包含还没出场的那部分）
        sidebar.draw(window, enemyTotal - enemyKilledCount, playerTank.getHealth(), playerScore);
        moveDirection = sf::Vector2f(0.f, 0.f); //重置移动方向向量
        window.display();
        if (playerDead) {
            // 生命值已归零：再停留 deathDelay 秒让爆炸动画播完（画面上能看清坦克被炸掉），
            // 然后把本局结束这件事交回主循环，由它显示游戏结束界面
            deathDelayTimer += dateTime;
            if (deathDelayTimer >= deathDelay) return true;
        }
    }
    return false; // 窗口被关闭
}
