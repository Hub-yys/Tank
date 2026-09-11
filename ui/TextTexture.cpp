#include "TextTexture.h"

#include <windows.h>
#include <gdiplus.h>
#include <vector>

using namespace Gdiplus;

namespace {

    bool g_gdiplusReady = false;
    ULONG_PTR g_gdiplusToken = 0;

    // GDI+ 只需初始化一次；游戏运行期间不关闭，避免退出时对象析构顺序问题
    void ensureGdiplus() {
        if (g_gdiplusReady) return;
        GdiplusStartupInput input;
        if (GdiplusStartup(&g_gdiplusToken, &input, nullptr) == Ok) {
            g_gdiplusReady = true;
        }
    }

    std::wstring utf8ToWide(const std::string& s) {
        if (s.empty()) return L"";
        const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        if (n <= 1) return L"";
        // 注意：必须按 n 个宽字符准备缓冲区 —— MultiByteToWideChar 会把结尾的 '\0'
        // 一起写进去。原来只留 n-1 个位置，最后那个 '\0' 写到缓冲区外面，
        // 会踩坏调用方的栈（曾导致"加载地图后 vector 内容莫名变空"这类诡异现象）
        std::wstring w(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
        w.resize(static_cast<size_t>(n - 1)); // 去掉结尾的 '\0'
        return w;
    }

} // namespace

sf::Texture makeTextTexture(const std::string& utf8Text, unsigned int fontSize, const sf::Color& color) {
    ensureGdiplus();
    sf::Texture texture;
    if (!g_gdiplusReady) return texture;

    const std::wstring text = utf8ToWide(utf8Text);
    if (text.empty()) return texture;

    // 字体：黑体（系统自带，中文齐全）
    FontFamily family(L"SimHei");
    if (family.GetLastStatus() != Ok) return texture;
    Font font(&family, static_cast<REAL>(fontSize), FontStyleRegular, UnitPixel);
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentCenter);   // 水平居中
    fmt.SetLineAlignment(StringAlignmentCenter); // 垂直居中
    fmt.SetFormatFlags(StringFormatFlagsNoClip);

    // —— 先测量文字尺寸 ——
    Bitmap tmp(1, 1, PixelFormat32bppARGB);
    Graphics g(&tmp);
    RectF layout(0, 0, 10000.f, 10000.f);
    RectF bounds;
    g.MeasureString(text.c_str(), -1, &font, layout, &fmt, &bounds);
    const int w = static_cast<int>(bounds.Width) + 8;   // 留边距，避免抗锯齿边缘被裁
    const int h = static_cast<int>(bounds.Height) + 8;
    if (w <= 0 || h <= 0) return texture;

    // —— 渲染到 32 位 ARGB 位图 ——
    Bitmap bmp(w, h, PixelFormat32bppARGB);
    Graphics gb(&bmp);
    gb.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit); // 抗锯齿
    gb.Clear(Color(0, 0, 0, 0)); // 透明背景
    SolidBrush brush(Color(color.a, color.r, color.g, color.b));
    RectF rf(0, 0, static_cast<float>(w), static_cast<float>(h));
    gb.DrawString(text.c_str(), -1, &font, rf, &fmt, &brush);

    // —— 提取像素：PixelFormat32bppARGB 内存顺序是 BGRA ——
    BitmapData data;
    Rect rc(0, 0, w, h);
    if (bmp.LockBits(&rc, ImageLockModeRead, PixelFormat32bppARGB, &data) != Ok) {
        return texture;
    }
    const BYTE* pixels = static_cast<const BYTE*>(data.Scan0);
    const int stride = static_cast<int>(data.Stride);

    sf::Image image;
    image.create(static_cast<unsigned int>(w), static_cast<unsigned int>(h));
    for (int y = 0; y < h; ++y) {
        const BYTE* row = pixels + static_cast<long long>(y) * stride;
        for (int x = 0; x < w; ++x) {
            const BYTE* p = row + x * 4;
            image.setPixel(static_cast<unsigned int>(x), static_cast<unsigned int>(y),
                           sf::Color(p[2], p[1], p[0], p[3])); // BGRA -> RGBA
        }
    }
    bmp.UnlockBits(&data);

    if (!texture.loadFromImage(image)) return texture;
    texture.setSmooth(true);
    return texture;
}
