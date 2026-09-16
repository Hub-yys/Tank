#ifndef TANK_SIDEBAR_H
#define TANK_SIDEBAR_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "common/GameConfig.h"

/**
 * 功能: 游戏右侧信息栏：显示「敌方坦克剩余数量 / 玩家生命值 / 玩家积分」，
 *       底部附击杀得分规则（普通 100 / 精英 300 / 首领 500）。
 *       信息栏固定在场地右边框外侧（x 从 GameConfig::SIDEBAR_X 起，
 *       宽 GameConfig::SIDEBAR_WIDTH，高度与窗口一致），坦克和子弹进不来。
 *
 *       文字用 GDI+ 预生成纹理（SFML 2.6.1 渲染中文有缺陷，见 TextTexture.h）；
 *       数字额外用 0~9 十张字形纹理拼接绘制 —— 分值每帧都在变，
 *       如果每次变化都重新渲染文字纹理，GDI+ 的开销会拖慢帧率。
 * 作者: yys
 */
class Sidebar {

public:
    /**
     * 功能: 初始化信息栏：生成标签/提示文字纹理与 0~9 字形纹理，加载图标
     *       （GDI+ 渲染较慢，整局游戏只构造一次，放在主循环外）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    Sidebar();

    /**
     * 功能: 绘制信息栏（场地右边框外侧的整条区域）
     * 参数: target 渲染目标; enemyRemaining 敌方坦克剩余数量;
     *       playerHealth 玩家生命值; playerScore 玩家积分;
     *       level 当前关卡序号（1 起，传 0 表示不显示关卡行）;
     *       levelCount 关卡总数
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderTarget& target, int enemyRemaining, int playerHealth, int playerScore,
              int level = 0, int levelCount = 0);

private:
    sf::Texture enemyLabelTexture;   // "敌方坦克"
    sf::Texture lifeLabelTexture;    // "玩家生命"
    sf::Texture scoreLabelTexture;   // "玩家积分"
    sf::Texture ruleLabelTexture;    // "得分规则"

    sf::Texture enemyIconTexture;    // img/ui/eIcon.png（敌方坦克小图标）
    sf::Texture lifeIconTexture;     // img/ui/pIcon.png（玩家坦克小图标）

    std::vector<sf::Texture> digitTextures; // 0~9 字形（白色，绘制时用精灵颜色染色）
    std::vector<sf::Texture> legendTextures; // 得分规则三行文字

    // —— 关卡进度（信息栏最顶部一行）——
    sf::Texture levelTexture;   // "第 N 关 / 共 M 关"
    int renderedLevel = -1;     // 上面那张纹理对应的关卡号（变化才重建，GDI+ 渲染不便宜）

    sf::RectangleShape background;   // 信息栏底色（比纯黑略亮，和战场区分开）
    sf::RectangleShape separator;    // 得分规则上方的分隔线
    sf::Sprite sprite;               // 复用同一个精灵绘制各纹理

    /**
     * 功能: 生成 0~9 十张数字字形纹理（同字号同颜色，便于拼接任意数值）
     * 参数: fontSize 字号(像素); color 颜色
     * 返回: std::vector<sf::Texture> 下标即数字本身
     * 作者: yys
    **/
    static std::vector<sf::Texture> makeDigitTextures(unsigned int fontSize, const sf::Color& color);

    /**
     * 功能: 计算一个整数用数字纹理拼出来的总宽度（像素）
     * 参数: value 数值（负数按 0 算）; base 字形起始下标（0=小号，10=大号）
     * 返回: float 总宽度
     * 作者: yys
    **/
    float numberWidth(int value, size_t base = 0) const;

    /**
     * 功能: 以左对齐方式绘制一个整数（逐位拼接数字纹理）
     * 参数: target 渲染目标; value 数值; leftX 左边起始 x;
     *       centerY 垂直中心 y; color 文字颜色（给白色字形染色）;
     *       base 字形起始下标（0=小号，10=大号）
     * 返回: void
     * 作者: yys
    **/
    void drawNumberAt(sf::RenderTarget& target, int value, float leftX, float centerY,
                      const sf::Color& color, size_t base = 0);

    /**
     * 功能: 绘制「小图标 + 数字」一行，整体在信息栏内水平居中
     * 参数: target 渲染目标; icon 图标纹理; value 数值; centerY 垂直中心 y;
     *       color 数字颜色
     * 返回: void
     * 作者: yys
    **/
    void drawIconNumber(sf::RenderTarget& target, const sf::Texture& icon, int value,
                        float centerY, const sf::Color& color);

    /**
     * 功能: 绘制一行居中文字（标签/规则说明）
     * 参数: target 渲染目标; texture 文字纹理; centerY 垂直中心 y; color 染色
     * 返回: void
     * 作者: yys
    **/
    void drawCentered(sf::RenderTarget& target, const sf::Texture& texture,
                      float centerY, const sf::Color& color);
};

#endif //TANK_SIDEBAR_H
