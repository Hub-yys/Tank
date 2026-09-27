#ifndef TANK_LEVELDESIGN_H
#define TANK_LEVELDESIGN_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "level/Level.h"
#include "ui/Toast.h"

/**
 * 功能: 「关卡设计」界面：给 7 个关卡各挑一张地图。
 *       左边列出第 1 ~ 7 关（含每关当前选用的地图名），右边是这张地图的
 *       缩略图预览（按地图文件真实布局渲染）。
 *
 *       挑地图有两条路：
 *         · 快捷方式：← → / A D / 滚轮 在当前这一关上循环翻地图
 *         · 「选择地图」：回车（或点底部按钮）弹出一层地图选择层，把**所有**
 *           地图的缩略图 + 名称平铺出来，挑中的那张就是这一关要用的图；
 *           在这里按「保存并返回」= 替换 + 写盘 + 回主菜单，一步到位
 *
 *       操作：
 *         ↑ ↓ / W S          选择关卡
 *         ← → / A D / 滚轮    切换当前关使用的地图
 *         回车 / 点「选择地图」 打开地图选择层
 *         Esc                不保存直接返回
 *
 *       地图列表来自 map/ 目录下所有 .txt；一关只能用一张地图，
 *       但多关可以共用同一张（不限制重复）。
 * 作者: yys
 */
class LevelDesign {

public:
    /**
     * 功能: 构造界面：读取当前关卡配置、枚举可选地图、预渲染所有地图缩略图
     *       （缩略图只在构造时渲染一次，之后切换地图只是换着画）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    LevelDesign();

    /**
     * 功能: 运行关卡设计循环
     * 参数: window 目标窗口
     * 返回: int 0=已保存并返回；-1=取消返回（Esc / 关闭窗口）
     * 作者: yys
    **/
    int run(sf::RenderWindow& window);

private:
    // 界面模式：Browse=关卡列表（默认）；Picking=地图选择层（整层盖在关卡列表上）
    enum class Mode { Browse, Picking };

    // 地图选择层里一次按键的结果
    enum class PickAction {
        None,    // 还在选择层里继续
        Confirm, // 已确认（替换 + 写盘成功，调用方回主菜单）
        Cancel,  // 放弃选择，回关卡列表
        Close    // 窗口被关掉
    };

    // —— 地图缩略图尺寸（≈3:2 版面；地图本身是 19 列 × 13 行 ≈ 1.46:1，
    //    渲染时等比拉伸到卡片里，形变不到 3%，肉眼看不出来）——
    static constexpr float THUMB_W = 1170.f;
    static constexpr float THUMB_H = 780.f;
    static constexpr float THUMB_X = 900.f;
    static constexpr float THUMB_Y = 250.f;

    // —— 左侧关卡列表布局 ——
    static constexpr float LIST_X = 140.f;
    static constexpr float LIST_W = 640.f;
    static constexpr float LIST_TOP = 250.f;
    static constexpr float ITEM_H = 122.f;

    // —— 地图选择层布局（卡片尺寸与「地图编辑 → 修改地图」那套一致，观感统一）——
    static constexpr int PICK_COLS = 4;        // 每页 4 列
    static constexpr int PICK_ROWS = 2;        // 每页 2 行
    static constexpr int PICK_PER_PAGE = PICK_COLS * PICK_ROWS;
    static constexpr float PICK_CARD_W = 480.f;
    static constexpr float PICK_CARD_H = 420.f;
    static constexpr float PICK_THUMB_W = 480.f;
    static constexpr float PICK_THUMB_H = 320.f;
    static constexpr float PICK_GAP_X = 40.f;
    static constexpr float PICK_GAP_Y = 60.f;
    static constexpr float PICK_LEFT = 120.f;
    static constexpr float PICK_TOP = 230.f;

    std::vector<std::string> mapNames;   // 可选地图名（按名字排序）
    std::vector<sf::Texture> mapThumbs;  // 与 mapNames 一一对应的缩略图（右侧大预览用）
    std::vector<sf::Texture> pickThumbs; // 同上，但尺寸小一圈（选择层的网格卡片用）
    std::vector<Level::Params> levels;   // 7 关设定（只改了 mapName 才会写盘）
    std::vector<int> chosen;             // 每关选中的地图下标（对应 mapNames）

    int cursor = 0;                      // 当前光标所在的关卡（0 ~ COUNT-1）
    int renderedTitleLevel = -1;         // 已生成标题纹理的关卡号（变化才重建）

    // —— 地图选择层的状态 ——
    Mode mode = Mode::Browse;
    int pickIndex = 0;                   // 选择层里光标所在的地图下标
    int pickPage = 0;                    // 选择层当前页
    int renderedPickPage = -1;           // 已生成页码纹理的页（变化才重建）
    int renderedPickLevel = -1;          // 已生成选择层标题的关卡号（变化才重建）

    sf::Texture titleTexture;            // "关卡设计"
    sf::Texture hintTexture;             // 顶部说明
    sf::Texture footerTexture;           // 底部操作提示
    sf::Texture emptyTexture;            // 一张地图都没有时的提示
    sf::Texture levelTextures[Level::COUNT];  // "第 N 关"
    sf::Texture mapNameTextures[Level::COUNT];// 每关当前地图名
    std::string renderedMapName[Level::COUNT];// 上面那张纹理对应的地图名（变化才重建）
    sf::Texture titleLevelTexture;       // 右侧"第 N 关 · 地图名"标题

    sf::Texture selectMapButtonTexture;  // "选择地图"
    sf::FloatRect selectMapButtonRect;   // 选择地图按钮的命中区

