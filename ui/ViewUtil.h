#ifndef TANK_VIEWUTIL_H
#define TANK_VIEWUTIL_H

#include <SFML/Graphics.hpp>

/**
 * 功能: 逻辑坐标与窗口像素之间的适配层。
 *
 *       所有界面都是按**固定逻辑尺寸**（GameConfig::WINDOW_WIDTH ×
 *       WINDOW_HEIGHT = 2250×1320）写死坐标来绘制的。窗口切换到全屏后
 *       实际分辨率会变成屏幕分辨率（本机 3072×1920），两者不成比例，
 *       于是这里给一个"等比缩放 + 居中"的 view，多出来的边留黑边
 *       （letterbox）。这样同一套界面代码在窗口 / 全屏下都正确，
 *       同时也顺带支持了玩家手动拖拽改变窗口大小。
 *
 *       ⚠ 鼠标坐标必须用 mousePosition() 换算：全屏下屏幕像素和逻辑坐标
 *         之间差了缩放和黑边偏移，直接用 sf::Mouse::getPosition(window)
 *         会让按钮点不准。
 * 作者: yys
 */
namespace ViewUtil {

    /**
     * 功能: 按窗口当前尺寸算出"等比缩放 + 居中"的 view
     * 参数: windowSize 窗口的像素尺寸
     * 返回: sf::View 逻辑坐标 (0,0,WINDOW_WIDTH,WINDOW_HEIGHT) 对应的视图
     * 作者: yys
    **/
    sf::View gameView(const sf::Vector2u& windowSize);

    /**
     * 功能: 把 gameView 应用到窗口。每个渲染循环在绘制前调用一次即可，
     *       窗口尺寸没变化时内部会跳过，开销可忽略
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void apply(sf::RenderWindow& window);

    /**
     * 功能: 让内部的尺寸缓存失效，强制下一次 apply 重设 view。
     *       窗口被销毁重建（例如切换全屏）之后必须调一次：
     *       重建会把 view 重置成默认值，而此时窗口尺寸可能和缓存一样，
     *       不重置缓存的话 apply 会误以为"view 还是对的"而跳过
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void reset();

    /**
     * 功能: 把鼠标位置从窗口像素换算成逻辑坐标（命中检测统一用它）
     * 参数: window 目标窗口
     * 返回: sf::Vector2f 逻辑坐标下的鼠标位置
     * 作者: yys
    **/
    sf::Vector2f mousePosition(const sf::RenderWindow& window);

    /**
     * 功能: 把任意窗口像素坐标换算成逻辑坐标。
     *       专门给 sf::Event::MouseMoved 用 —— 事件里的 mouseMove.x/y
     *       是窗口像素坐标，和 sf::Mouse::getPosition 一样不能直接拿去
     *       跟逻辑坐标系的矩形做命中检测
     * 参数: window 目标窗口; pixelX/pixelY 窗口像素坐标
     * 返回: sf::Vector2f 逻辑坐标
     * 作者: yys
    **/
    sf::Vector2f toLogical(const sf::RenderWindow& window, int pixelX, int pixelY);

}

#endif //TANK_VIEWUTIL_H
