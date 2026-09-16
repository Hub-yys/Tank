#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

#include "audio/Audio.h"
#include "bullet/Bullet.h"
#include "common/GameConfig.h"
#include "enemyTank/EnemyTank.h"
#include "enemyTank/NormalTank.h"
#include "explosion/Explosion.h"
#include "level/Level.h"
#include "map/Map.h"
#include "map/MapFile.h"
#include "save/SaveGame.h"
#include "setting/Settings.h"
#include "tank/Tank.h"
#include "ui/GameOver.h"
#include "ui/LevelDesign.h"
#include "ui/LoadGame.h"
#include "ui/MapEditor.h"
#include "ui/MapSelect.h"
#include "ui/Menu.h"
#include "ui/SettingsScreen.h"
#include "ui/Sidebar.h"
#include "ui/TextTexture.h"
#include "ui/Victory.h"
#include "ui/ViewUtil.h"

// —— 一关打完之后，结果只有三种 ——
enum class GameOutcome {
    PlayerDead,    // 玩家阵亡 → 交给游戏结束界面
    Cleared,       // 本关敌人全部击毁（也可能是 F1 跳关跳过去的）→ 推进下一关
    WindowClosed,  // 窗口被关闭 → 整个程序退出
    QuitToDesktop, // 游戏内按 Esc 选了「保存并退出游戏」/「退出游戏」→ 直接关掉程序
};

// —— 一整局（新游戏从第 1 关起；加载存档则从存档那一关起）打到最后的结果 ——
enum class CampaignEnd {
    Aborted,     // 中途关了窗口，或者游戏内选了「退出游戏」
    PlayerDead,  // 玩家阵亡 → 交给游戏结束界面
    AllCleared,  // 七关全通 → 交给通关界面
};

// 一关的完整结果
struct LevelRunResult {
    GameOutcome outcome = GameOutcome::WindowClosed;
    int f1Used = 0; // 本关用了几次 F1 跳关（通关界面会提一句）
};

static LevelRunResult runGame(sf::RenderWindow& window, const Level::Params& lv,
                              int& totalScore, bool& f1Latch, Menu& pauseMenu);
static CampaignEnd runCampaign(sf::RenderWindow& window, int startLevel, Menu& pauseMenu,
                               int& totalScore, int& f1Used);
static void showLevelBanner(sf::RenderWindow& window, const std::string& text, float seconds);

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
 *功能: 关卡切换用的过场提示：黑底 + 一行大字，停留 seconds 秒。
 *      期间照常收事件（窗口被关掉就立刻返回，不会卡住关不掉）
 *参数: window 窗口; text 提示文字; seconds 停留时长（秒）
 *返回: void
 *作者: yys
**/
static void showLevelBanner(sf::RenderWindow& window, const std::string& text, float seconds) {
    const sf::Texture tex = makeTextTexture(text, 96, sf::Color(255, 214, 90));
    sf::Sprite sprite;
    if (tex.getSize().x > 0) {
        sprite.setTexture(tex, true);
        sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                      static_cast<float>(tex.getSize().y) / 2.f));
        sprite.setPosition(sf::Vector2f(GameConfig::WINDOW_WIDTH / 2.f, GameConfig::WINDOW_HEIGHT / 2.f));
    }
    sf::Clock clock;
    while (window.isOpen() && clock.getElapsedTime().asSeconds() < seconds) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
        }
        ViewUtil::apply(window); // 逻辑坐标适配
        window.clear(sf::Color::Black);
        if (tex.getSize().x > 0) window.draw(sprite);
        window.display();
    }
}

