#include "Settings.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace {

    constexpr const char* FILE_NAME = "settings.cfg";

    // 去掉首尾空白
    std::string trim(const std::string& s) {
        const size_t b = s.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) return "";
        const size_t e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    // 项目根目录（带结尾 '/'）。找不到就返回空串，退化成相对路径
    std::string projectRoot() {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path root("D:/CLionProject/Tank");
        if (fs::is_directory(root, ec)) {
            return root.generic_string() + "/";
        }
        return "";
    }

} // namespace

std::string Settings::file() {
    return projectRoot() + FILE_NAME;
}

Settings Settings::load() {
    Settings s; // 默认值：窗口模式 + 音量 70

    std::ifstream in(file(), std::ios::binary);
    if (!in.is_open()) return s; // 还没保存过设置 → 用默认值

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back(); // 兼容 CRLF
        const std::string text = trim(line);
        if (text.empty() || text[0] == '#') continue;              // 注释与空行

        const size_t eq = text.find('=');
        if (eq == std::string::npos) continue;                     // 不是 key=value，跳过
        const std::string key = trim(text.substr(0, eq));
        const std::string value = trim(text.substr(eq + 1));

        if (key == "fullscreen") {
            s.fullscreen = (value == "1" || value == "true" || value == "on");
        } else if (key == "volume") {
            try {
                s.volume = std::stof(value);
            } catch (...) {
                // 数值写坏了（比如被手改成 "abc"）→ 保留默认音量
            }
            s.volume = std::clamp(s.volume, 0.f, 100.f);           // 越界值夹紧
        }
    }
    return s;
}

bool Settings::save(const Settings& s) {
    const std::string path = file();

    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "# 坦克大战设置（游戏内「设置」界面会自动写入这个文件）\n"
        << "# fullscreen: 0=窗口模式  1=全屏模式\n"
        << "fullscreen=" << (s.fullscreen ? 1 : 0) << "\n"
        << "# volume: 0~100，0 为静音\n"
        << "volume=" << static_cast<int>(std::clamp(s.volume, 0.f, 100.f) + 0.5f) << "\n";

    out.close();
    return static_cast<bool>(out);
}
