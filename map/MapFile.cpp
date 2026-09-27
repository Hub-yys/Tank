#include "MapFile.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "common/GameConfig.h"
#include "common/GamePaths.h"

namespace {

    constexpr int COLS = GameConfig::MAP_COLS;
    constexpr int ROWS = GameConfig::MAP_ROWS;

    const char EMPTY = '.';
    const char CAMP = 'C';
    const char PLAYER = 'P';

    // 玩家出生点固定在基地左侧几格
    constexpr int PLAYER_OFFSET_FROM_CAMP = 2;

    // 去掉首尾空白
    std::string trim(const std::string& s) {
        const size_t b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return "";
        const size_t e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    // 把行补齐/裁剪成 COLS 个字符
    std::string fitRow(const std::string& row) {
        std::string out = row;
        if (static_cast<int>(out.size()) < COLS) out.append(static_cast<size_t>(COLS) - out.size(), EMPTY);
        if (static_cast<int>(out.size()) > COLS) out.resize(static_cast<size_t>(COLS));
        return out;
    }

    // 基地所在列（最后一行里的 'C'），没有则返回 -1
    int campColInLastRow(const std::vector<std::string>& rows) {
        if (static_cast<int>(rows.size()) < ROWS) return -1;
        const std::string& last = rows[ROWS - 1];
        for (int c = 0; c < COLS && c < static_cast<int>(last.size()); ++c) {
            if (last[static_cast<size_t>(c)] == CAMP) return c;
        }
        return -1;
    }

    // 地图名里不允许出现的字符（文件名非法字符）
    bool hasIllegalChar(const std::string& name) {
        return name.find_first_of("\\/:*?\"<>|") != std::string::npos;
    }

} // namespace

std::string MapFile::directory() {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path projectDir(GamePaths::resolve("map"));
    if (fs::is_directory(projectDir, ec)) {
        return projectDir.generic_string() + "/";
    }
    return "map/";
}

std::vector<std::string> MapFile::emptyLayout() {
    return std::vector<std::string>(static_cast<size_t>(ROWS),
                                    std::string(static_cast<size_t>(COLS), EMPTY));
}

std::vector<std::string> MapFile::normalize(const std::vector<std::string>& rows) {
    std::vector<std::string> out;
    out.reserve(static_cast<size_t>(ROWS));
    for (int r = 0; r < ROWS; ++r) {
        const std::string src = (r < static_cast<int>(rows.size())) ? rows[static_cast<size_t>(r)] : "";
        out.push_back(fitRow(src));
    }

    // 第 0 行是敌方坦克的出生行：整行清空（哪怕画了东西）
    out[0] = std::string(static_cast<size_t>(COLS), EMPTY);

    // 先清掉所有玩家出生点标记，再按基地位置重新写一遍
    for (std::string& row : out) {
        for (char& ch : row) {
            if (ch == PLAYER) ch = EMPTY;
        }
    }
    const int campCol = campColInLastRow(out);
    if (campCol >= PLAYER_OFFSET_FROM_CAMP) {
        // 玩家固定站在基地左侧 2 格：这一格即使画了东西也会被清掉
        out[ROWS - 1][static_cast<size_t>(campCol - PLAYER_OFFSET_FROM_CAMP)] = PLAYER;
    }
    return out;
}

std::string MapFile::trimName(const std::string& raw) {
    return trim(raw);
}

MapFile::SaveResult MapFile::validate(const std::vector<std::string>& rows, const std::string& name,
                                      bool allowOverwrite) {
    SaveResult res;

    const std::string mapName = trim(name);
    if (mapName.empty()) {
        res.message = "保存失败：请先输入地图名";
        return res;
    }
    if (hasIllegalChar(mapName)) {
        res.message = "保存失败：地图名不能包含 \\ / : * ? \" < > | 这些字符";
        return res;
    }
    // 同名判定要区分「改自己的图」和「新建」：
    //   修改已有地图时（allowOverwrite）覆盖它是正常操作，不该拦；
    //   新建/另存为时撞上别人的名字才要拦，免得手滑把已有地图覆盖掉。
    if (!allowOverwrite && exists(mapName)) {
        res.message = "保存失败：地图名「" + mapName + "」已存在，请换一个名字"
                      "（想覆盖它请从「修改地图」里打开）";
        return res;
    }

    // —— 基地老巢校验 ——
    int campCount = 0;
    int campRow = -1;
    int campCol = -1;
    for (int r = 0; r < ROWS && r < static_cast<int>(rows.size()); ++r) {
        const std::string& row = rows[static_cast<size_t>(r)];
        for (int c = 0; c < COLS && c < static_cast<int>(row.size()); ++c) {
            if (row[static_cast<size_t>(c)] != CAMP) continue;
            ++campCount;
            campRow = r;
            campCol = c;
        }
    }
    if (campCount == 0) {
        res.message = "保存失败：地图里没有基地老巢（C），请先在最后一行放置基地";
        return res;
    }
    if (campCount > 1) {
        res.message = "保存失败：只能放置一个基地老巢（当前有 " + std::to_string(campCount) + " 个）";
        return res;
    }
    if (campRow != ROWS - 1) {
        res.message = "保存失败：基地老巢必须放在最后一行";
        return res;
    }
    if (campCol < PLAYER_OFFSET_FROM_CAMP) {
        res.message = "保存失败：基地老巢太靠左，它左侧要留 " +
                      std::to_string(PLAYER_OFFSET_FROM_CAMP) + " 格给玩家坦克";
        return res;
    }

    res.ok = true;
    return res;
}

MapFile::SaveResult MapFile::save(const std::vector<std::string>& rows, const std::string& name,
                                  bool allowOverwrite) {
    SaveResult res = validate(rows, name, allowOverwrite);
    if (!res.ok) return res;

    const std::string mapName = trim(name);
    const std::vector<std::string> finalRows = normalize(rows);
    const std::string path = directory() + mapName + ".txt";

    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(directory()), ec);

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        res.ok = false;
        res.message = "保存失败：无法写入文件 " + path;
        return res;
    }
    for (const std::string& row : finalRows) {
        out << row << "\n";
    }
    out.close();
    if (!out) {
        res.ok = false;
        res.message = "保存失败";
        return res;
    }

    res.path = path;
    res.message = "保存成功：「" + mapName + "」";
    return res;
}

