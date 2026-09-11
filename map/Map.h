#ifndef TANK_MAP_H
#define TANK_MAP_H

#include <SFML/Graphics.hpp>
#include <array>
#include <string>
#include <vector>

#include "common/GameConfig.h"

/**
 * 功能: 游戏地图：15 列 × 10 行的瓦片网格，用 img/map 下的素材渲染。
 *       元素与行为（本轮只做碰撞阻挡）：
 *         砖墙 Brick   —— 阻挡坦克（子弹破坏后续再做）
 *         石头 Stone   —— 阻挡坦克，不可破坏
 *         水   Water   —— 阻挡坦克（子弹可穿过），两帧循环动画
 *         草   Grass   —— 不阻挡，可通行（遮挡坦克效果后续再做）
 *         冰   Ice     —— 不阻挡，可通行（打滑效果后续再做）
 *         基地 Camp    —— 阻挡坦克，占 1 格（与其它元素同尺寸）
 *       所有瓦片都按 1 格 130px 渲染：8×8 素材放大 16.25 倍，
 *       基地 camp.png 是 16×16，放大 8.125 倍 → 同样 130px
 * 作者: yys
 */
class Map {

public:
    enum class Tile : char { Empty, Brick, Stone, Water, Grass, Ice, Camp ,Player};

    // 砖块受损状态：整块 / 只剩某个半边 / 已完全消失
    // （子弹打掉"受击的那半边"，第二发命中剩下的半边才整块消失）
    enum class BrickPart : char { Full, Left, Right, Top, Bottom, Gone };

    // 地图尺寸统一取自 GameConfig（不要在这里另写数字，否则容易两边不一致）
    static constexpr int COLS = GameConfig::MAP_COLS;               // 列数
    static constexpr int ROWS = GameConfig::MAP_ROWS;               // 行数
    static constexpr float TILE_SIZE = GameConfig::MAP_TILE_SIZE;   // 每格边长（像素）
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

    /**
     * 功能: 地图里是否用 'P' 标记了玩家出生格
     * 参数: 无
     * 返回: bool true=有标记
     * 作者: yys
    **/
    bool hasPlayerSpawn() const { return playerCol >= 0 && playerRow >= 0; }

    /**
     * 功能: 获取地图中 'P' 标记的玩家出生格坐标
     * 参数: outC/outR 输出格坐标
     * 返回: bool true=取到了（地图里标了 P）
     * 作者: yys
    **/
    bool getPlayerSpawnCell(int& outC, int& outR) const;

    /**
     * 功能: 获取玩家出生点的世界坐标（'P' 所在格的中心）；
     *       地图里没标 P 时回退到地图中部偏下的一个格子
     * 参数: 无
     * 返回: sf::Vector2f 出生点世界坐标
     * 作者: yys
    **/
    sf::Vector2f getPlayerSpawnCenter() const;

    /**
     * 功能: 获取敌方坦克出生点（布局里 'E' 标记的格中心，按行列顺序，
     *       默认是最上方一行的 最左 / 中间 / 最右 三个点）
     * 参数: 无
     * 返回: const std::vector<sf::Vector2f>& 出生点世界坐标列表
     * 作者: yys
    **/
    const std::vector<sf::Vector2f>& getEnemySpawnPoints() const { return enemySpawnPoints; }

    /**
     * 功能: 子弹命中地图的判定与结算：
     *       命中砖墙 → 打掉"受击的那半边"（第二发命中剩下的半边则整块消失）；
     *       命中石头/基地 → 只阻挡、不破坏；水/草/冰不阻挡子弹
     * 参数: rect 子弹包围盒（世界坐标）; dir 子弹飞行方向（轴对齐）
     * 返回: bool true=命中（子弹应销毁）
     * 作者: yys
    **/
    bool bulletHit(const sf::FloatRect& rect, sf::Vector2f dir);

    /**
     * 功能: 获取指定格砖块的受损状态（供调试/测试用）
     * 参数: c 列; r 行
     * 返回: BrickPart 受损状态
     * 作者: yys
    **/
    BrickPart brickPartAt(int c, int r) const;

