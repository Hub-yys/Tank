#ifndef TANK_MAPEDITOR_H
#define TANK_MAPEDITOR_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "map/Map.h"
#include "ui/Toast.h"

/**
 * 功能: 地图编辑器（从「地图编辑 → 新建地图 / 修改地图」进入）。
 *       左边是地图网格（19×13 格，与游戏里同一套瓦片绘制），
 *       右边是元素侧边栏：纵向列出可画的地图元素（元素图 + "W - 砖墙"），
 *       左键点选元素后在地图上按住左键拖拽即可连续画图，右键擦除；
 *       侧边栏还有「保存」「一键清除」「返回」三个按钮。
 *
 *       规则（对应需求）：
 *         · 保存时弹出输入框命名；地图名重名 / 没有基地 / 基地不在最后一行
 *           都会弹出失败提示，成功则弹出成功提示
 *         · 第 1 行是敌方坦克出生行 —— 这一行画了东西，保存后也是空的
 *           （界面上用底色标出；保存成功后画布会同步成文件里的样子）
 *         · 最后一行是基地老巢和玩家出生点 —— 基地必须存在且只能有一个，
 *           玩家出生点由程序固定在基地左侧 2 格，那一格画了东西也会被清掉
 * 作者: yys
 */
class MapEditor {

public:
    /**
     * 功能: 构造编辑器并新建一张空白地图（侧边栏元素表与界面文字同时准备好）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    MapEditor();

    /**
     * 功能: 载入已有地图用于修改（会弹出「打开成功」提示）
     * 参数: rows 地图文本行（来自地图文件）; mapName 原地图名（仅用于提示）
     * 返回: void
     * 作者: yys
    **/
    void loadFrom(const std::vector<std::string>& rows, const std::string& mapName);

