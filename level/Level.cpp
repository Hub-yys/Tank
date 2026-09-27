#include "Level.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "map/MapFile.h"

namespace {

    // 关卡配置文件：故意用 .cfg 而不是 .txt —— MapFile::list() 只枚举 .txt，
    // 用 .cfg 它就不会被当成一张"可选地图"出现在关卡设计界面里
    constexpr const char* CONFIG_FILE = "levels.cfg";

    std::string trim(const std::string& s) {
        const size_t b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return "";
        const size_t e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    // 精英 / 超级坦克的出场时间：以**首次登场的那一关**为基准，
    // 之后每升一关往前提前 step 秒，最快不低于 floorSec 秒。
    //   第 N 关的等待时间 = max(floorSec, base - (N - unlockLevel) * step)
    // 例：精英第 3 关 30 秒，每关 -2 秒 → 第 4 关 28、第 15 关 6；
    //     超级第 10 关 30 秒，每关 -3 秒 → 第 11 关 27、第 15 关 15。
    // 未到解锁关卡的关卡也算得出来（值 >= base），但那时该类坦克总数为 0，用不到
    float spawnDelayFor(int levelIndex, int unlockLevel, float base, float step, float floorSec) {
        const int passed = std::max(0, levelIndex - unlockLevel); // 解锁之后已经过去的关卡数
        return std::max(floorSec, base - static_cast<float>(passed) * step);
    }

} // namespace

std::vector<Level::Params> Level::defaults() {
    struct Row {
        const char* map;
        int total, elite, super_, maxAlive, eliteMaxAlive, initial;
        float slow, fast;
    };
    // —— 15 关的关卡曲线 ——
    // 每一行：地图名 / 普通总数 / 精英总数 / 超级总数 /
    //          普通场上上限 / 精英场上上限 / 开局数 /
    //          补兵间隔(人多) / 补兵间隔(人少)
    //
    // 普通总数：第 1 关起按 5 / 7 / 9 ... 递增（每关 +2）
    // 精英总数：第 3 关起按 2 / 3 / 4 ... 递增（每关 +1，第 1、2 关不出现）。
    //           精英是**额外追加**的，不占普通坦克的名额 —— 过关要把两类都打光。
    //
    // 三类敌人的开放与上限（需求）：
    //   · 普通坦克：场上上限初始 3，随关卡涨到 10
    //   · 精英坦克：第 3 关起开放，场上上限初始 2，涨到 5
    //   · 超级坦克：第 10 关起开放，场上上限固定 2
    // 出场时间（开局后等多久才允许刷新，写在表下面的 spawnDelayFor 里）：
    //   · 精英：第 3 关 30 秒 → 第 15 关 6 秒，每关提前 2 秒
    //   · 超级：第 10 关 30 秒 → 第 15 关 15 秒，每关提前 3 秒
    //
    // **坦克的数值（血量 / 速度 / 攻击速度 / 攻防）不在这张表里** ——
    // 那是各车型自己的属性，完整定义在 enemyTank/NormalTank、EliteTank、SuperTank，
    // 并由各车型自己按关卡序号逐关调强。本表只管"一关有多少敌人、什么时候刷"。
    //
    // 15 关各自配一张**专属地图**（map/level1.txt ~ level15.txt），
    // 不再像以前那样从第 8 关开始重复 level1~level7。
    // 玩家也可以在「关卡设计」里把这些地图换成自己喜欢的任意地图。
    const Row rows[COUNT] = {
            {"level1",  10, 0, 0,  3, 0, 3, 6.0f, 3.5f}, // 新兵训练场
            {"level2",  12, 0, 0,  5, 0, 3, 5.5f, 3.3f}, // 砖墙走廊
            {"level3",  12, 3, 0,  5, 2, 3, 5.0f, 3.0f}, // 石阵分歧（精英登场）
            {"level4", 15, 5, 0,  7, 2, 4, 4.5f, 2.8f}, // 河岸冰原
            {"level5", 15, 7, 0,  7, 2, 4, 4.0f, 2.6f}, // 草野迷宫
            {"level6", 18, 7, 0,  7, 3, 4, 3.5f, 2.4f}, // 要塞攻坚
            {"level7", 20, 9, 0,  9, 3, 5, 3.0f, 2.2f}, // 最终堡垒
            {"level8", 20, 10, 0,  9, 3, 5, 3.0f, 2.2f}, // 二次推进
            {"level9", 22, 10, 0,  9, 4, 5, 2.9f, 2.1f}, // 铁壁长廊
            {"level10",23, 8, 1,  9, 4, 5, 2.8f, 2.0f}, // 熔岩渡口（超级坦克登场）
            {"level11",25, 9, 2,  10, 4, 6, 2.8f, 2.0f}, // 双河要塞
            {"level12",27, 12, 3, 10, 5, 6, 2.7f, 1.9f}, // 冰封迷阵
            {"level13",29, 14, 3, 10, 5, 6, 2.7f, 1.9f}, // 荆棘丛林
            {"level14",31, 17, 5, 12, 5, 6, 2.6f, 1.8f}, // 玄武岩窟
            {"level15",35, 20, 7, 15, 5, 7, 2.6f, 1.8f}, // 最终决战
    };

    std::vector<Params> levels;
    levels.reserve(COUNT);
    for (int i = 0; i < COUNT; ++i) {
        Params p;
        p.index = i + 1;
        p.mapName = rows[i].map;
        p.enemyTotal = rows[i].total;
        p.eliteTotal = rows[i].elite;
        p.superTotal = rows[i].super_;
        p.enemyMaxAlive = rows[i].maxAlive;
        p.eliteMaxAlive = rows[i].eliteMaxAlive;
        p.enemyInitial = rows[i].initial;
        p.spawnSlow = rows[i].slow;
        p.spawnFast = rows[i].fast;
        // 精英 / 超级坦克的出场时间：随关卡递增越来越早（首次登场关仍是 30 秒，
        // 之后每关往前提前——精英 2 秒、超级 3 秒，各自有下限）
        p.eliteSpawnDelay = spawnDelayFor(p.index, ELITE_UNLOCK_LEVEL, ELITE_SPAWN_DELAY_BASE,
                                          ELITE_SPAWN_DELAY_STEP, ELITE_SPAWN_DELAY_FLOOR);
        p.superSpawnDelay = spawnDelayFor(p.index, SUPER_UNLOCK_LEVEL, SUPER_SPAWN_DELAY_BASE,
                                          SUPER_SPAWN_DELAY_STEP, SUPER_SPAWN_DELAY_FLOOR);
        // 道具刷新次数：第 1 关 3 次，之后每关 +2（3 / 5 / 7 ...）
        p.propTotal = PROP_TOTAL_BASE + i * PROP_TOTAL_STEP;
        levels.push_back(std::move(p));
    }
    return levels;
}

std::vector<std::string> Level::availableMaps() {
    std::vector<std::string> names;
    for (const auto& item : MapFile::list()) {
        names.push_back(item.first);
    }
    return names;
}

bool Level::mapExists(const std::string& name) {
    if (name.empty()) return false;
    return MapFile::exists(name);
}

std::vector<Level::Params> Level::load() {
    std::vector<Params> levels = defaults();
    const std::vector<std::string> maps = availableMaps();

    // —— 用配置文件里的地图名覆盖默认值 ——
    // 逐行读，第 i 行对应第 i+1 关；行缺失/为空/指向不存在的地图时保留默认
    std::ifstream in(MapFile::directory() + CONFIG_FILE, std::ios::binary);
    if (in.is_open()) {
        std::string line;
        for (int i = 0; i < COUNT && std::getline(in, line); ++i) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const std::string name = trim(line);
            if (name.empty()) continue;
            if (std::find(maps.begin(), maps.end(), name) == maps.end()) continue;
            levels[static_cast<size_t>(i)].mapName = name;
        }
    }

    // —— 兜底 ——
    // 默认地图（level1~7）可能被玩家删掉或改名。这时退而用目录里第一张地图，
    // 保证每关都有图可加载；一张地图都没有时留空，游戏里会退回 Map 的内置布局
    for (Params& lv : levels) {
        if (mapExists(lv.mapName)) continue;
        lv.mapName = maps.empty() ? std::string() : maps.front();
    }
    return levels;
}

bool Level::save(const std::vector<Params>& levels) {
    const std::string dir = MapFile::directory();
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(dir), ec);

    std::ofstream out(dir + CONFIG_FILE, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (int i = 0; i < COUNT; ++i) {
        out << (i < static_cast<int>(levels.size()) ? levels[static_cast<size_t>(i)].mapName : "") << "\n";
    }
    out.close();
    return static_cast<bool>(out);
}