    /**
     * 功能: 用给定的地图文本行覆盖当前地图（地图编辑/读取地图文件用）。
     *       地形字符：'.' 空 'W' 砖 'S' 石头 'G' 草 'R' 水 'I' 冰 'C' 基地；
     *       'P' 玩家出生点 / 'E' 敌方出生点只记录坐标，格子本身留空。
     *       第 0 行没有 'E' 时（编辑器保存出来的地图就是这样）敌方出生点
     *       自动兜底为 最左 / 中间 / 最右 三格
     * 参数: rows 地图文本行（不足 10 行 / 15 列时按空白补齐）
     * 返回: void
     * 作者: yys
    **/
    void applyLayout(const std::vector<std::string>& rows);

    /**
     * 功能: 清空成一张空白地图（编辑器「新建地图」用）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void clearAll();

    /**
     * 功能: 导出当前地图为地图文本行（编辑器保存用）
     * 参数: 无
     * 返回: std::vector<std::string> 10 行 × 15 列
     * 作者: yys
    **/
    std::vector<std::string> toLayout() const;

    /**
     * 功能: 设置某格地形（编辑器画图用），越界忽略；砖块会恢复成整块
     * 参数: c 列; r 行; t 地形
     * 返回: void
     * 作者: yys
    **/
    void setTile(int c, int r, Tile t);

    /**
     * 功能: 地形 → 地图文件字符（'.' 'W' 'S' 'G' 'R' 'I' 'C'）
     * 参数: t 地形
     * 返回: char 对应字符
     * 作者: yys
    **/
    static char tileToChar(Tile t);

    /**
     * 功能: 地图文件字符 → 地形（'P'/'E' 出生点标记由调用方另行处理）
     * 参数: ch 字符
     * 返回: Tile 地形（无法识别按空地处理）
     * 作者: yys
    **/
    static Tile tileFromChar(char ch);

private:
    std::array<std::array<Tile, COLS>, ROWS> grid{};
    std::array<std::array<BrickPart, COLS>, ROWS> brickParts{}; // 砖块受损状态（默认整块）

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

    int playerCol = -1;        // 玩家出生格（布局字符串里的 'P'）
    int playerRow = -1;

    std::vector<std::pair<int, int>> enemySpawnCells; // 敌方出生格（布局里的 'E'）
    std::vector<sf::Vector2f> enemySpawnPoints;       // 上式换算成世界坐标（构造末尾填充）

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
     * 功能: 解析一行地图文本（地形 + 'P'/'E' 出生点标记）
     * 参数: row 文本行; r 行号
     * 返回: void
     * 作者: yys
    **/
    void parseRow(const std::string& row, int r);

    /**
     * 功能: 由出生格列表重算敌方出生点世界坐标；一个 'E' 都没有时
     *       （编辑器保存的地图第 0 行是空的）兜底为最左/中间/最右三格
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void rebuildEnemySpawnPoints();

    /**
     * 功能: 绘制单个瓦片精灵（内部辅助）
     * 参数: target 渲染目标; texture 纹理; c 列; r 行; scale 缩放
     * 返回: void
     * 作者: yys
    **/
    void drawTile(sf::RenderTarget& target, const sf::Texture& tex, int c, int r, float scale);

    /**
     * 功能: 绘制砖块（按受损状态裁剪 wall.png 的纹理矩形，只画剩下的那半边）
     * 参数: target 渲染目标; c 列; r 行
     * 返回: void
     * 作者: yys
    **/
    void drawBrick(sf::RenderTarget& target, int c, int r);

    /**
     * 功能: 对指定格砖块造成一次伤害：整块→打掉受击半边；半边→整块消失
     * 参数: c 列; r 行; dir 子弹飞行方向（轴对齐）
     * 返回: void
     * 作者: yys
    **/
    void damageBrick(int c, int r, sf::Vector2f dir);
};

#endif //TANK_MAP_H
