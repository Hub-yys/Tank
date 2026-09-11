#ifndef COMMON_GAMECONFIG_H
#define COMMON_GAMECONFIG_H

/**
 * 功能: 游戏全局配置常量（地图尺寸、场地/边框、右侧信息栏、窗口尺寸）
 * 参数: 无
 * 返回: 无
 * 作者: yys
 */
namespace GameConfig {

    // —— 地图尺寸与格子边长（像素）——
    // 15 列 × 10 行，每格 130px（坦克、子弹、瓦片都按一格 130px 绘制）
    // 注意：Map 类的 COLS/ROWS/TILE_SIZE 直接引用这里，两边不会写歪
    static constexpr int MAP_COLS = 15;
    static constexpr int MAP_ROWS = 10;
    static constexpr float MAP_TILE_SIZE = 130.f;

    // 黄色边框厚度（像素）：坦克/子弹的边界钳制都以边框内沿为准
    // （main.cpp 的场地边框、Tank/EnemyTank 的越界钳制、Bullet 的销毁边界都用它）
    static constexpr float BORDER_THICKNESS = 10.f;

    // —— 游戏场地（地图 + 四周边框）——
    // 地图原点正好落在边框内沿，最外圈格子的中心与坦克边界钳制位置
    // 精确对齐（10+65=75），否则贴边那一列/行会因偏移 10px 而卡住走不动
    static constexpr float FIELD_WIDTH =
            static_cast<float>(MAP_COLS) * MAP_TILE_SIZE + 2.f * BORDER_THICKNESS;  // 1970
    static constexpr float FIELD_HEIGHT =
            static_cast<float>(MAP_ROWS) * MAP_TILE_SIZE + 2.f * BORDER_THICKNESS;  // 1320

    // —— 右侧信息栏（显示敌方坦克剩余数量 / 玩家生命值 / 玩家积分）——
    // 信息栏贴在场地右边框外侧，坦克和子弹都进不去（边界钳制只认场地范围）
    static constexpr float SIDEBAR_WIDTH = 330.f;
    static constexpr float SIDEBAR_X = FIELD_WIDTH; // 信息栏左边界

    // 窗口尺寸 = 场地 + 右侧信息栏（高度与场地一致）
    static constexpr float WINDOW_WIDTH = FIELD_WIDTH + SIDEBAR_WIDTH; // 2300
    static constexpr float WINDOW_HEIGHT = FIELD_HEIGHT;               // 1320

}

#endif //COMMON_GAMECONFIG_H
