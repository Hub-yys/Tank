#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

#include "audio/Audio.h"
#include "bullet/Bullet.h"
#include "common/GameConfig.h"
#include "common/GamePaths.h"
#include "common/PlayerBuild.h"
#include "enemyTank/EliteTank.h"
#include "enemyTank/SuperTank.h"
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
#include "ui/HelpScreen.h"
#include "ui/Shop.h"
#include "ui/Sidebar.h"
#include "ui/TextTexture.h"
#include "ui/Victory.h"
#include "ui/ViewUtil.h"
#include "prop/Prop.h"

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
                              int& totalScore, bool& f1Latch, bool& f2Latch, Menu& pauseMenu,
                              PlayerBuff& buff, const PlayerBuild& build);
static CampaignEnd runCampaign(sf::RenderWindow& window, int startLevel, Menu& pauseMenu,
                               int& totalScore, int& f1Used);
static void showLevelBanner(sf::RenderWindow& window, const std::string& text, float seconds,
                               bool keyToSkip = false);

/**
 *功能: 地图编辑流程：二级菜单（新建地图 / 修改地图 / 返回主菜单）。
 *      新建则进空白编辑器；修改则先列出已有地图的缩略图，双击某张进入编辑。
 *      任何一层按 Esc / 点「返回」都回到上一级，直到回到主菜单。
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
            {"返回主菜单", Menu::EXIT}, // EXIT 在这层表示回到上一级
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
 *      keyToSkip true = 允许按 回车 / 空格 提前结束（过关收尾用：玩家不想干等就别让他等）
 *                普通的过场提示不需要，保持默认（false）
 *返回: void
 *作者: yys
**/
static void showLevelBanner(sf::RenderWindow& window, const std::string& text, float seconds,
                            bool keyToSkip) {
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
            // 过关收尾：回车 / 空格 = 不等了，现在就走（去商店 / 下一关）
            if (keyToSkip && event.type == sf::Event::KeyPressed &&
                (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space)) {
                return;
            }
        // 这里用 isKeyPressed 轮询而不是等 KeyPressed 事件：注入式按键能改到键盘状态
        // （所以 F1 / F2 的轮询一直有效），但按键事件不一定送得到窗口。
        // 刚弹出的一瞬间不响应，免得过关前按着的那一下直接穿透进来。
        if (keyToSkip && clock.getElapsedTime().asSeconds() >= 0.25f &&
            (sf::Keyboard::isKeyPressed(sf::Keyboard::Enter) ||
             sf::Keyboard::isKeyPressed(sf::Keyboard::Space))) {
            return;
        }
        }
        ViewUtil::apply(window); // 逻辑坐标适配
        window.clear(sf::Color::Black);
        if (tex.getSize().x > 0) window.draw(sprite);
        window.display();
    }
}

/**
 *功能: 打一整局：从 startLevel 关开始，按顺序一直打到第 7 关
 *参数: window 窗口; startLevel 起始关卡（1 起；新游戏 1，加载存档用存档里的关卡）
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
    // 道具增益：整局保留，跨关也带着走；只有整局结束（阵亡 / 通关）才随它一起销毁
    PlayerBuff buff;
    // 积分商店里买来的东西（机型 / 额外生命）：同样整局保留，跨关带着走
    PlayerBuild build;
    // 商店界面：文字纹理走 GDI+ 生成较慢，一整局只构造一次，每关复用。
    Shop shop;
    bool f1Latch = false; // F1 的按键锁：按住不放不会连着跳掉好几关
    bool f2Latch = false; // F2 的按键锁（清场后立刻过关进下一关，同样要防连触）

    // 已经打到第几关（0 起）。加载存档时直接从存档那一关开始
    int reached = std::max(0, startLevel - 1);
    if (reached >= Level::COUNT) reached = 0; // 存档里的关卡号越界 → 退回第 1 关

    for (; reached < Level::COUNT; ++reached) {
        const Level::Params& lv = levels[static_cast<size_t>(reached)];
        showLevelBanner(window, "第 " + std::to_string(lv.index) + " 关", 1.2f);
        if (!window.isOpen()) return CampaignEnd::Aborted;

        const LevelRunResult run = runGame(window, lv, totalScore, f1Latch, f2Latch, pauseMenu, buff, build);
        f1Used += run.f1Used;
        if (run.outcome == GameOutcome::WindowClosed ||
            run.outcome == GameOutcome::QuitToDesktop) {
            return CampaignEnd::Aborted; // 关了窗口 / 游戏内选了「退出游戏」
        }
        if (run.outcome == GameOutcome::PlayerDead) return CampaignEnd::PlayerDead;
        // Cleared：先逛一趟积分商店，再打下一关
        // 第 7 关之后不开店 —— 那时已经没有「下一关」可用了，打完直接进通关界面
        if (reached + 1 < Level::COUNT) {
            if (shop.run(window, totalScore, buff, build, lv.index) == Shop::QUIT) {
                return CampaignEnd::Aborted; // 在商店里把窗口关了
            }
        }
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

    // —— 把工作目录切到资源根目录（开发时=项目根，安装后=安装目录）——
    //    这样代码里的相对路径（"map/"、"saves/"、"settings.cfg"）都落在同一处，
    //    装到别人的机器上也照样找得到图片和音效
    GamePaths::setWorkingDirectory();
    srand(static_cast<unsigned>(time(nullptr))); // 随机种子（敌人移动/射击用）

    // —— 读取上次保存的设置，并立刻应用（音量 + 显示模式）——
    const Settings settings = Settings::load();
    Audio::instance().setVolume(settings.volume);

    // 窗口按设置里的显示模式创建：全屏用桌面分辨率，窗口模式用逻辑尺寸 2250×1320。
    // 两种模式下**逻辑坐标都是 2250×1320**，全屏多出来的地方由 ViewUtil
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
            {"操作说明",       2},   // 原地打开说明，回来继续这一局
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
            if (screen.run(window) != 0) break;   // 窗口在设置界面里被关闭 → 退出程序
            continue;
        }
        if (action == Menu::HELP) {               // 「操作说明」→ 两页：按键 / 玩法规则
            HelpScreen help;
            if (help.run(window) != 0) break;     // 窗口在说明界面里被关闭 → 退出程序
            continue;
        }
        if (action == Menu::LOAD_GAME) {           // 「加载游戏」→ 挑一条存档，从那一关接着打
            LoadGame loadScreen;
            int levelIndex = 1;
            const int picked = loadScreen.run(window, levelIndex);
            if (picked == -2) break;               // 窗口在加载界面里被关闭 → 退出程序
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
 *参数: window 窗口; lv 本关配置（地图 + 难度）
 *      totalScore 全程累计积分（出关时把本关得分并进去）
 *      f1Latch F1 按键锁（跨关卡保持，避免按住 F1 连跳数关）
 *      f2Latch F2 按键锁（同上，避免按住 F2 把后面几关连着清掉）
 *返回: LevelRunResult 本关结局 + 本关用了几次 F1
 *作者: yys
**/
/**
 *功能: 机型带来的属性加成 —— 需求：每买一档机型，**全属性**各 +1 级
 *      （机型Ⅴ 那一档 +2）。生命 / 防御在别处叠加（见 runGame 里的开局设置），
 *      这里负责攻速 / 移速 / 攻击力三项，叠在道具增益之上
 *      （换算和上限都复用 PlayerBuff 自己的逻辑）
 *参数: buff 道具增益; build 商店买的机型档
 *返回: PlayerBuff 叠加后的副本（只用于取数值 / 侧栏显示，不写回）
 *作者: yys
**/
static PlayerBuff buffWithModel(const PlayerBuff& buff, const PlayerBuild& build) {
    PlayerBuff t = buff;
    t.moveSpeedLevel += build.statBonusLevels();
    t.fireRateLevel += build.statBonusLevels();
    t.damageLevel += build.statBonusLevels();   // 买机型也涨攻击力（全属性 +1）
    return t;
}

