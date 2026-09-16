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

} // namespace

std::vector<Level::Params> Level::defaults() {
    // —— 7 关的难度曲线 ——
    // 每一行：地图名 / 敌人总数 / 场上上限 / 开局数 / 血量 / 速度 /
    //          射击间隔下限 / 上限 / 补兵间隔(场上人多) / 补兵间隔(场上人少)
    // 设计意图：数量、硬度、速度、射速四条线同时往上走，但每关只明显推进一步，
    //           免得第 2 关就卡住。玩家速度是 500，所以敌方速度最高只到 480。
    struct Row {
        const char* map;
        int total, maxAlive, initial, health;
        float speed, shootMin, shootMax, slow, fast;
    };
    const Row rows[COUNT] = {
            {"level1",  6, 2, 2, 1, 300.f, 2.8f, 4.8f, 6.0f, 3.5f}, // 新兵训练场
            {"level2",  8, 3, 2, 1, 330.f, 2.6f, 4.4f, 5.5f, 3.3f}, // 砖墙走廊
            {"level3", 10, 3, 3, 2, 360.f, 2.4f, 4.0f, 5.0f, 3.0f}, // 石阵分歧
            {"level4", 12, 4, 3, 2, 390.f, 2.2f, 3.7f, 4.5f, 2.8f}, // 河岸冰原
            {"level5", 14, 4, 3, 2, 420.f, 2.0f, 3.4f, 4.0f, 2.6f}, // 草野迷宫
            {"level6", 17, 5, 4, 3, 450.f, 1.8f, 3.1f, 3.5f, 2.4f}, // 要塞攻坚
            {"level7", 20, 6, 4, 3, 480.f, 1.6f, 2.8f, 3.0f, 2.2f}, // 最终堡垒
    };

    std::vector<Params> levels;
    levels.reserve(COUNT);
    for (int i = 0; i < COUNT; ++i) {
        Params p;
        p.index = i + 1;
        p.mapName = rows[i].map;
        p.enemyTotal = rows[i].total;
        p.enemyMaxAlive = rows[i].maxAlive;
        p.enemyInitial = rows[i].initial;
        p.enemyHealth = rows[i].health;
        p.enemySpeed = rows[i].speed;
        p.enemyShootMin = rows[i].shootMin;
        p.enemyShootMax = rows[i].shootMax;
        p.spawnSlow = rows[i].slow;
        p.spawnFast = rows[i].fast;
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
