#ifndef TANK_LEVEL_H
#define TANK_LEVEL_H

#include <string>
#include <vector>

/**
 * 功能: 关卡系统：把"一局游戏"拆成 7 个前后衔接的关卡。
 *
 *       每一关由两部分信息决定：
 *         1) 用哪张地图 —— 玩家在「关卡设计」界面里挑，存到 map/levels.cfg
 *         2) 难度参数   —— 内置在本文件（defaults()），按关卡序号递增
 *
 *       levels.cfg 每行一个地图名（不含 .txt），共 COUNT 行。
 *       文件缺失 / 行数不足 / 指定的地图文件不存在时，逐项回退到内置默认值，
 *       所以删掉这个文件游戏也能照常跑。
 * 作者: yys
 */
namespace Level {

    // 关卡总数（需求：一共 15 关）
    static constexpr int COUNT = 15;

    // —— 三类敌方坦克的开放关卡与场上上限 ——
    //    场上上限与普通坦克**各自独立计数**，互不挤占名额；
    //    具体到每一关的数值写在 defaults() 的表里（随关卡逐步提升）
    static constexpr int ELITE_UNLOCK_LEVEL = 3;   // 精英坦克第 3 关起才出现
    static constexpr int SUPER_UNLOCK_LEVEL = 10;  // 超级坦克只从第 10 关起出现
    static constexpr int ENEMY_MAX_ALIVE_BASE = 3;   // 普通坦克场上上限：初始 3
    static constexpr int ENEMY_MAX_ALIVE_CAP = 10;   // 普通坦克场上上限：最高 10
    static constexpr int ELITE_MAX_ALIVE_BASE = 2;   // 精英坦克场上上限：初始 2
    static constexpr int ELITE_MAX_ALIVE_CAP = 5;    // 精英坦克场上上限：最高 5
    static constexpr int SUPER_MAX_ALIVE = 2;      // 超级坦克场上同时存在的数量上限

    // —— 精英 / 超级坦克的"出场时间"（本关开局多少秒之后才允许刷新）——
    //    不再是固定值：以**首次登场的那一关**为基准，之后每升一关往前提前 STEP 秒，
    //    最快不低于 FLOOR 秒。公式（N 为关卡序号）：
    //        出场时间 = max(FLOOR, BASE - (N - UNLOCK_LEVEL) * STEP)
    //    精英坦克（第 3 关登场）：30 秒 → 第 15 关 6 秒，每关提前 2 秒
    //    超级坦克（第 10 关登场）：30 秒 → 第 15 关 15 秒，每关提前 3 秒
    //    两个值逐关算好后存进 Params（eliteSpawnDelay / superSpawnDelay），
    //    实际计时与生效见 main.cpp 的 runGame
    static constexpr float ELITE_SPAWN_DELAY_BASE = 10.f;   // 精英首次登场（第 3 关）的等待秒数
    static constexpr float ELITE_SPAWN_DELAY_STEP = 3.f;    // 精英：之后每关提前多少秒
    static constexpr float ELITE_SPAWN_DELAY_FLOOR = 6.f;   // 精英：最快也要等多少秒
    static constexpr float SUPER_SPAWN_DELAY_BASE = 15.f;   // 超级首次登场（第 10 关）的等待秒数
    static constexpr float SUPER_SPAWN_DELAY_STEP = 2.f;    // 超级：之后每关提前多少秒
    static constexpr float SUPER_SPAWN_DELAY_FLOOR = 12.f;  // 超级：最快也要等多少秒

    // 精英与普通的刷新节奏比 —— 每刷够这么多辆普通坦克，才轮到 1 辆精英
    static constexpr int ELITE_SPAWN_RATIO = 3;
    // 注意：精英 / 超级坦克的**数值倍率不在这里** —— 那是车型自己的属性，
    // 写在 GameConfig::ELITE_STAT_BONUS / SUPER_STAT_MULT 和各自的坦克类里
    // （enemyTank/NormalTank、EliteTank、SuperTank）。本文件只描述"关卡难度"。