static LevelRunResult runGame(sf::RenderWindow& window, const Level::Params& lv,
                              int& totalScore, bool& f1Latch, bool& f2Latch, Menu& pauseMenu,
                              PlayerBuff& buff, const PlayerBuild& build) {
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
    // 商店买来的东西在这里生效：机型（换模型）、额外生命、以及机型带来的全属性加成
    // —— 机型加成 = 生命 / 攻击力 / 移速 / 攻速 / 防御力 各 +1 级（机型Ⅴ 那档 +2）
    playerTank.setModel(build.modelIndex);
    playerTank.addHealth(build.healthBonus + build.statBonusLevels());
    playerTank.setDefense(GameConfig::PLAYER_BASE_DEFENSE + build.statBonusLevels());
    // 玩家出生点由地图里的 'P' 标记决定（地图没标 P 时用兜底位置）；
    // P 若在贴边的格子上，出生中心会超出边框，这里再钳制一次到边框内
    playerTank.setTankPosition(map.getPlayerSpawnCenter());
    playerTank.preOverBorder(window);
    // 爆炸动画**池**：可以同时播多个 —— 同帧击毁多辆、或 R 一次清场时，
    // 原来只有一个实例（后一个爆炸会把前一个的位置覆盖掉），根本看不出炸了几辆
    std::vector<Explosion> booms;
    auto spawnBoom = [&](const sf::Vector2f& p) {
        booms.emplace_back();             // 帧纹理是共享缓存，构造几乎零成本
        booms.back().setPosition(p);
        booms.back().startPlayAnimation();
    };
    //存放敌方坦克容器：必须存指针，直接存 EnemyTank 值会发生"对象切片"，
    //NormalTank 的派生部分会被切掉退化成基类，所以这里用 unique_ptr
    std::vector<std::unique_ptr<EnemyTank>> enemyTanks;

    // —— 敌方坦克的**全场共享情报**（同一关所有敌人共用这一份）——
    //    任何一辆坦克看到玩家、或摸到玩家基地，都会写进这里；
    //    其余坦克下一帧就能读到 —— 需求里的"其中一个找到了会通知所有在场的坦克"
    //    就落在这里。它是 runGame 的局部变量，所以换关会自动清空
    EnemyTank::EnemyIntel enemyIntel;
    bool campAlarmFired = false;   // "基地被发现"的警报是否已经报过（只报一次）
    float campAlarmTimer = 0.f;    // 警报横幅剩余显示时间（秒）
    sf::Texture campAlarmTex;      // 警报文字纹理（第一次触发时才现场生成）
    bool campAlarmTexReady = false;

    // —— 敌方坦克刷新管理（数量与节奏全部来自本关配置，见 Level::defaults）——
    //    出生点：地图里的 'E' 标记
    //    开局出生 enemyInitial 只；场上最多同时 enemyMaxAlive 只；
    //    一关总共刷新 enemyTotal 只（打光即过关）
    //    补充节奏看场上数量：>= enemyCrowdThreshold 只时按兵不动（enemySpawnIntervalSlow），
    //                        < enemyCrowdThreshold 只时加快补充（enemySpawnIntervalFast）
    const int enemyTotal = lv.enemyTotal;               // 本关**普通**坦克总数
    const int eliteTotal = lv.eliteTotal;               // 本关**精英**坦克总数（第 1 关为 0）
    const int enemyMaxAlive = lv.enemyMaxAlive;         // 普通坦克场上同时存在的上限
    const int eliteMaxAlive = lv.eliteMaxAlive;         // 精英坦克场上上限（随关卡 2→5，第 3 关起开放）
    const int enemyInitial = lv.enemyInitial;           // 开局出生数量（只出普通坦克）
    const int enemyCrowdThreshold = 3;                  // 场上达到这个数量算"拥挤"
    const float enemySpawnIntervalSlow = lv.spawnSlow;  // 场上够多人时的补充间隔（秒）
    const float enemySpawnIntervalFast = lv.spawnFast;  // 场上人少时的补充间隔（秒）
    const std::vector<sf::Vector2f>& enemySpawnPoints = map.getEnemySpawnPoints();

    // 本关的**基础敌方数值**不在这里 —— 敌方坦克的血量 / 速度 / 攻击速度 / 攻防
    // 全部由各车型自己的类定义，并按关卡序号 `lv.index` 逐关调强：
    //   普通坦克 enemyTank/NormalTank.cpp（基准值 + 逐关公式，另两类都由它换算）
    //   精英坦克 enemyTank/EliteTank.cpp （普通 ×5/3）
    //   超级坦克 enemyTank/SuperTank.cpp （精英 ×2）
    // 刷新逻辑只负责把"第几关"交给构造函数

    // 精英坦克只刷新在**上半区**：先从地图出生点里挑出落在地图上半部分的那些，
    // 一个都没有（地图的 'E' 全画在下半区）时退回全部出生点
    std::vector<sf::Vector2f> eliteSpawnPoints;
    for (const auto& p : enemySpawnPoints) {
        if (p.y < map.upperHalfBottomY()) eliteSpawnPoints.push_back(p);
    }
    if (eliteSpawnPoints.empty()) eliteSpawnPoints = enemySpawnPoints;

    int enemySpawnedCount = 0;             // 已刷新的**普通**坦克数量
    int eliteSpawnedCount = 0;             // 已刷新的**精英**坦克数量
    const int superTotal = lv.superTotal;  // 本关**超级**坦克总数（第 10 关起才非 0）
    // 本关的出场时间：开局等这么多秒才允许刷精英 / 超级坦克。
    // 随关卡递增越来越早（第 3 关 30→第 15 关 6 秒；超级第 10 关 30→第 15 关 15 秒），
    // 逐关的值在 Level::defaults() 里算好（见 spawnDelayFor）
    const float eliteSpawnDelay = lv.eliteSpawnDelay;
    const float superSpawnDelay = lv.superSpawnDelay;
    int superSpawnedCount = 0;             // 已刷新的**超级**坦克数量
    bool superUnlocked = false;            // 超级坦克是否已解锁（开局一段时间后才登场）
    float superUnlockTimer = 0.f;          // 开局计时（秒）
    size_t nextSuperSpawnIndex = 0;        // 下一个尝试的超级坦克出生点下标
    size_t nextSpawnIndex = 0;             // 轮流使用出生点
    size_t nextEliteSpawnIndex = 0;        // 精英坦克轮流使用上半区出生点
    float enemySpawnTimer = 0.f;           // 补充计时器
    float eliteUnlockTimer = 0.f;          // 开局计时：满 eliteSpawnDelay 秒后才允许刷精英
    bool eliteUnlocked = false;            // 精英坦克是否已解锁（开局 eliteSpawnDelay 秒内不出精英）
    int normalSinceElite = 0;              // 距上一辆精英已经连着刷了几辆普通（控制 3:1 的节奏）

    // 某个出生点是不是已经被活着的坦克占着（避免两只坦克叠在同一个点出生）
    auto spawnPointOccupied = [&](const sf::Vector2f& pos) {
        for (const auto& e : enemyTanks) {
            if (!e->getEnemyTankState()) continue; // 已死亡不算占用
            if (e->getEnemyTankSprite().getGlobalBounds().contains(pos.x, pos.y)) return true;
        }
        return false;
    };

    // 在出生点刷新一辆**普通**坦克（多个点轮流用；点被占就换下一个，都被占则放弃本次）
    auto spawnNormal = [&]() -> bool {
        if (enemySpawnedCount >= enemyTotal || enemySpawnPoints.empty()) return false;
        for (size_t i = 0; i < enemySpawnPoints.size(); ++i) {
            const size_t idx = (nextSpawnIndex + i) % enemySpawnPoints.size();
            const sf::Vector2f pos = enemySpawnPoints[idx];
            if (spawnPointOccupied(pos)) continue;
            // 普通坦克三种外观（e1/e2/e3）随机，属性完全一致，击杀各 100 分。
            // 具体数值由 NormalTank 自己按本关基础值设定（1:1）
            const NormalTank::Skin skin = static_cast<NormalTank::Skin>(rand() % 3); // 0/1/2 → E1/E2/E3
            enemyTanks.emplace_back(std::make_unique<NormalTank>(skin, pos, lv.index));
            enemyTanks.back()->preOverBorder(window); // 出生点在最上行贴边格，钳制进边框
            nextSpawnIndex = (idx + 1) % enemySpawnPoints.size();
            ++enemySpawnedCount;
            return true;
        }
        return false;
    };

    // 在出生点刷新一辆**超级坦克**：外观 e4 + 红色，数值由 SuperTank 自己
    // 按"精英 ×2"设定（详见 enemyTank/SuperTank.cpp）
    auto spawnSuper = [&]() -> bool {
        if (superSpawnedCount >= superTotal || enemySpawnPoints.empty()) return false;
        for (size_t i = 0; i < enemySpawnPoints.size(); ++i) {
            const size_t idx = (nextSuperSpawnIndex + i) % enemySpawnPoints.size();
            const sf::Vector2f pos = enemySpawnPoints[idx];
            if (spawnPointOccupied(pos)) continue;
            enemyTanks.emplace_back(std::make_unique<SuperTank>(pos, lv.index));
            enemyTanks.back()->preOverBorder(window);
            nextSuperSpawnIndex = (idx + 1) % enemySpawnPoints.size();
            ++superSpawnedCount;
            return true;
        }
        return false;
    };

    // 在**上半区**的出生点刷新一辆精英坦克：外观与普通坦克同一套（染绿），
    // 数值由 EliteTank 自己按"普通 ×5/3"设定（详见 enemyTank/EliteTank.cpp）
    auto spawnElite = [&]() -> bool {
        if (eliteSpawnedCount >= eliteTotal || eliteSpawnPoints.empty()) return false;
        for (size_t i = 0; i < eliteSpawnPoints.size(); ++i) {
            const size_t idx = (nextEliteSpawnIndex + i) % eliteSpawnPoints.size();
            const sf::Vector2f pos = eliteSpawnPoints[idx];
            if (spawnPointOccupied(pos)) continue;
            const NormalTank::Skin skin = static_cast<NormalTank::Skin>(rand() % 3);
            enemyTanks.emplace_back(std::make_unique<EliteTank>(skin, pos, lv.index));
            enemyTanks.back()->preOverBorder(window);
            nextEliteSpawnIndex = (idx + 1) % eliteSpawnPoints.size();
            ++eliteSpawnedCount;
            return true;
        }
        return false;
    };

    // 统计场上存活的两类坦克数量（各自的场上上限互相独立，谁也不能挤占谁）
    auto countAlive = [&](int& normalAlive, int& eliteAlive, int& superAlive) {
        normalAlive = 0;
        eliteAlive = 0;
        superAlive = 0;
        for (const auto& e : enemyTanks) {
            if (!e->getEnemyTankState()) continue;
            const EnemyTank::TankKind k = e->getTankKind();
            if (k == EnemyTank::TankKind::Elite) ++eliteAlive;
            else if (k == EnemyTank::TankKind::Super) ++superAlive;
            else ++normalAlive;
        }
    };

    // 开局先出生 enemyInitial 只（只出普通坦克；精英坦克要开局 30 秒后才登场）
    for (int i = 0; i < enemyInitial; ++i) {
        if (!spawnNormal()) break;
    }
    EnemyTank::resolveOverlap(enemyTanks, window); // 出生后立即推开相互重叠的坦克
    // —— 右侧信息栏：关卡进度 / 敌方剩余数量 / 玩家生命值 / 玩家积分 ——
    //    文字纹理走 GDI+ 生成较慢，所以只构造一次，循环里只更新数值
    // —— 道具：每 30 秒刷一个（每次只随机一种），场上只存在 7 秒 ——
    //    7 秒没被捡走就消失，且**刷新次数不减少**；只有被捡到才扣本关配额。
    //    配额按关卡递增 3 / 5 / 7 ...（见 Level::defaults）
    PropField propField;
    propField.resetForLevel(lv.propTotal);
    // 上一关（或本关刚开场）吃到的移速增益要立刻生效，否则换关后速度会退回基础值
    playerTank.setMoveSpeed(buffWithModel(buff, build).moveSpeed());

    Sidebar sidebar;
    int normalKilledCount = 0; //已击毁的**普通**坦克数量（算剩余数量和积分用）
    int eliteKilledCount = 0;  //已击毁的**精英**坦克数量
    int playerScore = 0;      //玩家积分（击毁敌方坦克获得，见 EnemyTank::getScoreValue）
    // —— 技能 Q（买下第一台新机型后解锁）：定住所有普通坦克 / 减速精英 ——
    float qCooldown = 0.f;     // 剩余冷却（秒，0=就绪）
    float qActiveTimer = 0.f;  // 效果剩余时间（秒）
    bool qLatch = false;       // 按键锁：按住不放只算一次
    // —— 大招 R（机型Ⅳ起解锁）：全屏轰炸 ——
    float rCooldown = 0.f;     // 剩余冷却（秒，0=就绪）
    bool rLatch = false;       // 按键锁
    float bombFlash = 0.f;     // 全屏闪光剩余时间（秒，纯视觉）
    float rFreeze = 0.f;       // R 发动后的画面定格剩余时间（秒）
    float rChannel = 0.f;      // R 的蓄力进度（秒，>0 = 正在蓄力；到 SKILL_R_CHANNEL 发动）
    bool qCooldownPending = false; // Q 效果还在持续 —— 结束之后才开始计冷却
    bool rCooldownPending = false; // R 同上
    struct Missile { sf::Vector2f from, to; };
    std::vector<Missile> rMissiles; // 本次 R 打出去的导弹（定格期间绘制轨迹）
    std::vector<Bullet> bullets;  //存放玩家子弹
    std::vector<Bullet> enemyBullets;  //存放敌方子弹
    sf::Vector2f moveDirection; //坦克的移动方向
    float fireCooldown = 0.f; //射击冷却计时器（限制射速，避免一次按键打出多颗子弹）
    // —— 玩家阵亡收尾 ——
    //    生命值归零后不能立刻弹游戏结束界面，否则那 0.3 秒的爆炸动画根本来不及看清，
    //    所以先让战场继续渲染 deathDelay 秒把爆炸播完，再交回主循环显示结束界面
    bool playerDead = false;      //生命值是否已归零
    bool baseDestroyed = false;   //基地是否被敌方子弹打爆（打爆即本局失败）
    float deathDelayTimer = 0.f;  //阵亡 / 基地被毁后已停留的时间（秒）
    const float deathDelay = 0.6f; //收尾停留时长（秒），需大于爆炸动画总时长（2 帧 × 0.15 秒）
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
                !playerDead && !baseDestroyed) {
                int choice = pauseMenu.run(window);
                if (!window.isOpen()) return result; // 在暂停菜单里把窗口关了
                // 「操作说明」（choice=2）：看完**回到暂停菜单**，直到玩家选了别的。
                // 不能直接放行 —— 那样看完说明会一路走到下面的退出分支。
                while (choice == 2) {
                    HelpScreen help;
                    if (help.run(window) != 0) return result; // 说明里把窗口关了
                    sf::Event drainHelp{};
                    while (window.pollEvent(drainHelp)) {
                        if (drainHelp.type == sf::Event::Closed) window.close();
                    }
                    if (!window.isOpen()) return result;
                    choice = pauseMenu.run(window);
                    if (!window.isOpen()) return result;
                }
                if (choice != Menu::EXIT) {
                    // 「保存并退出游戏」（choice=0）：存下当前关卡与存档时间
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
            if (f1Down && !f1Latch && !playerDead && !baseDestroyed && !levelCleared) {
                f1Latch = true;
                ++result.f1Used;
                levelCleared = true;
                showLevelBanner(window, "F1 跳关  ·  本关通过", 1.0f);
                if (!window.isOpen()) return result; // 提示期间把窗口关了
            }
            if (!f1Down) f1Latch = false;
        }
        // —— F2 后门：一键清除所有敌方坦克（场上活着的 + 本关还没刷出来的）——
        //    与 F1 一样用按键锁：按住不放只算一次，否则清完立刻过关，下一关又会被清掉。
        //    清掉的坦克**照常算击毁并计分**（含还没刷出来的那部分，分值走
        //    EnemyTank::getScoreValue 那张表），同时把刷新配额和击杀计数对齐到总数，
        //    本帧末尾的过关判定就会自然命中，接着照常进商店 / 下一关。
        {
            const bool f2Down = sf::Keyboard::isKeyPressed(sf::Keyboard::F2);
            if (f2Down && !f2Latch && !playerDead && !baseDestroyed && !levelCleared) {
                f2Latch = true;
                // ① 场上活着的：**先按类型记分**再扣光血量
                //    （扣完血状态就变成已死亡，getScoreValue 取不到了）
                int wiped = 0;
                int gained = 0;
                for (auto& enemy : enemyTanks) {
                    if (!enemy->getEnemyTankState()) continue;
                    gained += enemy->getScoreValue();
                    enemy->setHealth(enemy->getHealth());
                    ++wiped;
                }
                // ② 补分：还没刷出来的那部分也按同一张表算。
                //    **必须在 ③ 之前算** —— ③ 会把刷新配额占满，那时差额就成 0 了。
                //    只补「配额 - 已刷出」的差额，不重复计分：场上活着的已在 ① 里记过，
                //    被玩家打死的在击杀处早就记过
                gained += (enemyTotal - enemySpawnedCount) * GameConfig::SCORE_NORMAL
                        + (eliteTotal - eliteSpawnedCount) * GameConfig::SCORE_ELITE;
                playerScore += gained;
                // ③ 还没刷出来的：把刷新配额也占满，杜绝「清完又冒出来」
                enemySpawnedCount = enemyTotal;
                eliteSpawnedCount = eliteTotal;
                // ④ 过关判定看的是击杀数，把它对齐到总数（侧栏剩余数量随之显示 0）
                normalKilledCount = enemyTotal;
                eliteKilledCount = eliteTotal;
                // 听觉反馈即可；不逐个播爆炸动画，免得一片爆炸糊住屏幕
                Audio::instance().play(Audio::Explode);
                showLevelBanner(window,
                                "F2 清场  ·  全部清除（场上 " + std::to_string(wiped) + " 辆，+"
                                + std::to_string(gained) + " 分）", 1.0f);
                if (!window.isOpen()) return result; // 提示期间把窗口关了
            }
            if (!f2Down) f2Latch = false;
        }
        // —— 技能 Q：定住所有普通坦克 / 减速精英 ——
        //    计时每帧推进；按住不放只算一次（qLatch）。没解锁或还在冷却时按了没反应，
        //    侧栏那一行会显示 未解锁 / 冷却 Ns，玩家能看出为什么没生效
        if (qActiveTimer > 0.f) {
            qActiveTimer -= dateTime;
            if (qActiveTimer <= 0.f) {
                qActiveTimer = 0.f;
                // 需求：**效果结束之后**才开始进冷却（以前一按就开始转）
                qCooldown = build.fastCooldown() ? GameConfig::SKILL_Q_COOLDOWN_FAST
                                                 : GameConfig::SKILL_Q_COOLDOWN;
                qCooldownPending = false;
            }
        }
        if (qCooldown > 0.f) {
            qCooldown -= dateTime;
            if (qCooldown < 0.f) qCooldown = 0.f;
        }
        {
            const bool qDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Q);
            if (qDown && !qLatch && !playerDead && !baseDestroyed && !levelCleared &&
                build.skillQUnlocked() && qCooldown <= 0.f && !qCooldownPending) {
                qLatch = true;
                qCooldownPending = true; // 冷却等效果结束再开始
                // 机型Ⅲ起强化：普通坦克定身 3 → 5 秒；精英由"减速"升级为"定身 2 秒"
                const bool qEnhanced = build.qEnhanced();
                const float normalHold = qEnhanced ? GameConfig::SKILL_Q_DURATION_LONG
                                                   : GameConfig::SKILL_Q_DURATION;
                qActiveTimer = normalHold; // 冷却在效果结束时才设（见上面的递减分支）
                // 只对**发动瞬间在场**的敌人生效：给它们各自记计时器，
                // 之后刷出来的坦克计时器是 0，照常行动
                for (auto& enemy : enemyTanks) {
                    if (!enemy->getEnemyTankState()) continue;
                    switch (enemy->getTankKind()) {
                        case EnemyTank::TankKind::Super:
                            // 需求：超级坦克不可被定身，只能被减缓移速
                            enemy->chill(normalHold);
                            break;
                        case EnemyTank::TankKind::Elite:
                            qEnhanced ? enemy->freeze(GameConfig::SKILL_Q_ELITE_CONTROL)
                                      : enemy->chill(GameConfig::SKILL_Q_DURATION);
                            break;
                        default:
                            enemy->freeze(normalHold);
                            break;
                    }
                }
                Audio::instance().play(Audio::Click);
            }
            if (!qDown) qLatch = false;
        }
        // —— 大招 R（机型Ⅳ起解锁）：全屏轰炸 ——
        //    场上的普通坦克全部消灭（照常计分、算进击毁数），精英坦克扣 2 点血；
        //    **只清场上的** —— 本关还没刷出来的那部分照常登场（这点与 F2 后门不同）
        if (rCooldown > 0.f) {
            rCooldown -= dateTime;
            if (rCooldown < 0.f) rCooldown = 0.f;
        }
        if (bombFlash > 0.f) {
            bombFlash -= dateTime;
            if (bombFlash < 0.f) bombFlash = 0.f;
        }
        // —— R 的定格：走完 → 导弹同时命中 → 才开始冷却 ——
        if (rFreeze > 0.f) {
            rFreeze -= dateTime;
            if (rFreeze <= 0.f) {
                rFreeze = 0.f;
                bombFlash = 0.35f; // 命中瞬间的全屏白光
                for (auto& enemy : enemyTanks) {
                    if (!enemy->getEnemyTankState()) continue;
                    const sf::Vector2f hitPos = enemy->getTankPositon();
                    if (enemy->getTankKind() == EnemyTank::TankKind::Normal) {
                        // 普通坦克：导弹直接消灭，照常计分、算进击毁数
                        playerScore += enemy->getScoreValue();
                        enemy->setHealth(enemy->getHealth());
                        ++normalKilledCount;
                        spawnBoom(hitPos); // 每辆被打爆的都单独播一次爆炸（需求：要有爆炸动画）
                    } else {
                        // 精英 / 超级：大幅扣血（血不够就被炸死，也计分）
                        enemy->setHealth(GameConfig::SKILL_R_ELITE_DAMAGE);
                        if (!enemy->getEnemyTankState()) {
                            playerScore += enemy->getScoreValue();
                            ++eliteKilledCount;
                            spawnBoom(hitPos);
                        }
                    }
                }
                Audio::instance().play(Audio::Explode);
                rMissiles.clear();
                rCooldown = build.fastCooldown() ? GameConfig::SKILL_R_COOLDOWN_FAST
                                                 : GameConfig::SKILL_R_COOLDOWN;
                rCooldownPending = false;
            }
        }
        if (rChannel > 0.f) {
            // —— 蓄力中：必须一直按住 R ——
            const bool rHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::R);
            if (!rHeld || playerDead || baseDestroyed || levelCleared) {
                // 松手（或局面已结束）＝取消，不算冷却：玩家还没真正发动
                rChannel = 0.f;
            } else {
                rChannel += dateTime;
                if (rChannel >= GameConfig::SKILL_R_CHANNEL) {
                    rChannel = 0.f;
                    rCooldownPending = true; // 冷却等定格结束、导弹命中后再开始
                    // —— 画面定格：这一刻所有坦克（含玩家）都不能动 ——
                    rFreeze = GameConfig::SKILL_R_FREEZE;
                    // 玩家向**场上每一个**敌人各发一枚导弹（这里只记弹道，
                    // 命中结算在定格结束的那一帧统一做，见上面的递减分支）
                    rMissiles.clear();
                    const sf::Vector2f origin = playerTank.getTankPositon();
                    for (const auto& enemy : enemyTanks) {
                        if (!enemy->getEnemyTankState()) continue;
                        rMissiles.push_back({origin, enemy->getTankPositon()});
                    }
                    Audio::instance().play(Audio::Click);
                }
            }
        } else {
            const bool rDown = sf::Keyboard::isKeyPressed(sf::Keyboard::R);
            if (rDown && !rLatch && !playerDead && !baseDestroyed && !levelCleared &&
                build.skillRUnlocked() && rCooldown <= 0.f && !rCooldownPending &&
                rFreeze <= 0.f) {
                rLatch = true;
                rChannel = 0.0001f; // 开始蓄力（正数即「蓄力中」）
                Audio::instance().play(Audio::HitWall); // 起手提示音
            }
            if (!rDown) rLatch = false;
        }
        // —— 键盘状态每帧检测（必须在事件循环外！
        //    pollEvent 无事件时不执行循环体，会导致玩家只有事件帧才能移动，
        //    速度看起来极慢；isKeyPressed 是全局键盘状态，与事件无关）——
        //    玩家阵亡后不再响应操作（爆炸动画播放期间只是"收尾"，不接受输入）
        if (!playerDead && !baseDestroyed) {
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
        if (!playerDead && !baseDestroyed && sf::Keyboard::isKeyPressed(sf::Keyboard::J) && fireCooldown <= 0.f) {
            Bullet bullet;
            bullet.setBulletPosition(playerTank.getTankPositon());
            bullet.setBulletDirectionn(playerTank.getTankDirection());
            // 子弹带上开火那一刻的攻击力：命中时按「攻击 - 目标防御」结算
            bullet.setDamage(buffWithModel(buff, build).bulletDamage());
            bullets.push_back(bullet);
            Audio::instance().play(Audio::Shoot); // 玩家开炮音效
            // 射速受「攻速」道具影响：等级越高间隔越短（4 发/秒起，最快 12.5 发/秒）
            fireCooldown = buffWithModel(buff, build).fireInterval();
        }
        // —— 敌方坦克 AI：移动 + 射击（逐个遍历，已死亡的跳过）——
        //    全队共享的"玩家最后已知位置"每帧只递减一次，所以放在坦克循环之外
        //    （放进循环里会被 N 辆车各扣一遍，记忆时长等于除以了 N）
        enemyIntel.tickPlayerMemory(dateTime);
        //    技能 Q 只作用于**发动瞬间在场**的敌人（发动时各自记了计时器），
        //    之后刷出来的坦克计时器为 0，照常行动
        for (auto& enemy : enemyTanks) {
            if (!enemy->getEnemyTankState()) continue; //已死亡则不再行动
            if (rFreeze > 0.f) continue; // R 定格：谁都不许动、也不许开火
            enemy->tickSkill(dateTime); //技能计时每帧递减（定身的也要递减，否则永远定住）
            const bool isElite = (enemy->getTankKind() == EnemyTank::TankKind::Elite);
            const bool isSuper = (enemy->getTankKind() == EnemyTank::TankKind::Super);
            // 视觉：被技能影响的车整体压暗（结束自动恢复），不再盖任何方块
            enemy->setDimmed(enemy->isFrozen() || enemy->isSlowed());
            if (enemy->isFrozen()) continue; //被定身：整帧跳过 —— 不动也不开火
            // 精英 / 超级坦克会被 Q 减速：让坦克自己按"基础速度 × 减速系数"刷新。
            // 基础速度是各车型自己的属性（普通坦克不受 Q 减速，但调了也无害）
            if (isElite || isSuper) enemy->refreshSlowSpeed();
            // 站在冰面上的敌方坦克也会打滑：换方向后还会朝旧方向漂一段
            // —— 智能 AI：视野内有玩家就追着打，否则去找玩家基地；被打中会立刻反击 ——
            //    （玩家已阵亡/基地已爆之后就不再给它们送新情报，避免继续"追杀尸体"）
            EnemyTank::AIContext ai;
            ai.playerPos = playerTank.getTankPositon();
            ai.playerAlive = !playerDead && !baseDestroyed;
            ai.campPos = map.getCampCenter();
            ai.campAlive = !map.isCampDestroyed();
            ai.map = &map;
            ai.intel = &enemyIntel;
            enemy->update(window, dateTime, map.isIceAt(enemy->getTankPositon()), ai);
            // 开火：倒计时每帧都走，只有"能打中"（炮口对上 + 射程内 + 视线通畅）
            // 时才真正打出去。车头 = 炮口，所以子弹方向就是车头朝向
            if (enemy->shouldShoot(dateTime, enemy->isAimingTarget())) {
                Bullet eb;
                eb.setBulletPosition(enemy->getTankPositon());
                eb.setBulletDirectionn(enemy->getTankDirection());
                eb.setDamage(enemy->getAttack()); // 打玩家时按「敌攻击 - 玩家防御」结算
                enemyBullets.push_back(eb);
                Audio::instance().play(Audio::EnemyShoot); // 敌方开炮（音调更低，能听出区别）
            }
        }
        // —— 敌方坦克补充：场上人多时按慢节奏补，人少时加快（参数来自本关配置）——
        //    普通 / 精英各自有独立的场上上限和总数，按 3:1 的节奏交替登场
        {
            int normalAlive = 0;
            int eliteAlive = 0;
            int superAlive = 0;
            countAlive(normalAlive, eliteAlive, superAlive);

            // 超级坦克解锁：比精英更晚（开局满 superSpawnDelay 秒），且本关得有名额
            if (!superUnlocked && superTotal > 0) {
                superUnlockTimer += dateTime;
                if (superUnlockTimer >= superSpawnDelay) superUnlocked = true;
            }

            // 精英坦克解锁：开局满 eliteSpawnDelay 秒才允许登场（关卡越高这个时间越短；
            //    第 1、2 关没有精英，直接跳过）
            if (!eliteUnlocked && eliteTotal > 0) {
                eliteUnlockTimer += dateTime;
                if (eliteUnlockTimer >= eliteSpawnDelay) eliteUnlocked = true;
            }

            const float interval = (normalAlive >= enemyCrowdThreshold)
                                   ? enemySpawnIntervalSlow
                                   : enemySpawnIntervalFast;
            enemySpawnTimer += dateTime;
            if (enemySpawnTimer >= interval) {
                enemySpawnTimer = 0.f; // 到点最多补 1 只
                bool spawned = false;

                // 1) 轮到精英了吗：已解锁 + 连着刷够 3 辆普通 + 精英没到场上上限/总数上限
                if (eliteUnlocked && normalSinceElite >= Level::ELITE_SPAWN_RATIO &&
                    eliteAlive < eliteMaxAlive && eliteSpawnedCount < eliteTotal) {
                    spawned = spawnElite();
                    if (spawned) normalSinceElite = 0;
                }
                // 1.5) 轮到超级坦克了吗：优先级在精英之后、普通之前
                if (!spawned && superUnlocked && superAlive < Level::SUPER_MAX_ALIVE &&
                    superSpawnedCount < superTotal &&
                    normalSinceElite >= Level::ELITE_SPAWN_RATIO) {
                    spawned = spawnSuper();
                    if (spawned) normalSinceElite = 0;
                }
                // 2) 否则补一辆普通（受普通自己的场上上限约束）
                if (!spawned && normalAlive < enemyMaxAlive && enemySpawnedCount < enemyTotal) {
                    spawned = spawnNormal(); // 出生点被占/已刷满时内部会直接返回 false
                    if (spawned) ++normalSinceElite;
                }
                // 3) 普通已经刷完，但精英还有名额 → 剩余名额全给精英，别让玩家干等着
                if (!spawned && eliteUnlocked && enemySpawnedCount >= enemyTotal &&
                    eliteAlive < eliteMaxAlive && eliteSpawnedCount < eliteTotal) {
                    spawned = spawnElite();
                    if (spawned) normalSinceElite = 0;
                }
            }
        }
        EnemyTank::resolveOverlap(enemyTanks, window); //两两检测，重叠的互相推开
        // 敌方坦克 vs 玩家坦克：玩家视为固定障碍，敌方撞上来时被推出玩家包围盒并换方向
        EnemyTank::resolvePlayerOverlap(enemyTanks, playerTank.getTankBounds(), window);
        // 更新玩家子弹 + 碰撞检测（打中敌人）
        for (auto it = bullets.begin(); it != bullets.end();) {
            if (rFreeze > 0.f) break; // R 定格：子弹也停在半空
            it->update(dateTime,window); //更新子弹位置
            // 撞到地图实体即销毁：砖墙会打掉受击的半边（第二发才整块消失），
            // 石头/基地只阻挡；水/草/冰可穿过
            // fromPlayer=true：玩家自己的子弹打不坏基地（只有敌方子弹能）
            // 第三个参数是子弹伤害：基础 1，吃到「攻击力」道具后每级 +1
            // （石头 3 发变 2 发、砖块 2 发变 1 发）
            if (map.bulletHit(it->getBulletSprite().getGlobalBounds(), it->getBulletDirection(),
                              true, buff.bulletDamage())) {
                Audio::instance().play(Audio::HitWall); // 打中地形（砖掉半边 / 石头掉一级耐久）
                it->destroy();
                // 玩家自己的子弹打爆基地也算失败（需求：误击老家同样 game over）
                if (map.isCampDestroyed() && !baseDestroyed) {
                    baseDestroyed = true;
                    deathDelayTimer = 0.f;
                    spawnBoom(playerTank.getTankPositon());
                    Audio::instance().play(Audio::Explode);
                }
            } else {
                // 与各敌方坦克逐一判定；一颗子弹只结算一次命中，命中后立即跳出
                for (auto& enemy : enemyTanks) {
                    if (!enemy->getEnemyTankState()) continue; //已死亡则跳过
                    if (it->isAtackTarget(it->getBulletSprite(), enemy->getEnemyTankSprite())) {
                        // 需求：被攻击后立刻反击 —— 先把攻击者（玩家）位置告诉它，
                        // 它会当场把炮口转过来并清零开火倒计时，下一帧就还击
                        enemy->onHitBy(playerTank.getTankPositon());
                        enemy->setHealth(enemy->damageFrom(it->getDamage()));
                        it->destroy();
                        // 打死了是爆炸声，没打死只是"当"一声命中声（setHealth 之后状态已是最终的）
                        Audio::instance().play(enemy->getEnemyTankState() ? Audio::HitWall : Audio::Explode);
                        if (!enemy->getEnemyTankState()) { // 这一击把敌人打死了：只在死亡瞬间触发一次爆炸
                            spawnBoom(enemy->getTankPositon());
                            // —— 加分：普通坦克 100 / 精英坦克 500 ——
                            //    （得分表在 EnemyTank::getScoreValue 里，按坦克类型取；
                            //      击毁数用于信息栏的剩余数量统计，两类分开计数）
                            playerScore += enemy->getScoreValue();
                            if (enemy->getTankKind() == EnemyTank::TankKind::Elite) ++eliteKilledCount;
                            else ++normalKilledCount;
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
            if (rFreeze > 0.f) break; // R 定格：子弹也停在半空
            it->update(dateTime, window);
            // fromPlayer=false：敌方子弹打中基地会直接把基地打爆（本局失败）
            if (map.bulletHit(it->getBulletSprite().getGlobalBounds(), it->getBulletDirection(), false)) {
                Audio::instance().play(Audio::HitWall); // 打中地形
                it->destroy();
                if (map.isCampDestroyed() && !baseDestroyed) { // 这一发把基地打爆了
                    baseDestroyed = true;
                    deathDelayTimer = 0.f;
                    spawnBoom(map.getCampCenter());
                    Audio::instance().play(Audio::Explode);
                }
            }
            // 命中玩家坦克：扣 1 点生命值，子弹销毁。
            // 只有生命值掉到 0（本局阵亡）才播放爆炸动画：
            // 之前只要被命中就播爆炸，扣血和爆炸对不上
            if (!playerDead && !baseDestroyed && it->getBulletState() &&
                playerTank.getTankBounds().intersects(it->getBulletSprite().getGlobalBounds())) {
                const int hpBefore = playerTank.getHealth();
                playerTank.setHealth(playerTank.damageFrom(it->getDamage()));
                it->destroy();
                Audio::instance().play(playerTank.isAlive() ? Audio::HitWall : Audio::Explode);
                // 需求：R 蓄力期间被击中 → 打断施法，R 直接进冷却
                if (playerTank.getHealth() < hpBefore && rChannel > 0.f) {
                    rChannel = 0.f;
                    rCooldownPending = false;
                    rCooldown = build.fastCooldown() ? GameConfig::SKILL_R_COOLDOWN_FAST
                                                     : GameConfig::SKILL_R_COOLDOWN;
                }
                if (!playerTank.isAlive()) { // 生命值归零：阵亡，开始播爆炸
                    playerDead = true;
                    deathDelayTimer = 0.f;
                    spawnBoom(playerTank.getTankPositon());
                }
            }
            if (!it->getBulletState()) {
                it = enemyBullets.erase(it);
            } else {
                ++it;
            }
        }
        // 爆炸动画推进（startPlayAnimation 只在敌人死亡/玩家阵亡那一帧调用，不会每帧重置）
        // 爆炸动画推进：播完的实例立刻回收（容器里可能同时有好几个）
        for (auto it = booms.begin(); it != booms.end();) {
            it->playAnimation(dateTime);
            if (it->finished()) it = booms.erase(it);
            else ++it;
        }
        // 玩家坦克移动 + 碰撞：撞到敌方坦克或地图实心格则退回移动前的位置
        // 站在冰面上时坦克带惯性（松手会继续滑、转弯会漂移），见 GameConfig::ICE_RESPONSE
        // R 定格期间：玩家也不能动
        if (!playerDead && !baseDestroyed && rFreeze <= 0.f) {
            playerTank.update(moveDirection, window, dateTime, map.isIceAt(playerTank.getTankPositon()));
        }
        bool playerBlocked = false;
        for (auto& enemy : enemyTanks) {
            if (!enemy->getEnemyTankState()) continue; //已死亡不参与
            if (playerTank.getTankBounds().intersects(enemy->getEnemyTankSprite().getGlobalBounds())) {
                playerBlocked = true; //被敌方坦克挡住
                break;
            }
        }
        // 缩小一点判定框再测地图，避免贴墙/过窄通道时误判
        // （内缩量随元素尺寸一起缩放，见 GameConfig::TANK_HITBOX_INSET）
        sf::FloatRect playerMapRect = playerTank.getTankBounds();
        playerMapRect.left += GameConfig::TANK_HITBOX_INSET;
        playerMapRect.top += GameConfig::TANK_HITBOX_INSET;
        playerMapRect.width -= 2.f * GameConfig::TANK_HITBOX_INSET;
        playerMapRect.height -= 2.f * GameConfig::TANK_HITBOX_INSET;
        if (playerBlocked || map.rectBlocksTank(playerMapRect)) {
            playerTank.setTankPosition(playerOldPos); // 回到移动前的位置
        }
        // 敌方坦克 vs 地图实心格：撞墙退回本帧起点并换方向
        // 注意：本帧中途可能刷新出新坦克（enemyTanks 会比 enemyOldPos 长），
        //       新坦克没有"移动前位置"记录，所以只遍历帧开始时就存在的那些，
        //       否则 enemyOldPos[i] 会越界（vector 断言失败崩溃）
        for (size_t i = 0; i < enemyTanks.size() && i < enemyOldPos.size(); ++i) {
            if (!enemyTanks[i]->getEnemyTankState()) continue; //已死亡不参与
            // 用**一格见方的碰撞盒**而不是精灵包围盒：敌方素材比一格高，
            // 拿包围盒判会"压"到上下相邻两行，坦克在单行通道里会被误判成撞墙
            sf::FloatRect r = enemyTanks[i]->getTankBounds();
            r.left += GameConfig::TANK_HITBOX_INSET;
            r.top += GameConfig::TANK_HITBOX_INSET;
            r.width -= 2.f * GameConfig::TANK_HITBOX_INSET;
            r.height -= 2.f * GameConfig::TANK_HITBOX_INSET;
            if (map.rectBlocksTank(r)) {
                enemyTanks[i]->setTankPosition(enemyOldPos[i]); // 退回本帧起点
                enemyTanks[i]->notifyBlocked();                 // 换方向 + 进冷静期，别顶着墙推
            }
        }
        // —— 基地被发现的警报 ——
        //    只要有**任意一辆**坦克摸到基地，基地坐标就写进了全场共享情报
        //    （enemyIntel.campLocated），其余坦克当帧起一起扑向基地。
        //    这里给玩家一个明确提示：否则玩家只会看到敌人忽然全往老家跑，
        //    完全不知道发生了什么
        if (enemyIntel.campLocated && !campAlarmFired) {
            campAlarmFired = true;
            campAlarmTimer = 3.5f;
            Audio::instance().play(Audio::Click);
        }
        if (campAlarmTimer > 0.f) {
            campAlarmTimer -= dateTime;
            if (campAlarmTimer < 0.f) campAlarmTimer = 0.f;
        }
        ViewUtil::apply(window); // 逻辑坐标适配（窗口 / 全屏切换后自动跟上）
        window.clear();
        map.drawGround(window); //先画地面层（砖/石/水/冰/基地；草丛除外）
        window.draw(windowBorder); //再画边框，作为场地的背景框架
        if (!playerDead) playerTank.draw(window); //阵亡后由爆炸动画取代玩家坦克
        for (auto& enemy : enemyTanks) {
            enemy->draw(window);
        }
        // 大招 R 的导弹：定格期间从玩家飞向每一个敌人
        // （弹道亮线 + 一串拖尾光点 + 发光弹头，0.45 秒时太短看不清，定格已拉长到 1 秒）
        if (rFreeze > 0.f) {
            const float prog = 1.f - rFreeze / GameConfig::SKILL_R_FREEZE; // 0 → 1
            for (const auto& m : rMissiles) {
                const sf::Vector2f head = m.from + (m.to - m.from) * prog;
                // ① 弹道：从发射点连到弹头的亮线
                sf::Vertex trail[] = {
                    sf::Vertex(m.from, sf::Color(255, 170, 60, 70)),
                    sf::Vertex(head, sf::Color(255, 250, 220, 220)),
                };
                window.draw(trail, 2, sf::Lines);
                // ② 拖尾光点：弹头后方留 6 颗越来越小、越来越暗的点
                for (int k = 1; k <= 6; ++k) {
                    const float back = prog - 0.04f * static_cast<float>(k);
                    if (back <= 0.f) break;
                    const sf::Vector2f p = m.from + (m.to - m.from) * back;
                    const float sz = 7.f - static_cast<float>(k);
                    sf::CircleShape dot(sz);
                    dot.setOrigin(sz, sz);
                    dot.setPosition(p);
                    dot.setFillColor(sf::Color(255, 200, 90,
                                               static_cast<sf::Uint8>(200 - 24 * k)));
                    window.draw(dot);
                }
                // ③ 弹头：外圈光晕 + 亮芯
                sf::CircleShape glow(17.f);
                glow.setOrigin(17.f, 17.f);
                glow.setPosition(head);
                glow.setFillColor(sf::Color(255, 150, 40, 110));
                window.draw(glow);
                sf::CircleShape warhead(7.f);
                warhead.setOrigin(7.f, 7.f);
                warhead.setPosition(head);
                warhead.setFillColor(sf::Color(255, 250, 205));
                window.draw(warhead);
            }
        }
        // 大招 R 的全屏闪光：纯视觉，0.35 秒内淡出
        if (bombFlash > 0.f) {
            sf::RectangleShape flash;
            flash.setSize(sf::Vector2f(static_cast<float>(GameConfig::WINDOW_WIDTH),
                                       static_cast<float>(GameConfig::WINDOW_HEIGHT)));
            flash.setFillColor(sf::Color(255, 245, 210,
                                         static_cast<sf::Uint8>(150.f * bombFlash / 0.35f)));
            window.draw(flash);
        }
        for (auto& bullet : bullets) {
            bullet.draw(window);
        }
        for (auto& eb : enemyBullets) {
            eb.draw(window);
        }
        // —— 道具刷新 / 存在倒计时 / 玩家拾取 ——
        //    避让列表 = 所有存活敌方坦克 + 玩家自己：道具不刷在敌人身上（会出现即捡不到），
        //    也不刷在玩家脚下（白送）。空格由 PropField 自己挑。
        {
            std::vector<sf::FloatRect> avoid;
            avoid.reserve(enemyTanks.size() + 1);
            for (const auto& enemy : enemyTanks) {
                if (enemy->getEnemyTankState()) {
                    avoid.push_back(enemy->getEnemyTankSprite().getGlobalBounds());
                }
            }
            avoid.push_back(playerTank.getTankBounds());
            propField.update(dateTime, map, avoid);

            const int picked = propField.tryPickUp(playerTank.getTankBounds());
            if (picked >= 0 && !playerDead && !baseDestroyed) {
                const PropKind::Type kind = static_cast<PropKind::Type>(picked);
                switch (kind) {
                    case PropKind::FireRate:
                        ++buff.fireRateLevel;
                        break;
                    case PropKind::MoveSpeed:
                        ++buff.moveSpeedLevel;
                        playerTank.setMoveSpeed(buffWithModel(buff, build).moveSpeed());
                        break;
                    case PropKind::Damage:
                        ++buff.damageLevel;
                        break;
                    case PropKind::Health:
                        playerTank.addHealth(1); // 生命值是即时结算，不走 PlayerBuff
                        break;
                    default:
                        break;
                }
                // 侧栏对应图标高亮一下，让玩家知道刚捡到的是哪一种
                sidebar.notePickup(kind);
            }
        }
        sidebar.update(dateTime);

        // 草丛画在坦克/子弹之上 → 坦克钻进草地就被草叶遮住（"草地隐藏坦克"）
        map.drawGrass(window);
        for (auto& boom : booms) boom.draw(window); // 爆炸画在最上层，免得被草盖住看不清
        propField.draw(window); // 道具画在地形/坦克之上，不会被草盖住
        // —— 基地暴露警报横幅：红字闪烁，最后 0.6 秒淡出 ——
        if (campAlarmTimer > 0.f) {
            if (!campAlarmTexReady) {
                // GDI+ 生成中文纹理较慢，所以只在第一次触发时生成一次，之后复用
                campAlarmTex = makeTextTexture("警告  基地已被发现", 76, sf::Color(255, 70, 70));
                campAlarmTexReady = true;
            }
            if (campAlarmTex.getSize().x > 0) {
                sf::Sprite alarm(campAlarmTex);
                alarm.setOrigin(campAlarmTex.getSize().x / 2.f, campAlarmTex.getSize().y / 2.f);
                alarm.setPosition(GameConfig::FIELD_WIDTH / 2.f, 180.f);
                const float blink = 0.5f + 0.5f * std::sin(campAlarmTimer * 14.f);
                const float fade = std::min(1.f, campAlarmTimer / 0.6f);
                alarm.setColor(sf::Color(255, 255, 255,
                                         static_cast<sf::Uint8>(255.f * blink * fade)));
                window.draw(alarm);
            }
        }
        // 右侧信息栏：关卡进度 / 普通坦克剩余 / 精英坦克剩余 / 玩家生命值 / 玩家积分
        // （剩余数量 = 本关该类总数 - 已击毁数，包含还没出场的那部分）
        sidebar.draw(window, enemyTotal - normalKilledCount, eliteTotal - eliteKilledCount,
                     playerTank.getHealth(), playerScore, lv.index, Level::COUNT,
                     buffWithModel(buff, build),
                     build.skillQUnlocked(), qCooldown, qActiveTimer > 0.f,
                     build.fastCooldown() ? GameConfig::SKILL_Q_COOLDOWN_FAST
                                          : GameConfig::SKILL_Q_COOLDOWN,
                     build.skillRUnlocked(), rCooldown,
                     build.fastCooldown() ? GameConfig::SKILL_R_COOLDOWN_FAST
                                          : GameConfig::SKILL_R_COOLDOWN,
                     rChannel / GameConfig::SKILL_R_CHANNEL, // R 蓄力进度（0=没在蓄力）
                     playerTank.getDefense());               // 玩家防御力（机型加成会涨）
        moveDirection = sf::Vector2f(0.f, 0.f); //重置移动方向向量
        window.display();
        // —— 过关判定：本关**两类**敌人全部击毁（或者按了 F1 后门）——
        //    精英是额外追加的，所以普通和精英的剩余数量都归零才算过关
        if (!playerDead && !baseDestroyed &&
            (levelCleared || (normalKilledCount >= enemyTotal && eliteKilledCount >= eliteTotal))) {
            totalScore += playerScore; // 本关得分计入全程总分
            // —— 过关收尾：先停一下，别把玩家直接甩进商店 ——
            //    原来这里当场 return，最后一辆坦克刚炸开，画面就被积分商店顶掉了，
            //    玩家连"打完了"都没看清。现在用现成的过场提示界面（黑底 + 一行大字，
            //    F1 跳关用的就是它）停一下：按 回车 / 空格 提前继续，什么都不按则
            //    CLEAR_HOLD_SECONDS 秒后自动继续 —— 去向完全一样，只是把节奏交回玩家。
            showLevelBanner(window, "本关通过  ·  +" + std::to_string(playerScore) +
                            " 分  ·  按 回车 继续", GameConfig::CLEAR_HOLD_SECONDS, true);
            if (!window.isOpen()) return result; // 提示期间把窗口关了
            result.outcome = GameOutcome::Cleared;
            return result;
        }
        if (playerDead || baseDestroyed) {
            // 玩家阵亡 / 基地被打爆：再停留 deathDelay 秒让爆炸动画播完（画面上能看清），
            // 然后把本局结束这件事交回主循环，由它显示游戏结束界面
            deathDelayTimer += dateTime;
            if (deathDelayTimer >= deathDelay) {
                totalScore += playerScore; // 收尾也把本关已拿到的分数计入总账
                result.outcome = GameOutcome::PlayerDead; // 基地被毁同样走游戏结束界面
                return result;
            }
        }
    }
    return result; // 窗口被关闭（outcome 保持默认值 WindowClosed）
}
