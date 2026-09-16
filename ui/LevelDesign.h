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
 *       操作：
 *         ↑ ↓ / W S        选择关卡
 *         ← → / A D / 滚轮  切换当前关使用的地图
 *         回车 / 点击「保存」 写盘并返回主菜单
 *         Esc               不保存直接返回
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
    // —— 地图缩略图尺寸：15 列 × 10 行 = 3:2，和地图本身同比例 ——
    static constexpr float THUMB_W = 1170.f;
    static constexpr float THUMB_H = 780.f;
    static constexpr float THUMB_X = 900.f;
    static constexpr float THUMB_Y = 250.f;

    // —— 左侧关卡列表布局 ——
    static constexpr float LIST_X = 140.f;
    static constexpr float LIST_W = 640.f;
    static constexpr float LIST_TOP = 250.f;
    static constexpr float ITEM_H = 122.f;

    std::vector<std::string> mapNames;   // 可选地图名（按名字排序）
    std::vector<sf::Texture> mapThumbs;  // 与 mapNames 一一对应的缩略图
    std::vector<Level::Params> levels;   // 7 关设定（只改了 mapName 才会写盘）
    std::vector<int> chosen;             // 每关选中的地图下标（对应 mapNames）

    int cursor = 0;                      // 当前光标所在的关卡（0 ~ COUNT-1）
    int renderedTitleLevel = -1;         // 已生成标题纹理的关卡号（变化才重建）

    sf::Texture titleTexture;            // "关卡设计"
    sf::Texture hintTexture;             // 顶部说明
    sf::Texture footerTexture;           // 底部操作提示
    sf::Texture emptyTexture;            // 一张地图都没有时的提示
    sf::Texture levelTextures[Level::COUNT];  // "第 N 关"
    sf::Texture mapNameTextures[Level::COUNT];// 每关当前地图名
    std::string renderedMapName[Level::COUNT];// 上面那张纹理对应的地图名（变化才重建）
    sf::Texture titleLevelTexture;       // 右侧"第 N 关 · 地图名"标题

    sf::Texture saveButtonTexture;       // "保存并返回"
    sf::Texture saveButtonHotTexture;    // "保存并返回"（鼠标悬停）
    sf::FloatRect saveButtonRect;        // 保存按钮的命中区

    sf::Sprite sprite;
    sf::RectangleShape listBg;           // 左侧列表底色
    sf::RectangleShape itemBg;           // 单个关卡条目底色
    sf::RectangleShape itemFrame;        // 选中条目的高亮边框
    sf::RectangleShape thumbBg;          // 缩略图黑底
    sf::RectangleShape thumbFrame;       // 缩略图外框
    sf::RectangleShape saveButtonBg;     // 保存按钮底

    Toast toast;                         // 保存结果提示

    /**
     * 功能: 预渲染所有可选地图的缩略图（按真实布局离屏渲染后缩小）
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
