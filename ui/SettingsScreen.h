#ifndef TANK_SETTINGSSCREEN_H
#define TANK_SETTINGSSCREEN_H

#include <SFML/Graphics.hpp>
#include <string>

#include "common/GameConfig.h"
#include "setting/Settings.h"

/**
 * 功能: 「设置」界面：显示模式（窗口 / 全屏）与游戏音量。
 *
 *       两项改动都是**立即生效**的：点「全屏」当场切窗口，拖音量滑块
 *       当场就能听出响度变化（拖动时会发一个试听音）。返回主菜单时
 *       统一写盘，所以不存在"忘了保存"的情况。
 *
 *       操作：
 *         ↑ ↓ / W S        在「显示模式」「游戏音量」两行之间移动
 *         ← → / A D        调整当前这一行的值
 *         鼠标              点「窗口」「全屏」直接切换；点 / 拖滑块改音量
 *         回车 / Esc        保存并返回主菜单
 * 作者: yys
 */
class SettingsScreen {

public:
    /**
     * 功能: 构造界面：读取已保存的设置，生成全部文字纹理
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    SettingsScreen();

    /**
     * 功能: 运行设置循环
     * 参数: window 目标窗口（切换全屏会销毁重建它）
     * 返回: int 0=正常返回；-1=窗口被关闭（调用方应退出程序）
     * 作者: yys
    **/
    int run(sf::RenderWindow& window);

private:
    // —— 内容区布局（逻辑坐标 WINDOW_WIDTH×WINDOW_HEIGHT，水平居中，宽 970）——
    // 左边界由窗口逻辑宽度算出来，改地图/窗口尺寸时它会自动重新居中
    static constexpr float CONTENT_W = 970.f;
    static constexpr float CONTENT_X = (static_cast<float>(GameConfig::WINDOW_WIDTH) - CONTENT_W) / 2.f;
    static constexpr float CONTENT_RIGHT = CONTENT_X + CONTENT_W;

    // —— 显示模式那一行 ——
    static constexpr float DISPLAY_LABEL_Y = 400.f; // "显示模式" 中心 y
    static constexpr float BUTTON_Y = 452.f;        // 按钮顶边 y
    static constexpr float BUTTON_W = 300.f;
    static constexpr float BUTTON_H = 96.f;
    static constexpr float BUTTON_GAP = 24.f;

    // —— 音量那一行 ——
    static constexpr float VOLUME_LABEL_Y = 690.f;  // "游戏音量" / 百分比 中心 y
    static constexpr float TRACK_Y = 776.f;         // 轨道中心 y
    static constexpr float TRACK_H = 16.f;
    static constexpr float HANDLE_W = 34.f;
    static constexpr float HANDLE_H = 62.f;
    static constexpr float TRACK_HIT_PAD = 34.f;    // 轨道命中区上下各外扩这么多，方便点中

    // 光标所在行
    static constexpr int ROW_DISPLAY = 0;
    static constexpr int ROW_VOLUME = 1;

    Settings settings;                 // 界面进来时的设置（返回时写盘的是当前值）
    bool currentFullscreen = false;    // 当前实际生效的显示模式
    float volume = 70.f;               // 当前音量 0~100
    int cursor = ROW_DISPLAY;          // 光标所在行（见 ROW_*）
    bool dragging = false;             // 是否正在拖音量滑块
    sf::Clock previewClock;            // 试听音效的节流计时（连续拖动时别把声池刷爆）

    // —— 文字纹理（GDI+ 生成较慢，构造时一次性做好）——
    sf::Texture titleTexture;
    sf::Texture subtitleTexture;
    sf::Texture hintTexture;
    sf::Texture footerTexture;
    sf::Texture displayLabelTexture;
    sf::Texture volumeLabelTexture;
    sf::Texture windowButtonTexture;     // 白色"窗口"，绘制时按状态染色
    sf::Texture fullscreenButtonTexture; // 白色"全屏"，绘制时按状态染色
    sf::Texture volumeValueTexture;      // "70%"，数值变化时重建
    std::string renderedVolumeText;      // 上面那张纹理对应的文字（相同则不重建）
    sf::Texture scaleMinTexture;         // "0 静音"
    sf::Texture scaleMaxTexture;         // "100 最大"

    // —— 绘制件 ——
    sf::Sprite sprite;
    sf::RectangleShape rowMark;      // 光标所在行左侧的金色竖条
    sf::RectangleShape buttonBg;     // 分段按钮底色
    sf::RectangleShape buttonFrame;  // 按钮描边（鼠标悬停时显示）
    sf::RectangleShape trackBg;      // 轨道底（未选中的部分）
    sf::RectangleShape trackFill;    // 轨道已选中部分（金色）
    sf::RectangleShape handle;       // 滑块手柄

    // —— 静态布局计算（与 draw 共用，保证命中区和画出来的位置一致）——
    static sf::FloatRect windowButtonRect();
    static sf::FloatRect fullscreenButtonRect();
    static sf::FloatRect trackHitRect();
    static float trackLeftX();
    static float trackRightX();
    static float volumeToX(float v);   // 音量 → 手柄中心 x
    static float xToVolume(float x);   // 鼠标 x → 音量

    /**
     * 功能: 切换显示模式：销毁重建窗口并重新适配 view
     * 参数: window 目标窗口; fullscreen true=全屏
     * 返回: bool true=切换成功（false=建窗失败，仍是原模式）
     * 作者: yys
    **/
    bool setFullscreen(sf::RenderWindow& window, bool fullscreen);

    /**
     * 功能: 设置音量：立即应用到音频系统，可选播一个试听音
     * 参数: v 目标音量 0~100; preview 是否发声试听
     * 返回: void
     * 作者: yys
    **/
    void setVolume(float v, bool preview);

    /**
     * 功能: 音量百分比文字变化时重建纹理（GDI+ 渲染不便宜，值变了才重建）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void refreshVolumeTexture();

    /**
     * 功能: 绘制一帧
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     * 功能: 绘制居中文字
     * 参数: window 目标窗口; tex 文字纹理; cx/cy 中心坐标; color 染色
     * 返回: void
     * 作者: yys
    **/
    void drawText(sf::RenderWindow& window, const sf::Texture& tex,
                  float cx, float cy, const sf::Color& color = sf::Color::White);

    /**
     * 功能: 绘制左对齐文字
     * 参数: window 目标窗口; tex 文字纹理; leftX 左边界; cy 垂直中心; color 染色
     * 返回: void
     * 作者: yys
    **/
    void drawTextLeft(sf::RenderWindow& window, const sf::Texture& tex,
                      float leftX, float cy, const sf::Color& color = sf::Color::White);

    /**
     * 功能: 绘制右对齐文字
     * 参数: window 目标窗口; tex 文字纹理; rightX 右边界; cy 垂直中心; color 染色
     * 返回: void
     * 作者: yys
    **/
    void drawTextRight(sf::RenderWindow& window, const sf::Texture& tex,
                       float rightX, float cy, const sf::Color& color = sf::Color::White);
};

#endif //TANK_SETTINGSSCREEN_H