/**
 *功能: 打一整局：从 startLevel 关开始，按顺序一直打到第 7 关
 *参数: window 窗口; startLevel 起始关卡（1 起；新游戏=1，加载存档=存档里的关卡）;
 *      pauseMenu 游戏内按 Esc 弹出的暂停菜单（在 main 里只构造一次，GDI+ 渲染慢）;
 *      totalScore 输出：全程累计积分; f1Used 输出：本局一共用了几次 F1 跳关
 *返回: CampaignEnd 本局结局
 *作者: yys
**/
static CampaignEnd runCampaign(sf::RenderWindow& window, int startLevel, Menu& pauseMenu,
                               int& totalScore, int& f1Used) {
    // 关卡配置在开局时读一次：中途去改配置也不影响正在进行的一局
    const std::vector<Level::Params> levels = Level::load();
    totalScore = 0;
    f1Used = 0;
    bool f1Latch = false; // F1 的按键锁：按住不放不会连着跳掉好几关

    // 已经打到第几关（0 起）。加载存档时直接从存档那一关开始
    int reached = std::max(0, startLevel - 1);
    if (reached >= Level::COUNT) reached = 0; // 存档里的关卡号越界 → 退回第 1 关

    for (; reached < Level::COUNT; ++reached) {
        const Level::Params& lv = levels[static_cast<size_t>(reached)];
        showLevelBanner(window, "第 " + std::to_string(lv.index) + " 关", 1.2f);
        if (!window.isOpen()) return CampaignEnd::Aborted;

        const LevelRunResult run = runGame(window, lv, totalScore, f1Latch, pauseMenu);
        f1Used += run.f1Used;
        if (run.outcome == GameOutcome::WindowClosed ||
            run.outcome == GameOutcome::QuitToDesktop) {
            return CampaignEnd::Aborted; // 关了窗口 / 游戏内选了「退出游戏」
        }
        if (run.outcome == GameOutcome::PlayerDead) return CampaignEnd::PlayerDead;
        // Cleared：什么也不用做，循环自己推进到下一关
    }
    return CampaignEnd::AllCleared; // 七关全通
}

