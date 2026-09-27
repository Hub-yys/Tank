#ifndef TANK_HELPSCREEN_H
#define TANK_HELPSCREEN_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

/**
 * 功能: 「操作说明」界面：分两页讲清上手需要的全部信息。
 *
 *       第 1 页「操作」—— 每一个按键干什么（移动 / 开火 / 技能 Q / 大招 R / 暂停 / 商店输入）
 *       第 2 页「玩法」—— 目标与失败条件、三类敌方坦克、道具、积分商店与机型、地形、伤害公式
 *
 *       内容全部是静态文字，构造时一次性生成纹理（GDI+ 生成很慢，不能每帧重建）。
 *
 *       操作：
 *         ← → / A D      翻页（也可以直接点顶部页签）
 *         回车 / Esc     返回
 *         点右上角 X     返回
 * 作者: yys
 */
class HelpScreen {

public:
    /**
     * 功能: 构造界面：生成标题、页签、两页的全部文字纹理
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    HelpScreen();

    /**
     * 功能: 运行说明界面（阻塞，直到返回或关闭窗口）
     * 参数: window 目标窗口
     * 返回: int 0=正常返回；-1=窗口被关闭（调用方应退出程序）
     * 作者: yys
    **/
    int run(sf::RenderWindow& window);

private:
    // 一页正文里的一行：左边是金色的"键位/词条"，右边是说明
    struct Row {
        sf::Texture label;
        sf::Texture text;
    };

    static constexpr int PAGE_COUNT = 2;

    // —— 版面（逻辑坐标 WINDOW_WIDTH×WINDOW_HEIGHT）——
    static constexpr float TITLE_Y = 118.f;
    static constexpr float SUBTITLE_Y = 186.f;
    static constexpr float TAB_Y = 300.f;        // 页签中心 y
    static constexpr float TAB_W = 300.f;
    static constexpr float TAB_H = 78.f;
    static constexpr float TAB_GAP = 40.f;
    static constexpr float TAB_TOP = TAB_Y - TAB_H / 2.f;
    static constexpr float ROW_TOP = 418.f;      // 第一行文字中心 y
    static constexpr float ROW_GAP = 72.f;       // 行距（第 2 页有 10 行，留够底部空间）
    static constexpr float LABEL_LEFT = 250.f;   // 键位列左边界
    static constexpr float TEXT_LEFT = 700.f;    // 说明列左边界
    static constexpr float BACK_BTN_W = 240.f;
    static constexpr float BACK_BTN_H = 76.f;
    static constexpr float BACK_BTN_Y = 1176.f;
    static constexpr float HINT_Y = 1145.f;      // 提示行：在正文与「返回」按钮之间那条空档里

    int page = 0;                 // 当前页（0=操作，1=玩法）
    std::vector<Row> opRows;      // 第 1 页
    std::vector<Row> ruleRows;    // 第 2 页

    // —— 静态素材 ——
    sf::Texture titleTexture;
    sf::Texture subtitleTexture;
    sf::Texture tabTextures[PAGE_COUNT];
    sf::Texture tabSelTextures[PAGE_COUNT]; // 选中的页签（前面带 > 且更大）
    sf::Texture pageIndicators[PAGE_COUNT]; // "1 / 2" / "2 / 2"（各页一张，避免每帧生成）
    sf::Texture hintTexture;
    sf::Texture backTexture;

    sf::Sprite sprite;
    sf::RectangleShape overlay;
    sf::RectangleShape tabBg;
    sf::RectangleShape backBg;

    /**
     * 功能: 生成一页正文的行纹理
     * 参数: rows 输出; items 每行的「键位, 说明」文字对
     * 返回: void
     * 作者: yys
    **/
    static void buildRows(std::vector<Row>& rows,
                          const std::vector<std::pair<std::string, std::string>>& items);

    /**
     * 功能: 把一页正文画出来（逐行：左键位 + 右说明）
     * 参数: target 目标; rows 该页的行
     * 返回: void
     * 作者: yys
    **/
    void drawRows(sf::RenderTarget& target, const std::vector<Row>& rows);

    void drawText(sf::RenderTarget& target, const sf::Texture& tex, float cx, float cy,
                  sf::Color color = sf::Color::White);
    void drawTextLeft(sf::RenderTarget& target, const sf::Texture& tex, float leftX, float cy,
                      sf::Color color = sf::Color::White);
};

#endif //TANK_HELPSCREEN_H
