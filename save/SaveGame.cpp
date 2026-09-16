#include "SaveGame.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>

#include "level/Level.h"

namespace {

    // 存档文件名前缀：list() 只认这个前缀的文件，save/ 里放别的东西不会被当成存档
    constexpr const char* PREFIX = "save_";

    // 去掉首尾空白
    std::string trim(const std::string& s) {
        const size_t b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return "";
        const size_t e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    // 项目根目录（带结尾 '/'）。找不到就返回空串，退化成相对路径
    // （与 setting/Settings.cpp 的做法一致：CLion 运行时工作目录是构建目录，
    //   用相对路径会把存档写到 build/bin 里去）
    std::string projectRoot() {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path root("D:/CLionProject/Tank");
        if (fs::is_directory(root, ec)) {
            return root.generic_string() + "/";
        }
        return "";
    }

    // 当前本地时刻
    std::tm localNow() {
        const std::time_t t = std::time(nullptr);
        std::tm tm{};
#if defined(_MSC_VER)
        localtime_s(&tm, &t);
#else
        const std::tm* p = std::localtime(&t);
        if (p != nullptr) tm = *p;
#endif
        return tm;
    }

    // 按格式串把时刻变成字符串（格式串都是纯 ASCII，不受系统区域设置影响）
    std::string format(const std::tm& tm, const char* fmt) {
        char buf[64] = {};
        std::strftime(buf, sizeof(buf), fmt, &tm);
        return std::string(buf);
    }

} // namespace

std::string SaveGame::directory() {
    // 注意是 saves/（复数）—— save/ 是放 SaveGame.cpp 的源码目录，
    // 两者分开，免得存档文件和源文件混在一个文件夹里
    return projectRoot() + "saves/";
}

bool SaveGame::save(int levelIndex) {
    if (levelIndex < 1 || levelIndex > Level::COUNT) return false; // 关卡号非法，不写盘

    const std::string dir = directory();
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(dir), ec);

    const std::tm tm = localNow();
    const std::string stamp = format(tm, "%Y%m%d_%H%M%S");   // 20260916_173245
    const std::string timeText = format(tm, "%Y-%m-%d %H:%M"); // 2026-09-16 17:32
    const std::string levelPart = "_lv" + std::to_string(levelIndex) + ".txt";

    // 同一秒内连存两次时文件名会撞车 → 在时间戳后面插一个序号，绝不覆盖已有存档
    std::string path = dir + PREFIX + stamp + levelPart;
    for (int n = 2; n < 1000 && std::filesystem::exists(std::filesystem::path(path), ec); ++n) {
        path = dir + PREFIX + stamp + "_" + std::to_string(n) + levelPart;
    }

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "# 坦克大战存档（游戏内按 Esc ->「保存并退出游戏」自动写入）\n"
        << "# level: 存档时所在的关卡（1 ~ " << Level::COUNT << "）\n"
        << "level=" << levelIndex << "\n"
        << "# time: 存档时刻\n"
        << "time=" << timeText << "\n";

    out.close();
    return static_cast<bool>(out);
}

std::vector<SaveGame::Slot> SaveGame::list() {
    namespace fs = std::filesystem;

    std::vector<Slot> slots;
    std::error_code ec;
    const fs::path dir(directory());
    if (!fs::is_directory(dir, ec)) return slots; // 一次都没存过 → 空列表

    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (ec) break;
        if (!entry.is_regular_file(ec)) continue;

        const std::string name = entry.path().filename().string();
        if (name.rfind(PREFIX, 0) != 0) continue;      // 不是存档文件（前缀不对）
        if (entry.path().extension() != ".txt") continue;

        Slot slot;
        slot.path = entry.path().generic_string();

        std::ifstream in(slot.path, std::ios::binary);
        if (!in.is_open()) continue;

        slot.levelIndex = 0; // 0 表示"还没从文件里读到合法关卡号"
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back(); // 兼容 CRLF
            const std::string text = trim(line);
            if (text.empty() || text[0] == '#') continue;

            const size_t eq = text.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = trim(text.substr(0, eq));
            const std::string value = trim(text.substr(eq + 1));

            if (key == "level") {
                try {
                    slot.levelIndex = std::stoi(value);
                } catch (...) {
                    slot.levelIndex = 0; // 写坏了当成非法档，下面统一跳过
                }
            } else if (key == "time") {
                slot.timeText = value;
            }
        }

        // 关卡号越界 / 读不到 → 视为坏档，跳过（不让它把加载界面搞崩）
        if (slot.levelIndex < 1 || slot.levelIndex > Level::COUNT) continue;
        if (slot.timeText.empty()) slot.timeText = "时间未知";

        slots.push_back(std::move(slot));
    }

    // 文件名是 save_<时间戳>[_序号]_lv<N>.txt，按文件名倒序排 = 最新的排最前
    std::sort(slots.begin(), slots.end(), [](const Slot& a, const Slot& b) {
        return fs::path(a.path).filename().string() > fs::path(b.path).filename().string();
    });
    return slots;
}

bool SaveGame::erase(const Slot& slot) {
    if (slot.path.empty()) return false;
    std::error_code ec;
    return std::filesystem::remove(std::filesystem::path(slot.path), ec);
}
