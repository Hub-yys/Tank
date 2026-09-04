#ifndef TANK_MAP_H
#define TANK_MAP_H

#include <SFML/Graphics.hpp>
#include <array>
#include <string>
#include <vector>

/**
 * 功能: 游戏地图：15 列 × 10 行的瓦片网格，用 img/map 下的素材渲染。
 *       元素与行为（本轮只做碰撞阻挡）：
 *         砖墙 Brick   —— 阻挡坦克（子弹破坏后续再做）
 *         石头 Stone   —— 阻挡坦克，不可破坏
 *         水   Water   —— 阻挡坦克（子弹可穿过），两帧循环动画
 *         草   Grass   —— 不阻挡，可通行（遮挡坦克效果后续再做）
 *         冰   Ice     —— 不阻挡，可通行（打滑效果后续再做）
 *         基地 Camp    —— 2×2 格，阻挡坦克（被击中游戏结束后续再做）
 *       坦克≈1格：格子 130px = 8×8 素材放大 16.25 倍
 * 作者: yys
 */
class Map {

public:
    enum class Tile : char { Empty, Brick, Stone, Water, Grass, Ice, Camp };

    static constexpr int COLS = 15;              // 列数
    static constexpr int ROWS = 10;              // 行数
    static constexpr float TILE_SIZE = 130.f;    // 每格边长（像素）
    static constexpr float TILE_SCALE = 16.25f;  // 8×8 素材放大倍数（130/8）

    /**
     * 功能: 初始化地图：加载瓦片纹理、解析默认地图布局（居中放在窗口内）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    Map();

    /**
     * 功能: 绘制地图（先于坦克/子弹，瓦片在实体下层；RenderWindow/RenderTexture 均可）
     * 参数: target 渲染目标（窗口或离屏纹理）
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderTarget& target);

    /**
     * 功能: 推进地图动画（水波纹两帧切换等）
     * 参数: dateTime 帧间隔（秒）
     * 返回: void
     * 作者: yys
    **/
    void update(float dateTime);

    /**
     * 功能: 指定格的瓦片类型（越界视为砖墙，防止坦克走出地图）
     * 参数: c 列; r 行
     * 返回: Tile 瓦片类型
     * 作者: yys
    **/
    Tile tileAt(int c, int r) const;

    /**
     * 功能: 该格是否阻挡坦克（砖/石/水/基地）
     * 参数: c 列; r 行
     * 返回: bool true=阻挡
     * 作者: yys
    **/
    bool blocksTank(int c, int r) const;

    /**
     * 功能: 该格是否阻挡子弹（砖/石/基地；水可穿过）
     * 参数: c 列; r 行
     * 返回: bool true=阻挡
     * 作者: yys
    **/
    bool blocksBullet(int c, int r) const;

    /**
     * 功能: 判断世界坐标矩形是否与阻挡坦克的实心格相交（坦克碰撞检测）
     * 参数: rect 坦克包围盒（世界坐标）
     * 返回: bool true=撞到实心格
     * 作者: yys
    **/
    bool rectBlocksTank(const sf::FloatRect& rect) const;

    /**
     * 功能: 判断世界坐标矩形是否与阻挡子弹的实心格相交（子弹碰撞检测）
     * 参数: rect 子弹包围盒（世界坐标）
     * 返回: bool true=撞到实心格
     * 作者: yys
    **/
    bool rectBlocksBullet(const sf::FloatRect& rect) const;

    /**
     * 功能: 获取格子在世界坐标下的矩形
     * 参数: c 列; r 行
     * 返回: sf::FloatRect 世界坐标矩形
     * 作者: yys
    **/
    sf::FloatRect cellRect(int c, int r) const;

    /**
     * 功能: 获取格子中心的世界坐标
     * 参数: c 列; r 行
     * 返回: sf::Vector2f 中心坐标
     * 作者: yys
    **/
    sf::Vector2f cellCenter(int c, int r) const;

    /**
     * 功能: 随机找一个"空地"格（Empty，且与给定禁区不相交），用作敌方出生点
     * 参数: outC/outR 输出格坐标; forbidden 禁区矩形（如玩家出生区，可为空）; attempts 尝试次数
     * 返回: bool 是否找到
     * 作者: yys
    **/
    bool findFreeSpawnCell(int& outC, int& outR, const sf::FloatRect& forbidden, int attempts = 300) const;

    /**
     * 功能: 地图左上角的世界坐标（居中布局后的偏移）
     * 参数: 无
     * 返回: sf::Vector2f 左上角坐标
     * 作者: yys
    **/
    sf::Vector2f getOrigin() const { return sf::Vector2f(originX, originY); }

private:
    std::array<std::array<Tile, COLS>, ROWS> grid{};

    float originX = 0.f; // 地图左上角世界坐标（构造时按窗口居中计算）
    float originY = 0.f;

    // 瓦片纹理：单格 8×8（camp 为 16×16，占 2×2 格）
    sf::Texture brickTex;
    sf::Texture stoneTex;
    sf::Texture waterTex0;
    sf::Texture waterTex1;
    sf::Texture grassTex;
    sf::Texture iceTex;
    sf::Texture campTex;

    sf::Sprite sprite;         // 绘制用（复用）
    bool waterFrame = false;   // 水纹动画帧
    float waterTimer = 0.f;    // 水纹切换计时

    int campCol = -1;          // 基地左上角所在格（2×2）
    int campRow = -1;

    /**
     * 功能: 加载 img/map 下全部瓦片纹理
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void loadTextures();

    /**
     * 功能: 解析默认地图布局字符串并填充 grid
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void parseLayout();

    /**
     * 功能: 把 (c,r) 设为基地左上角，并把其右下 2×2 区域标记为基地
     * 参数: c 列; r 行
     * 返回: void
     * 作者: yys
    **/
    void setCamp(int c, int r);

    /**
     * 功能: 绘制单个瓦片精灵（内部辅助）
     * 参数: target 渲染目标; texture 纹理; c 列; r 行; scale 缩放
     * 返回: void
     * 作者: yys
    **/
    void drawTile(sf::RenderTarget& target, const sf::Texture& tex, int c, int r, float scale);
};

#endif //TANK_MAP_H