    // —— 道具刷新次数：第 N 关 = PROP_TOTAL_BASE + (N-1) * PROP_TOTAL_STEP ——
    // 即 3 / 5 / 7 / 9 / 11 / 13 / 15，依次类推
    static constexpr int PROP_TOTAL_BASE = 3;
    static constexpr int PROP_TOTAL_STEP = 2;

    // 一关的全部设定
    struct Params {
        int index = 1;               // 关卡序号（1 ~ COUNT）
        std::string mapName;         // 使用的地图名（对应 map/<mapName>.txt）

        int enemyTotal = 5;          // 本关**普通**坦克总数（打光即过关）
        int eliteTotal = 0;          // 本关**精英**坦克总数（第 1 关为 0，即精英不出现）
        int superTotal = 0;          // 本关**超级**坦克总数（第 8 关起才出现）
        int enemyMaxAlive = 3;       // 普通坦克场上同时存在的数量上限（3 → 10）
        int eliteMaxAlive = 0;       // 精英坦克场上上限（第 3 关起 2 → 5，之前为 0）
        int enemyInitial = 2;        // 开局就出生的数量
        float spawnSlow = 6.f;       // 场上敌人够多时的补兵间隔（秒）
        float spawnFast = 3.5f;      // 场上敌人偏少时的补兵间隔（秒）

        // 注意：**敌方坦克的数值（生命值 / 速度 / 攻击速度 / 攻防）不在这里**。
        // 那是"车型自己的属性"，完整写在各自的坦克类里，并且由各车型**自己**
        // 按关卡序号逐关调强（见 enemyTank/NormalTank、EliteTank、SuperTank）。
        // 本结构只描述"一关有多少敌人、什么时候刷、用什么地图"这类关卡信息。

        // 本关开局多少秒之后才允许刷新精英 / 超级坦克。
        // 随关卡递增**越来越早**（第 N 关 = BASE - (N-解锁关) * STEP，不低于 FLOOR），
        // 由 defaults() 按上面的常量算好；第 1、2 关没有精英，第 10 关前没有超级，
        // 这两类坦克总数为 0 时这两个值不参与刷新判定
        float eliteSpawnDelay = 30.f; // 精英坦克的出场时间（第 3 关 30 秒 → 第 15 关 6 秒）
        float superSpawnDelay = 30.f; // 超级坦克的出场时间（第 10 关 30 秒 → 第 15 关 15 秒）

        int propTotal = 3;           // 本关道具刷新总次数（被捡到才扣；超时消失不扣）
                                     // 按关卡递增 3 / 5 / 7 ...（第 N 关 = 2N+1）
    };

    /**
     * 功能: 7 关的内置默认设定（含默认地图名 level1 ~ level7，难度逐关递增）
     * 参数: 无
     * 返回: std::vector<Params> 长度恒为 COUNT
     * 作者: yys
    **/
    std::vector<Params> defaults();

    /**
     * 功能: 读取关卡配置：以 defaults() 为底，用 map/levels.cfg 里的地图名覆盖。
     *       某行缺失、地图文件不存在时该关保留默认地图。返回结果里每关的
     *       mapName 一定对应一张真实存在的地图（除非 map/ 里一张都没有）
     * 参数: 无
     * 返回: std::vector<Params> 长度恒为 COUNT
     * 作者: yys
    **/
    std::vector<Params> load();

    /**
     * 功能: 保存关卡配置：把每关的地图名按行写进 map/levels.cfg
     * 参数: levels 关卡设定（只取 mapName 写盘）
     * 返回: bool true=写盘成功
     * 作者: yys
    **/
    bool save(const std::vector<Params>& levels);

    /**
     * 功能: 可用地图名列表（map/ 目录下所有 .txt，按名字排序）
     * 参数: 无
     * 返回: std::vector<std::string> 地图名（不含扩展名）
     * 作者: yys
    **/
    std::vector<std::string> availableMaps();

    /**
     * 功能: 地图文件是否存在（map/<name>.txt）
     * 参数: name 地图名
     * 返回: bool true=存在
     * 作者: yys
    **/
    bool mapExists(const std::string& name);

} // namespace Level

#endif //TANK_LEVEL_H
