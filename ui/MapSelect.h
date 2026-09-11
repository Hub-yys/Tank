#ifndef TANK_MAPSELECT_H
#define TANK_MAPSELECT_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "map/Map.h"
#include "ui/Toast.h"

/**
 * 功能: 「地图编辑 → 修改地图」的地图选择界面：把地图目录下所有地图文件
 *       以小缩略图的形式列出来（缩略图按地图真实布局渲染，不是随便画的），
 *       双击某张缩略图即载入这张地图进入编辑器修改。
 *       读取失败会弹出提示；地图目录里没有文件时给出提示文字。
 *       翻页：← → / A D / 鼠标滚轮；返回：Esc。
 * 作者: yys
 */
class MapSelect {

public:
    /**
     * 功能: 构造界面：枚举地图目录下所有 .txt 并渲染缩略图
     *       （缩略图一次性渲染好，运行时不再重画）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    MapSelect();

    /**
     * 功能: 运行选择循环
     * 参数: window 目标窗口; outName 输出选中的地图名;
     *       outRows 输出选中地图的文本行（可直接给编辑器载入）
     * 返回: bool true=双击选中并读取成功；false=按 Esc/点返回（回上一级）
     * 作者: yys
    **/
    bool run(sf::RenderWindow& window, std::string& outName, std::vector<std::string>& outRows);

private:
    // 一张地图卡片
    struct Entry {
        std::string name;   // 地图名（文件名去掉 .txt）
        std::string path;   // 完整路径
        sf::Texture thumb;  // 缩略图（按真实布局渲染）
        sf::Texture nameTexture; // 地图名文字（构造时生成一次，避免每帧重建）
        bool readable = true; // 文件是否可读（读不了的用红字标出）
    };

    static constexpr int COLS_PER_PAGE = 4;  // 每页 4 列
    static constexpr int ROWS_PER_PAGE = 2;  // 每页 2 行
    static constexpr int PER_PAGE = COLS_PER_PAGE * ROWS_PER_PAGE;

    std::vector<Entry> entries;   // 所有地图
    int selected = 0;             // 当前光标位置（全局下标）
    int page = 0;                 // 当前页
    int renderedPage = -1;        // 已经生成页码纹理的页（页码变化才重建文本）
    float clockSeconds = 0.f;     // 累计时间（双击判定用）
    float lastClickTime = -10.f;  // 上次点击时间
    int lastClickIndex = -1;      // 上次点击的卡片下标

    // —— 界面文字 ——
    sf::Texture titleTexture;     // "修改地图"
    sf::Texture hintTexture;      // "双击缩略图进入修改"
    sf::Texture emptyTexture;     // 没有地图时的提示
    sf::Texture footerTexture;    // 底部操作提示
    sf::Texture pageTexture;      // 页码
    sf::Texture badFileTexture;   // "文件损坏，无法读取"
    sf::Sprite sprite;

    Toast toast;                  // 弹出提示（读取失败等）

    sf::RectangleShape cardBg;      // 卡片底
    sf::RectangleShape cardFrame;   // 卡片边框（选中高亮）
    sf::RectangleShape fieldBg;     // 缩略图底（黑色）
    sf::RectangleShape scrollBar;   // 翻页指示条

    /**
     * 功能: 卡片矩形（按页内序号计算，参数是该页内的位置 0..7）
     * 参数: slot 页内序号
     * 返回: sf::FloatRect 卡片矩形
     * 作者: yys
    **/
    static sf::FloatRect cardRect(int slot);

    /**
     * 功能: 绘制一帧
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     * 功能: 绘制一行居中文字
     * 参数: window 目标窗口; tex 文字纹理; cx/cy 中心坐标
     * 返回: void
     * 作者: yys
    **/
    void drawText(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy);
};

#endif //TANK_MAPSELECT_H
