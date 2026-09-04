#ifndef COMMON_GAMECONFIG_H
#define COMMON_GAMECONFIG_H

/**
 * 功能: 游戏全局配置常量（窗口尺寸、场地边框厚度等）
 * 参数: 无
 * 返回: 无
 * 作者: yys
 */
namespace GameConfig {

    // 窗口尺寸（像素）：与 main.cpp 中 sf::VideoMode(1600, 900) 保持一致
    static constexpr float WINDOW_WIDTH = 2000.f;
    static constexpr float WINDOW_HEIGHT = 1400.f;

    // 黄色边框厚度（像素）：坦克/子弹的边界钳制都以边框内沿为准
    // （main.cpp 中窗口边框、Tank/EnemyTank 的越界钳制、Bullet 的销毁边界都用它）
    static constexpr float BORDER_THICKNESS = 10.f;

}

#endif //COMMON_GAMECONFIG_H