    // —— 地图选择层的文字 ——
    std::vector<sf::Texture> pickNameTextures; // 选择层里每张地图的名字
    sf::Texture pickTitleTexture;        // 选择层标题："第 N 关  ·  选择地图"
    sf::Texture pickHintTexture;         // 选择层顶部操作说明
    sf::Texture pickFootTexture;         // 选择层底部：地图张数
    sf::Texture pickPageTexture;         // 选择层底部：页码（多于一页时用）
    sf::Texture pickSaveTexture;         // "保存并返回"
    sf::Texture inUseTagTexture;         // "使用中"（当前这一关正用着的那张图）

    sf::FloatRect pickSaveRect;          // 选择层里「保存并返回」按钮的命中区

    sf::Sprite sprite;
    sf::RectangleShape listBg;           // 左侧列表底色
    sf::RectangleShape itemBg;           // 单个关卡条目底色
    sf::RectangleShape itemFrame;        // 选中条目的高亮边框
    sf::RectangleShape thumbBg;          // 缩略图黑底
    sf::RectangleShape thumbFrame;       // 缩略图外框
    sf::RectangleShape selectMapButtonBg;// 选择地图按钮底

    // —— 地图选择层用到的形状 ——
    sf::RectangleShape pickOverlay;      // 整层暗底（盖住关卡列表）
    sf::RectangleShape pickCardBg;       // 地图卡片底
    sf::RectangleShape pickCardFrame;    // 卡片选中高亮边框
    sf::RectangleShape pickThumbBg;      // 卡片里的缩略图黑底
    sf::RectangleShape pickSaveBg;       // 「保存并返回」按钮底
    sf::RectangleShape inUseBar;         // 「使用中」卡片顶部的绿色条
    sf::RectangleShape inUseChipBg;      // 「使用中」小标签底

    Toast toast;                         // 保存结果提示

    /**
     * 功能: 预渲染所有可选地图的缩略图（按真实布局离屏渲染后缩小）。
     *       一次渲染出两种尺寸：右侧大预览用的大图 + 选择层网格用的小图
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void buildThumbnails();

    /**
     * 功能: 把某一关当前选用的地图名重建成文字纹理（地图名没变就不重建）
     * 参数: levelIndex 关卡下标（0 ~ COUNT-1）
     * 返回: void
     * 作者: yys
    **/
    void refreshMapNameTexture(int levelIndex);

    /**
     * 功能: 切换某一关使用的地图（在 mapNames 里循环移动 step 步）
     * 参数: levelIndex 关卡下标; step 步长（±1）
     * 返回: void
     * 作者: yys
    **/
    void switchMap(int levelIndex, int step);

    /**
     * 功能: 第 index 个关卡条目的矩形（左侧列表里的一行）
     * 参数: index 关卡下标（0 ~ COUNT-1）
     * 返回: sf::FloatRect 条目矩形
     * 作者: yys
    **/
    static sf::FloatRect itemRect(int index);

    /**
     * 功能: 鼠标点落在哪个关卡条目上
     * 参数: point 鼠标坐标
     * 返回: int 关卡下标；-1=没落在任何条目上
     * 作者: yys
    **/
    static int itemAt(const sf::Vector2f& point);

    /**
     * 功能: 打开地图选择层：光标落到当前这一关正用的那张图上，并翻到对应页
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void openPicker();

    /**
     * 功能: 确认选择：把选中的地图换给当前高亮这一关，然后写盘。
     *       写盘失败会弹提示并留在选择层里继续改
     * 参数: 无
     * 返回: bool true=已替换且写盘成功（调用方回主菜单）
     * 作者: yys
    **/
    bool pickConfirm();

    /**
     * 功能: 选择层里第 slot 个格子的矩形（slot 是页内序号 0 ~ PER_PAGE-1）
     * 参数: slot 页内序号
     * 返回: sf::FloatRect 卡片矩形
     * 作者: yys
    **/
    static sf::FloatRect pickCardRect(int slot);

    /**
     * 功能: 选择层一共几页（至少 1 页）
     * 参数: 无
     * 返回: int 页数
     * 作者: yys
    **/
    int pickPageCount() const;

    /**
     * 功能: 处理地图选择层里的一个事件（键盘 / 鼠标 / 滚轮）
     * 参数: window 目标窗口; event 待处理事件
     * 返回: PickAction 本事件导致的结果
     * 作者: yys
    **/
    PickAction handlePickEvent(sf::RenderWindow& window, const sf::Event& event);

    /**
     * 功能: 保存当前配置到 map/levels.cfg，并用 Toast 反馈结果
     * 参数: 无
     * 返回: bool true=保存成功
     * 作者: yys
    **/
    bool saveToDisk();

    /**
     * 功能: 绘制一帧
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     * 功能: 绘制地图选择层（整层盖在关卡列表上）
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void drawPicker(sf::RenderWindow& window);

    /**
     * 功能: 绘制一张居中文字纹理
     * 参数: window 目标窗口; tex 文字纹理; cx/cy 中心坐标
     * 返回: void
     * 作者: yys
    **/
    void drawText(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy);

    /**
     * 功能: 绘制左对齐文字纹理
     * 参数: window 目标窗口; tex 文字纹理; leftX 左边界; cy 垂直中心
     * 返回: void
     * 作者: yys
    **/
    void drawTextLeft(sf::RenderWindow& window, const sf::Texture& tex, float leftX, float cy);
};

#endif //TANK_LEVELDESIGN_H