/**
 *功能: 游戏主入口：初始化窗口，然后循环「开始菜单 → 一局游戏 → 结束/通关界面」
 *参数: 无
 *返回: int 程序退出码
 *作者: yys
**/
int main() {
    system("chcp 65001 > nul");
    srand(static_cast<unsigned>(time(nullptr))); // 随机种子（敌人移动/射击用）

    // —— 读取上次保存的设置，并立刻应用（音量 + 显示模式）——
    const Settings settings = Settings::load();
    Audio::instance().setVolume(settings.volume);

    // 窗口按设置里的显示模式创建：全屏用桌面分辨率，窗口模式用 2300×1320。
    // 两种模式下**逻辑坐标都是 2300×1320**，全屏多出来的地方由 ViewUtil
    // 做等比缩放 + 居中黑边（letterbox），所以界面代码完全不用管分辨率
    sf::RenderWindow window;
    if (settings.fullscreen) {
        window.create(sf::VideoMode::getDesktopMode(), "Tank", sf::Style::Fullscreen);
    } else {
        window.create(sf::VideoMode(static_cast<unsigned int>(GameConfig::WINDOW_WIDTH),
                                    static_cast<unsigned int>(GameConfig::WINDOW_HEIGHT)),
                      "Tank", sf::Style::Default);
    }
    ViewUtil::reset();
    ViewUtil::apply(window);
    // 菜单 / 结束界面只构造一次（GDI+ 生成文字纹理较慢），
    // 每一局的游戏状态在 runGame() 里重新初始化
    Menu menu;
    GameOver gameOverScreen;
    Victory victoryScreen;

    // —— 游戏内的「暂停」菜单（游戏中按 Esc 弹出）——
    //    复用通用 Menu：黑底 + 大标题 + 列表，和其他界面同一套风格。
    //    closeOnEscape=false：这里 Esc 表示"继续游戏"，不能把窗口关掉
    Menu::Config pauseCfg;
    pauseCfg.title = "暂停";
    pauseCfg.subtitle = "PAUSED";
    pauseCfg.controlHint = "↑↓ / W S 选择    回车 / 左键 确认    Esc 继续游戏";
    pauseCfg.closeOnEscape = false;
    pauseCfg.items = {
            {"保存并退出游戏", 0},
            {"退出游戏",       1},
    };
    Menu pauseMenu(pauseCfg);

    // 外层循环：开始菜单 → 一局游戏 → 游戏结束（或通关）→ 回到开始菜单
    while (window.isOpen()) {
        int startLevel = 1; // 本局从第几关开始（「加载游戏」会改成存档里的关卡）
        const int action = menu.run(window);
        if (action == Menu::EXIT) break;          // 选中「退出游戏」/ 按 Esc / 关闭窗口 → 结束程序
        if (action == Menu::MAP_EDITOR) {         // 「地图编辑」→ 整套编辑流程
            runEditorFlow(window);
            continue;                             // 从编辑流程出来后回到开始菜单
        }
        if (action == Menu::LEVEL_DESIGN) {       // 「关卡设计」→ 给 7 个关卡各配一张地图
            LevelDesign design;
            design.run(window);                   // 保存或取消都回主菜单
            continue;
        }
        if (action == Menu::SETTINGS) {           // 「设置」→ 显示模式（窗口/全屏）+ 游戏音量
            SettingsScreen screen;
            if (screen.run(window) != 0) break;   // 窗口在设置界面里被关掉 → 退出程序
            continue;
        }
        if (action == Menu::LOAD_GAME) {           // 「加载游戏」→ 挑一条存档，从那一关接着打
            LoadGame loadScreen;
            int levelIndex = 1;
            const int picked = loadScreen.run(window, levelIndex);
            if (picked == -2) break;               // 窗口在加载界面里被关掉 → 退出程序
            if (picked != 0) continue;             // Esc / 一条存档都没有 → 回主菜单
            startLevel = levelIndex;
        } else if (action != Menu::START_GAME) {
            continue;                              // 其余情况（理论上不会发生）留在菜单
        }

        // —— 开局：从 startLevel 关一路打到第 7 关 ——
        int totalScore = 0;   // 全程累计积分（每关结束把该关得分并进来）
        int f1Used = 0;       // 本局一共用了几次 F1 跳关
        const CampaignEnd end = runCampaign(window, startLevel, pauseMenu, totalScore, f1Used);

        if (end == CampaignEnd::Aborted) break;   // 关了窗口 / 游戏内选了「退出游戏」→ 退出程序
        if (end == CampaignEnd::AllCleared) {     // 七关全通 → 通关界面
            if (victoryScreen.run(window, totalScore, f1Used) != Victory::RESTART) break;
            continue;
        }
        if (gameOverScreen.run(window) != GameOver::RESTART) break; // 中途阵亡
    }
    return 0;
}

