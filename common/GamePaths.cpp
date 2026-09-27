#include "common/GamePaths.h"

#include <filesystem>
#include <vector>
#include <windows.h>

namespace {

    namespace fs = std::filesystem;

    // UTF-8 → 宽字符。不能按字节硬扩：安装目录里可能有中文用户名（C:/Users/张三/…）
    std::wstring toWide(const std::string& utf8) {
        if (utf8.empty()) return std::wstring();
        const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
        if (n <= 0) return std::wstring();
        std::wstring w(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &w[0], n);
        while (!w.empty() && w.back() == L'\0') w.pop_back(); // 去掉结尾多出来的 '\0'
        return w;
    }

    // exe 所在目录。
    // ⚠ 这里返回 fs::path 而不是带尾斜杠的字符串：字符串末尾带 '/' 会让它多出
    //   一个空段，parent_path() 就只能退一层（实测踩过：资源根定位到 bin/ 而不是项目根）
    fs::path exeDirPath() {
        std::wstring buf(MAX_PATH, L'\0');
        for (;;) {
            const DWORD n = GetModuleFileNameW(nullptr, &buf[0], static_cast<DWORD>(buf.size()));
            if (n == 0) return fs::path(".");
            if (n < buf.size()) { // 没被截断：n 是写入的字符数（不含结尾 '\0'）
                buf.resize(n);
                break;
            }
            buf.resize(buf.size() * 2); // 路径比缓冲区还长，翻倍重来
        }
        return fs::path(buf).parent_path();
    }

    // 统一成"正斜杠 + 结尾斜杠"的形式（generic_u8string 在 Windows 上也给 '/'）
    std::string withSlash(const fs::path& dir) {
        return dir.generic_u8string() + "/";
    }

    // 这个目录像不像资源根：看它下面有没有 img/
    bool hasResourceDir(const fs::path& dir) {
        if (dir.empty()) return false;
        std::error_code ec;
        return fs::is_directory(dir / "img", ec);
    }

    std::string detectRoot() {
        const fs::path exeDir = exeDirPath();
        const std::vector<fs::path> candidates = {
                exeDir,                             // 安装版：资源和 exe 同级
                exeDir.parent_path(),               // exe 放在 bin/ 里
                exeDir.parent_path().parent_path()  // 开发态：<项目>/cmake-build-debug/bin/
        };
        for (const fs::path& dir : candidates) {
            if (hasResourceDir(dir)) return withSlash(dir);
        }
        return withSlash(exeDir); // 都没命中：至少保证路径自洽（就在 exe 旁边找）
    }

} // namespace

namespace GamePaths {

    const std::string& root() {
        static const std::string value = detectRoot();
        return value;
    }

    std::string resolve(const std::string& relativePath) {
        // 已经是绝对路径就别再拼了："D:/…" / "/…" / "\\…"
        if (relativePath.size() >= 2 && relativePath[1] == ':') return relativePath;
        if (!relativePath.empty() && (relativePath[0] == '/' || relativePath[0] == '\\')) return relativePath;
        return root() + relativePath;
    }

    void setWorkingDirectory() {
        const std::wstring dir = toWide(root());
        if (!dir.empty()) SetCurrentDirectoryW(dir.c_str());
    }

} // namespace GamePaths