std::vector<std::pair<std::string, std::string>> MapFile::list() {
    namespace fs = std::filesystem;
    std::vector<std::pair<std::string, std::string>> maps;
    std::error_code ec;
    const fs::path dir(directory());
    if (!fs::is_directory(dir, ec)) return maps;

    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (ec) break;
        if (!entry.is_regular_file(ec)) continue;
        if (entry.path().extension() != ".txt") continue;
        maps.emplace_back(entry.path().stem().string(), entry.path().generic_string());
    }
    std::sort(maps.begin(), maps.end(),
              [](const std::pair<std::string, std::string>& a,
                 const std::pair<std::string, std::string>& b) { return a.first < b.first; });
    return maps;
}

bool MapFile::load(const std::string& path, std::vector<std::string>& outRows) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;

    std::vector<std::string> rows;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back(); // 兼容 CRLF
        // 全空行且已经读够行数就忽略（末尾空行）
        rows.push_back(line);
        if (static_cast<int>(rows.size()) >= ROWS) break;
    }
    if (static_cast<int>(rows.size()) < ROWS) return false; // 行数不够，不是合法地图

    outRows.clear();
    outRows.reserve(static_cast<size_t>(ROWS));
    for (int r = 0; r < ROWS; ++r) outRows.push_back(fitRow(rows[static_cast<size_t>(r)]));
    return true;
}

bool MapFile::exists(const std::string& name) {
    namespace fs = std::filesystem;
    std::error_code ec;
    return fs::exists(fs::path(directory() + trim(name) + ".txt"), ec);
}