    /**
     * 功能: 运行编辑循环（阻塞，直到按 Esc / 点「返回」/ 关闭窗口）
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void run(sf::RenderWindow& window);

private:
    // 侧边栏里的一个可画元素
    struct PaletteEntry {
        char code = '.';                 // 地图文件字符（'.' 表示"橡皮"，即擦成空地）
        std::string label;               // 显示文字，如 "W - 砖墙"
        sf::Texture icon;                // 元素贴图（橡皮用 GDI+ 画的 "×"）
        float iconScale = 1.f;           // 图标缩放到图标框大小
        sf::Texture labelTexture;        // 未选中时的名称纹理
        sf::Texture labelSelectedTexture; // 选中时的名称纹理（高亮色）
    };

    // 交互模式
    enum class Mode {
        Edit,    // 正常画图
        Naming,  // 正在输入地图名
        Message  // 正在显示弹出提示（保存成功/失败等）
    };

    // —— 画布 ——
    Map canvas;                           // 正在编辑的地图（复用 Map 的瓦片绘制）
    std::vector<PaletteEntry> palette;    // 侧边栏元素列表
    int selected = 0;                     // 当前选中的元素下标（最后一项是橡皮）

    // —— 交互状态 ——
    Mode mode = Mode::Edit;
    bool painting = false;                // 左键是否按住（拖拽画图）
    int lastPaintCol = -1;                // 上一格画的坐标（避免同一格重复处理）
    int lastPaintRow = -1;
    std::string inputName;                // 命名输入框内容
    // 打开时那张地图的名字（新建地图时为空）。保存时拿输入框内容跟它比：
    // 一样 → 这是在改自己的图，允许覆盖；不一样 → 当成另存为/新建，不许撞已有名字。
    std::string sourceName;
    std::string renderedInputName;        // 已经生成纹理的输入内容
    bool reopenNaming = false;            // 提示关闭后是否回到命名输入
    std::string pendingMessage;           // 修改模式进入时待弹出的提示
    sf::Vector2i hoverCell{-1, -1};        // 鼠标悬停的格子

    // —— 界面文字（构造时一次性生成）——
    sf::Texture titleTexture;             // "地图元素"
    sf::Texture operationHintTexture;     // 画图操作说明
    sf::Texture row0Texture;              // 第 1 行标记文字
    sf::Texture playerMarkTexture;        // "P" 玩家出生点标记
    sf::Texture saveButtonTexture;        // "保存"
    sf::Texture clearButtonTexture;       // "一键清除"
    sf::Texture backButtonTexture;        // "返回"
    sf::Texture ruleHint1Texture;         // 顶部提示 2（右键擦除）
    sf::Texture ruleHint2Texture;         // 底部规则提示 1
    sf::Texture ruleHint3Texture;         // 底部规则提示 2
    sf::Texture backHintTexture;          // 底部规则提示 3（Esc 返回）
    sf::Texture namingTitleTexture;       // "请输入地图名"
    sf::Texture namingHintTexture;        // 命名框底部提示
    sf::Texture emptyNameHintTexture;     // 输入为空时的占位提示
    sf::Texture inputTexture;             // 当前输入内容（按键后重建）

    // —— 绘制用形状 ——
    sf::RectangleShape sidebarBg;
    sf::RectangleShape paletteHighlight;
    sf::RectangleShape paletteIconBox;
    sf::RectangleShape saveButton;
    sf::RectangleShape clearButton;
    sf::RectangleShape backButton;
    sf::RectangleShape gridLineH;
    sf::RectangleShape gridLineV;
    sf::RectangleShape enemyRowHighlight;
    sf::RectangleShape hoverHighlight;
    sf::RectangleShape playerCellMark;
    sf::RectangleShape namingOverlay;
    sf::RectangleShape namingBox;
    sf::RectangleShape namingInputLine;
    sf::RectangleShape fieldBorder;
    sf::Sprite sprite;                    // 复用精灵

    Toast toast;                          // 弹出提示

    /**
     * 功能: 准备侧边栏元素（图标 + 名称纹理 + 缩放），构造时调用一次
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void buildPalette();

    /**
     * 功能: 生成界面文字纹理与几何形状，构造时调用一次
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void buildUi();

    /**
     * 功能: 第 i 个元素在侧边栏里的行矩形
     * 参数: i 元素下标
     * 返回: sf::FloatRect 行矩形
     * 作者: yys
    **/
    sf::FloatRect paletteRowRect(size_t i) const;

    /**
     * 功能: 鼠标坐标 → 地图格子（不在网格内返回 false）
     * 参数: mouse 鼠标坐标; outC/outR 输出格坐标
     * 返回: bool true=落在网格内
     * 作者: yys
    **/
    bool cellFromMouse(const sf::Vector2f& mouse, int& outC, int& outR) const;

    /**
     * 功能: 基地老巢所在列（最后一行里的 'C'），没有返回 -1
     * 参数: 无
     * 返回: int 列号
     * 作者: yys
    **/
    int campColumn() const;

    /**
     * 功能: 在指定格画上当前选中的元素（橡皮=擦成空地）。基地只允许放在
     *       最后一行，画新基地时会自动去掉旧的那个
     * 参数: c 列; r 行
     * 返回: void
     * 作者: yys
    **/
    void paint(int c, int r);

    /**
     * 功能: 保存当前画布：校验 + 写文件 + 弹提示；成功后把画布同步成文件里
     *       的实际内容（第 1 行清空、玩家出生点那一格清掉）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void saveMap();

    /**
     * 功能: 处理命名输入框的键盘输入（回车确认 / Esc 取消 / 退格 / 字符）
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void handleNamingInput(sf::RenderWindow& window);

    /**
     * 功能: 绘制一帧
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     * 功能: 绘制一行居中文字（复用精灵）
     * 参数: window 目标窗口; tex 文字纹理; centerX/centerY 中心坐标; topAnchored 是否按上边缘对齐
     * 返回: void
     * 作者: yys
    **/
    void drawText(sf::RenderWindow& window, const sf::Texture& tex, float centerX, float y, bool topAnchored);
};

#endif //TANK_MAPEDITOR_H
