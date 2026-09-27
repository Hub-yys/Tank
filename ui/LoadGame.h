#ifndef TANK_LOADGAME_H
#define TANK_LOADGAME_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "level/Level.h"
#include "save/SaveGame.h"
#include "ui/Toast.h"

/**
 * 功能: 「加载游戏」界面：列出 save/ 目录下的全部存档，选中一条就进入那一关。
 *
 *       每一条存档显示三样东西（对应需求）：
 *         · 缩略图 —— 该关所用地图的真实布局（离屏渲染后缩小）
 *         · 关卡名 —— "关卡 3"
 *         · 时间   —— 存档时刻 "2026-09-16 17:32"
 *       左侧列表每行一个缩略图 + 关卡名 + 时间，右侧再放一张大的缩略图预览。
 *
 *       操作：
 *         ↑ ↓ / W S / 滚轮  选择存档（列表超过 5 条时自动滚动）
 *         回车 / 空格        加载选中的存档
 *         鼠标               点某一行选中，点「加载」按钮确认
 *         Delete            删除选中存档（按两次确认，3 秒内有效）
 *         Esc               返回主菜单
 *
 *       存档条数不限，列表固定显示 MAX_VISIBLE 行，超出的靠滚动看。
 * 作者: yys
 */
class LoadGame {

public:
    /**
     * 功能: 构造界面：读关卡配置、预渲染 7 关的地图缩略图、枚举现有存档
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    LoadGame();

    /**
     * 功能: 运行加载循环
     * 参数: window 目标窗口; outLevelIndex 输出：选中时要加载的关卡序号（1 ~ COUNT）
     * 返回: int 0=已选中一条存档（outLevelIndex 有效）；-1=取消返回（Esc / 一条存档都没有）；
     *          -2=窗口被关闭（调用方应退出程序）
     * 作者: yys
    **/
    int run(sf::RenderWindow& window, int& outLevelIndex);

private:
    // —— 左侧存档列表布局 ——
    static constexpr float LIST_X = 120.f;
    static constexpr float LIST_W = 760.f;
    static constexpr float LIST_TOP = 240.f;
    static constexpr float ITEM_H = 158.f;
    static constexpr int   MAX_VISIBLE = 5;      // 列表固定显示这么多行，多的滚动

    // —— 行内的小缩略图（≈3:2 版面；地图本身 19×13 ≈ 1.46:1，拉伸形变 <3%）——
    static constexpr float ROW_THUMB_W = 200.f;
    static constexpr float ROW_THUMB_H = 133.f;

    // —— 右侧的大缩略图预览 ——
    static constexpr float THUMB_W = 960.f;
    static constexpr float THUMB_H = 640.f;
    static constexpr float THUMB_X = 1110.f;
    static constexpr float THUMB_Y = 330.f;   // 上移 50，给图下方的「关卡 N · 时间」留位置

    // —— 底部两个按钮 ——
    static constexpr float BUTTON_W = 380.f;
    static constexpr float BUTTON_H = 86.f;
    static constexpr float LOAD_BUTTON_X = THUMB_X;             // 1110
    static constexpr float DELETE_BUTTON_X = THUMB_X + 480.f;   // 1590
    static constexpr float BUTTON_Y = 1080.f;

    // —— 删除确认 ——
    static constexpr float CONFIRM_SECONDS = 3.f;

    std::vector<SaveGame::Slot> slots;      // 当前全部存档（新的在前）
    std::vector<Level::Params> levels;      // 7 关设定（只为取地图名）
    std::vector<sf::Texture> levelThumbs;   // 7 关的地图缩略图，下标 = 关卡号 - 1
    std::vector<sf::Texture> rowLevelTexts; // 每行的"关卡 N"
    std::vector<sf::Texture> rowTimeTexts;  // 每行的存档时间

    int cursor = 0;               // 光标所在的存档下标
    int scroll = 0;               // 列表滚动位置：第一条可见存档的下标
    int pendingDelete = -1;       // 待确认删除的存档下标；-1=没有
    float confirmTimer = 0.f;     // 删除确认的剩余有效时间（秒）

    sf::Texture titleTexture;     // "加载游戏"
    sf::Texture footerTexture;    // 底部操作提示
    sf::Texture emptyTexture;     // 一条存档都没有时的提示
    sf::Texture confirmTexture;   // "再按一次确认删除"
    sf::Texture loadButtonTexture;
    sf::Texture deleteButtonTexture;
    sf::Texture previewTitleTexture; // "关卡 N · 时间"
    std::string renderedPreviewKey;  // 上面那张纹理对应的内容（没变就不重建）

    sf::Sprite sprite;            // 画文字用
    sf::Sprite thumbSprite;       // 画缩略图用（和 sprite 分开，免得 setScale 互相污染）
    sf::RectangleShape listBg;
    sf::RectangleShape rowBg;
    sf::RectangleShape rowFrame;
    sf::RectangleShape thumbBg;
    sf::RectangleShape thumbFrame;
    sf::RectangleShape loadButtonBg;
    sf::RectangleShape deleteButtonBg;
    sf::RectangleShape scrollTrack;
    sf::RectangleShape scrollThumb;

    Toast toast;

    /**
     * 功能: 重新枚举存档并重建每行的文字纹理，同时把光标/滚动位置夹回合法范围
     *       （删除存档后调用）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void reloadSlots();

    /**
     * 功能: 预渲染 7 关所用地图的缩略图（离屏渲染整张地图再缩放，与关卡设计同法）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void buildThumbnails();

    /**
     * 功能: 列表里第 visibleRow 行（可见行，不是存档下标）的矩形
     * 参数: visibleRow 可见行下标（0 ~ MAX_VISIBLE-1）
     * 返回: sf::FloatRect 行矩形
     * 作者: yys
    **/
    static sf::FloatRect rowRect(int visibleRow);

    /**
     * 功能: 当前列表实际显示几行（存档少于 MAX_VISIBLE 时就是存档条数）
     * 参数: 无
     * 返回: int 可见行数
     * 作者: yys
    **/
    int visibleCount() const;

    /**
     * 功能: 鼠标点落在哪一条存档上
     * 参数: point 鼠标逻辑坐标
     * 返回: int 存档下标；-1=没落在任何一行上
     * 作者: yys
    **/
    int rowAt(const sf::Vector2f& point) const;

    /**
     * 功能: 移动光标并把滚动位置跟上（保证光标那一行一定看得见）
     * 参数: step 步长（±1）
     * 返回: void
     * 作者: yys
    **/
    void moveCursor(int step);

    /**
     * 功能: 请求删除选中存档：第一次只是记下待删项并要求二次确认，第二次才真删
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void requestDelete();

    static sf::FloatRect loadButtonRect();
    static sf::FloatRect deleteButtonRect();

    /**
     * 功能: 绘制一帧
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);

    void drawText(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy);
    void drawTextLeft(sf::RenderWindow& window, const sf::Texture& tex, float leftX, float cy);
};

#endif //TANK_LOADGAME_H
