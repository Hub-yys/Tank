#ifndef TANK_MENU_H
#define TANK_MENU_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

/**
 * 功能: 通用列表菜单（极简风格）：黑底 + 红色大标题 + 白色菜单项，
 *       文字用 GDI+ 渲染成纹理（见 TextTexture.h），精灵绘制。
 *       ↑↓/WS 移动选择，鼠标悬停选中，Enter/Space/左键点击确认，
 *       Esc 或关闭窗口返回 EXIT。
 *
 *       菜单项与返回值由 Config 决定，所以同一套代码既能做主菜单，
 *       也能做「地图编辑」的二级菜单（新建地图 / 修改地图 / 返回主菜单）
 * 作者: yys
 */
class Menu {

public:
    // 菜单返回值：START_GAME=开始游戏；MAP_EDITOR=进入地图编辑；
    // LEVEL_DESIGN=进入关卡设计（给 7 个关卡配地图）；
    // SETTINGS=进入设置（显示模式 + 游戏音量）；
    // LOAD_GAME=加载游戏（挑一条存档，从存档那一关接着打）；
    // EXIT=退出（主菜单里=退出程序，二级菜单里=返回上一级）；
    // NONE 只用于菜单项自身标记"功能暂未开放"，不会作为 run() 的返回值
    enum Action {
        EXIT = -1,
        NONE = -2,
        START_GAME = 0,
        MAP_EDITOR = 1,
        LEVEL_DESIGN = 2,
        SETTINGS = 3,
        LOAD_GAME = 4,
        HELP = 5      // 「操作说明」
    };

    // 菜单项：显示文本 + 选中后返回的动作值
    struct Item {
        std::string text;
        int action;
    };

    // 菜单外观与内容配置
    struct Config {
        std::string title = "坦克大战";   // 没配标题插画时的兜底文字
        std::string subtitle = "TANK WAR";
        // 开始界面的美术（路径相对资源根，见 common/GamePaths.h）。
        // 配了标题插画就画插画、不再出现那四个字；留空则维持"文字标题 + 纯黑底"
        std::string backgroundImage;
        std::string titleImage;
        std::string controlHint = "↑↓ / W S 选择    鼠标悬停选中    回车 / 空格 / 左键 确认    Esc 退出";
        // Esc 要不要顺手把窗口关掉、退出程序。
        // 主菜单用默认的 true；游戏内的「暂停」菜单必须设成 false ——
        // 那里 Esc 表示"继续游戏"，关窗口就成了误退出
        bool closeOnEscape = true;
        std::vector<Item> items;
    };

    /**
     * 功能: 构造默认主菜单（开始游戏 / 加载游戏 / 地图编辑 / 关卡设计 /
     *       操作说明 / 设置 / 退出游戏）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    Menu();

    /**
     * 功能: 用给定配置构造菜单（标题/菜单项/底部操作提示都可自定义）
     * 参数: config 菜单配置
     * 返回: 无
     * 作者: yys
    **/
    explicit Menu(Config config);

    /**
     * 功能: 运行菜单循环（阻塞，直到玩家选中某项 / 按 Esc / 关闭窗口）
     * 参数: window 目标窗口
     * 返回: int 选中项的动作值（见 Action）
     * 作者: yys
    **/
    int run(sf::RenderWindow& window);

    /**
     * 功能: 取默认主菜单配置
     * 参数: 无
     * 返回: Config 主菜单配置
     * 作者: yys
    **/
    static Config mainMenuConfig();

private:
    Config config;                   // 菜单配置（标题/菜单项/底部提示）
    int selectedIndex = 0;           // 当前选中的菜单项下标
    float hintTimer = 0.f;           // 底部提示文字的剩余显示时间（秒）
    std::string hintText;            // 底部提示文字内容
    std::string renderedHintText;    // 已生成纹理的提示文字（变化时才重新渲染）

    sf::Texture titleTexture;        // 大标题（坦克大战，红色）—— 只有没配插画时才用
    sf::Texture titleArtTexture;     // 标题插画（config.titleImage）
    sf::Texture backgroundTexture;   // 整屏背景（config.backgroundImage）
    sf::Texture subtitleTexture;     // 英文副标题（TANK WAR）
    std::vector<sf::Texture> itemTextures;         // 未选中菜单项（白色）
    std::vector<sf::Texture> itemSelectedTextures; // 选中菜单项（红色 + ">" 前缀）
    std::vector<sf::FloatRect> itemHitRects;        // 每个菜单项的鼠标命中区域（居中，用于悬停/点击检测）
    sf::Texture hintTexture;         // 底部提示文字（按需生成）
    sf::Texture controlHintTexture;  // 底部操作说明
    sf::Sprite sprite;               // 复用同一个精灵来绘制各纹理

    /**
     * 功能: 由 config 生成全部文字纹理与鼠标命中区（两个构造函数共用）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void build();

    /**
     * 功能: 计算第 i 个菜单项的中心 y 坐标（与绘制位置一致）
     * 参数: i 菜单项下标
     * 返回: float 中心 y 坐标
     * 作者: yys
    **/
    float getItemCenterY(size_t i) const;

    /**
     * 功能: 有没有配标题插画（决定标题怎么画、菜单整体放在哪）
     * 参数: 无
     * 返回: bool true = 用插画
     * 作者: yys
    **/
    bool hasTitleArt() const;

    /**
     * 功能: 菜单项纵向布局参数（有插画时整体下移，见实现）
     * 参数: 无
     * 返回: float 首项中心 y / 相邻两项间距
     * 作者: yys
    **/
    float itemFirstY() const;
    float itemStepY() const;

    /**
     * 功能: 把精灵居中摆放（以给定中心坐标为准）
     * 参数: texture 要绘制的纹理; centerX/centerY 中心坐标
     * 返回: void
     * 作者: yys
    **/
    void drawCentered(sf::RenderWindow& window, const sf::Texture& texture, float centerX, float centerY);

    /**
     * 功能: 按当前状态绘制一帧菜单（标题、菜单项、底部提示）
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);
};

#endif //TANK_MENU_H