/**
 *功能: 运行一关：地图/坦克/子弹等都是局内局部状态，每关重新初始化
 *参数: window 窗口; lv 本关配置（地图 + 难度）;
 *      totalScore 全程累计积分（出关时把本关得分并进去）;
 *      f1Latch F1 按键锁（跨关卡保持，避免按住 F1 连跳数关）
 *返回: LevelRunResult 本关结局 + 本关用了几次 F1
 *作者: yys
**/
static LevelRunResult runGame(sf::RenderWindow& window, const Level::Params& lv,
                              int& totalScore, bool& f1Latch, Menu& pauseMenu) {
    LevelRunResult result;

    // —— 地图：按本关配置加载对应的地图文件 ——
    //    配置里的地图名读不到（被删/改名）时保留 Map 的内置布局兜底，
    //    不让游戏因为少一个地图文件就跑不起来
    Map map;
    if (!lv.mapName.empty()) {
        std::vector<std::string> rows;
        if (MapFile::load(MapFile::directory() + lv.mapName + ".txt", rows)) {
            map.applyLayout(rows);
        }
    }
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

    // —— 敌方坦克刷新管理（数量与节奏全部来自本关配置，见 Level::defaults）——
    //    出生点：地图里 'E' 标记
    //    开局出生 enemyInitial 只；场上最多同时 enemyMaxAlive 只；
    //    一关总共刷新 enemyTotal 只（打光即过关）
    //    补充节奏看场上数量：>= enemyCrowdThreshold 只时按兵不动（enemySpawnIntervalSlow），
    //                        < enemyCrowdThreshold 只时加快补充（enemySpawnIntervalFast）
    const int enemyTotal = lv.enemyTotal;               // 本关敌方坦克总数
    const int enemyMaxAlive = lv.enemyMaxAlive;         // 场上同时存在的上限
    const int enemyInitial = lv.enemyInitial;           // 开局出生数量
    const int enemyCrowdThreshold = 3;                  // 场上达到这个数量算"拥挤"
    const float enemySpawnIntervalSlow = lv.spawnSlow;  // 场上够多人时的补充间隔（秒）
    const float enemySpawnIntervalFast = lv.spawnFast;  // 场上人少时的补充间隔（秒）
    const std::vector<sf::Vector2f>& enemySpawnPoints = map.getEnemySpawnPoints();
    int enemySpawnedCount = 0;             // 已刷新数量
    size_t nextSpawnIndex = 0;             // 轮流使用出生点
    float enemySpawnTimer = 0.f;           // 补充计时器

    // 在出生点刷新一辆敌方坦克（多个点轮流用；点被占就换下一个，都被占则放弃本次）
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
            // —— 按本关难度给这只敌人上强度（越靠后的关卡越硬、越快、射得越密）——
            EnemyTank& fresh = *enemyTanks.back();
            fresh.setMaxHealth(lv.enemyHealth);
            fresh.setMoveSpeed(lv.enemySpeed);
            fresh.setShootIntervalRange(lv.enemyShootMin, lv.enemyShootMax);
            fresh.preOverBorder(window); // 出生点在最上行贴边格，钳制进边框
            nextSpawnIndex = (idx + 1) % enemySpawnPoints.size();
            ++enemySpawnedCount;
            return true;
        }
        return false;
    };

    // 开局先出生 enemyInitial 只
    for (int i = 0; i < enemyInitial; ++i) {
        if (!spawnEnemy()) break;
    }
    EnemyTank::resolveOverlap(enemyTanks, window); // 出生后立即推开相互重叠的坦克
    // —— 右侧信息栏：关卡进度 / 敌方剩余数量 / 玩家生命值 / 玩家积分 ——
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
    bool levelCleared = false;    //F1 后门：置位表示本关判定通过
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

            // —— Esc：弹出暂停菜单（保存并退出游戏 / 退出游戏）——
            //    阵亡收尾期间不响应，免得爆炸动画播到一半被打断
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape &&
                !playerDead) {
                const int choice = pauseMenu.run(window);
                if (!window.isOpen()) return result; // 在暂停菜单里把窗口关了
                if (choice != Menu::EXIT) {
                    // 「保存并退出游戏」（choice=0）：存下当前关卡与存档时刻
                    if (choice == 0) {
                        if (SaveGame::save(lv.index)) {
                            showLevelBanner(window, "已存档  ·  关卡 " + std::to_string(lv.index), 1.2f);
                        } else {
                            showLevelBanner(window, "存档写入失败：无法写入 " + SaveGame::directory(), 1.8f);
                        }
                        if (!window.isOpen()) return result; // 提示期间关了窗口
                    }
                    result.outcome = GameOutcome::QuitToDesktop; // 两个选项都是直接关掉程序
                    return result;
                }
                // choice == EXIT：按 Esc 关掉暂停菜单 → 继续这一局。
                // 长按 Esc 会在事件队列里留下连发的 KeyPressed，先清干净，
                // 否则刚恢复游戏就又被立刻暂停一次
                sf::Event drain{};
                while (window.pollEvent(drain)) {
                    if (drain.type == sf::Event::Closed) window.close();
                }
            }
        }
        // —— F1 后门：直接通关当前关卡 ——
        //    用 f1Latch 做按键锁：按住不放只算一次，否则通关后进入下一关会被立刻又跳掉。
        //    松手后才解锁，所以连按两下 F1 才是"跳两关"
        {
            const bool f1Down = sf::Keyboard::isKeyPressed(sf::Keyboard::F1);
            if (f1Down && !f1Latch && !playerDead && !levelCleared) {
                f1Latch = true;
                ++result.f1Used;
                levelCleared = true;
                showLevelBanner(window, "F1 跳关  ·  本关通过", 1.0f);
                if (!window.isOpen()) return result; // 提示期间把窗口关了
            }
            if (!f1Down) f1Latch = false;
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
            Audio::instance().play(Audio::Shoot); // 玩家开炮音效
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
                Audio::instance().play(Audio::EnemyShoot); // 敌方开炮（音调更低，能听出区别）
            }
        }
        // —— 敌方坦克补充：场上人多时按慢节奏补，人少时加快（参数来自本关配置）——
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
                Audio::instance().play(Audio::HitWall); // 打中地形
                it->destroy();
            } else {
                // 与各敌方坦克逐一判定；一颗子弹只结算一次命中，命中后立即跳出
                for (auto& enemy : enemyTanks) {
                    if (!enemy->getEnemyTankState()) continue; //已死亡则跳过
                    if (it->isAtackTarget(it->getBulletSprite(), enemy->getEnemyTankSprite())) {
                        enemy->setHealth(1);
                        it->destroy();
                        // 打死了是爆炸声，没打死只是"当"一声命中声（setHealth 之后状态已是最终的）
                        Audio::instance().play(enemy->getEnemyTankState() ? Audio::HitWall : Audio::Explode);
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
                Audio::instance().play(Audio::HitWall); // 打中地形
                it->destroy();
            }
            // 命中玩家坦克：扣 1 点生命值，子弹销毁。
            // 只有生命值掉到 0（本局阵亡）才播放爆炸动画：
            // 之前只要被命中就播爆炸，扣血和爆炸对不上
            if (!playerDead && it->getBulletState() &&
                playerTank.getTankBounds().intersects(it->getBulletSprite().getGlobalBounds())) {
                playerTank.setHealth(1);
                it->destroy();
                Audio::instance().play(playerTank.isAlive() ? Audio::HitWall : Audio::Explode);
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
        ViewUtil::apply(window); // 逻辑坐标适配（窗口 / 全屏切换后自动跟上）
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
        // 右侧信息栏：关卡进度 / 敌方坦克剩余数量 / 玩家生命值 / 玩家积分
        // （剩余数量 = 本关总数 - 已击毁数，包含还没出场的那部分）
        sidebar.draw(window, enemyTotal - enemyKilledCount, playerTank.getHealth(), playerScore,
                     lv.index, Level::COUNT);
        moveDirection = sf::Vector2f(0.f, 0.f); //重置移动方向向量
        window.display();
        // —— 过关判定：本关敌人全部击毁（或者按了 F1 后门）——
        if (!playerDead && (levelCleared || enemyKilledCount >= enemyTotal)) {
            totalScore += playerScore; // 本关得分计入全程总分
            result.outcome = GameOutcome::Cleared;
            return result;
        }
        if (playerDead) {
            // 生命值已归零：再停留 deathDelay 秒让爆炸动画播完（画面上能看清坦克被炸掉），
            // 然后把本局结束这件事交回主循环，由它显示游戏结束界面
            deathDelayTimer += dateTime;
            if (deathDelayTimer >= deathDelay) {
                totalScore += playerScore; // 阵亡也把本关已拿到的分数计入总账
                result.outcome = GameOutcome::PlayerDead;
                return result;
            }
        }
    }
    return result; // 窗口被关闭（outcome 保持默认的 WindowClosed）
}
