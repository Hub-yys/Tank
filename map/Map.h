#ifndef TANK_MAP_H
#define TANK_MAP_H

#include <SFML/Graphics.hpp>
#include <array>
#include <string>
#include <vector>

#include "common/GameConfig.h"

/**
 * 功能: 游戏地图：19 列 × 13 行的瓦片网格，用 img/map 下的素材渲染。
 *       元素与行为：
 *         砖墙 Brick   —— 阻挡坦克，子弹打两下碎（先掉受击半边）
 *         石头 Stone   —— 阻挡坦克，要累计命中 STONE_DURABILITY 次才碎
 *         水   Water   —— 阻挡坦克（子弹可穿过），两帧循环动画
 *         草   Grass   —— 不阻挡，且**画在坦克上层**（坦克钻进去会被草遮住）
 *         冰   Ice     —— 不阻挡，坦克在上面会打滑（惯性，见 GameConfig::ICE_RESPONSE）
 *         基地 Camp    —— 阻挡坦克，占 1 格；被敌方子弹命中即爆毁（本局失败）
 *       所有瓦片都按 1 格 MAP_TILE_SIZE（当前 100px）渲染：8×8 素材放大
 *       TILE_SCALE 倍，基地 camp.png 是 16×16，按 TILE_SIZE/16 放大 → 同样一格。
 *       尺寸全部由格子边长算出来，改格子大小瓦片会跟着一起缩
 *
 *       绘制分两层：drawGround() 画地面（除草地以外的一切），
 *       drawGrass() 画草丛。游戏主循环在坦克/子弹之后再调 drawGrass()，
 *       才能实现"草丛隐藏坦克"；缩略图等场景直接用 draw()（两层一起画）。
 * 作者: yys
 */
class Map {

public:
    enum class Tile : char { Empty, Brick, Stone, Water, Grass, Ice, Camp ,Player};

    // 砖块受损状态：整块 / 只剩某个半边 / 已完全消失
    // （子弹打掉"受击的那半边"，第二发命中剩下的半边才整块消失）
    enum class BrickPart : char { Full, Left, Right, Top, Bottom, Gone };

    // 石头不是一发就碎：要累计命中这么多次才裂开变成空地。
    // 没打够的时候只留裂纹（绘制时按剩余耐久把石头画得越来越暗）。
    static constexpr int STONE_DURABILITY = 3;
    static constexpr int STONE_TEX_SIZE = 8;                       // stone.png 是 8x8 素材
    static constexpr int STONE_PEEL[STONE_DURABILITY] = {4, 2, 2}; // 三发各剥掉几条像素（4+2+2=8，正好剥光一格）

    // 地图尺寸统一取自 GameConfig（不要在这里另写数字，否则容易两边不一致）
    static constexpr int COLS = GameConfig::MAP_COLS;               // 列数
    static constexpr int ROWS = GameConfig::MAP_ROWS;               // 行数
    static constexpr float TILE_SIZE = GameConfig::MAP_TILE_SIZE;   // 每格边长（像素）
    // 8×8 素材放大到一格：130px 时代是 16.25，现在由格子边长直接算出来，
    // 格子尺寸一改瓦片就跟着变，不会再出现"格子小了但砖块还是 130px"的错位
    static constexpr float TILE_SCALE = TILE_SIZE / 8.f;

    /**
     * 功能: 初始化地图：加载瓦片纹理、解析默认地图布局（居中放在窗口内）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    Map();

    /**
     * 功能: 绘制整张地图（地面层 + 草丛层，草丛在最上面）。
     *       缩略图/编辑器这类"不需要坦克夹在中间"的场景用它；
     *       游戏主循环请改用 drawGround() + drawGrass() 分两次画
     * 参数: target 渲染目标（窗口或离屏纹理）
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderTarget& target);

    /**
     * 功能: 绘制地面层：除草地以外的全部瓦片（砖/石/水/冰/基地）
     * 参数: target 渲染目标
     * 返回: void
     * 作者: yys
    **/
    void drawGround(sf::RenderTarget& target);

    /**
     * 功能: 绘制草丛层：只画草地。游戏里必须在坦克/子弹之后调用，
     *       草丛才会盖在坦克身上，实现"进草地就被藏起来"
     * 参数: target 渲染目标
     * 返回: void
     * 作者: yys
    **/
    void drawGrass(sf::RenderTarget& target);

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
     * 功能: 世界坐标点落在哪一格上（坦克"脚下是什么地形"用这个查）
     * 参数: worldPos 世界坐标
     * 返回: Tile 该点所在格的瓦片类型
     * 作者: yys
    **/
    Tile tileAtWorld(const sf::Vector2f& worldPos) const;

    /**
     * 功能: 该世界坐标点是否位于冰面上（坦克打滑判定）
     * 参数: worldPos 世界坐标
     * 返回: bool true=在冰上
     * 作者: yys
    **/
    bool isIceAt(const sf::Vector2f& worldPos) const;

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
     * 功能: 随机找一个**上半区**的空地格，用作精英坦克的出生点。
     *       上半区 = 第 0 行到第 ROWS/2-1 行（13 行地图就是 r0~r5），
     *       需求要求精英坦克只刷新在地图上半部分
     * 参数: outC/outR 输出格坐标; attempts 尝试次数
     * 返回: bool 是否找到
     * 作者: yys
    **/
    bool findFreeUpperSpawnCell(int& outC, int& outR, int attempts = 300) const;

    /**
     * 功能: 地图上半区与下半区的分界线（世界坐标 y）。出生点 y 小于它就算上半区
     * 参数: 无
     * 返回: float 分界线 y
     * 作者: yys
    **/
    float upperHalfBottomY() const;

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
     *       命中石头 → 扣 1 点耐久，扣光才碎成空地；
     *       命中基地 → 只阻挡不破坏，但**如果是敌方子弹**则把基地打爆（本局失败）；
     *       水/草/冰不阻挡子弹
     * 参数: rect 子弹包围盒（世界坐标）; dir 子弹飞行方向（轴对齐）;
     *       fromPlayer 这颗是不是玩家打出的（只有敌方子弹能毁基地）
     * 返回: bool true=命中（子弹应销毁）
     * 作者: yys
    **/
    bool bulletHit(const sf::FloatRect& rect, sf::Vector2f dir, bool fromPlayer = false,
                   int damage = 1);

    /**
     * 功能: 获取指定格砖块的受损状态（供调试/测试用）
     * 参数: c 列; r 行
     * 返回: BrickPart 受损状态
     * 作者: yys
    **/
    BrickPart brickPartAt(int c, int r) const;

    /**
     * 功能: 获取指定格石头的剩余耐久（供调试/测试用）
     * 参数: c 列; r 行
     * 返回: int 剩余耐久（非石头格返回 0）
     * 作者: yys
    **/
    int stoneHpAt(int c, int r) const;

    /**
     * 功能: 基地是否已被敌方打爆
     * 参数: 无
     * 返回: bool true=已爆毁
     * 作者: yys
    **/
    bool isCampDestroyed() const { return campDestroyed; }

    /**
     * 功能: 把基地标记为爆毁（绘制时换成 camp_break.png 废墟，重复调用无副作用）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void destroyCamp();

    /**
     * 功能: 基地所在格的中心世界坐标（基地爆毁时把爆炸动画放在这里）
     *       地图里没有基地时回退到地图底部中央
     * 参数: 无
     * 返回: sf::Vector2f 中心坐标
     * 作者: yys
    **/
    sf::Vector2f getCampCenter() const;

    /**
     * 功能: 用给定的地图文本行覆盖当前地图（地图编辑/读取地图文件用）。
     *       地形字符：'.' 空 'W' 砖 'S' 石头 'G' 草 'R' 水 'I' 冰 'C' 基地；
     *       'P' 玩家出生点 / 'E' 敌方出生点只记录坐标，格子本身留空。
     *       第 0 行没有 'E' 时（编辑器保存出来的地图就是这样）敌方出生点
     *       自动兜底为 最左 / 中间 / 最右 三格
     * 参数: rows 地图文本行（不足 ROWS 行 / COLS 列时按空白补齐）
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
     * 返回: std::vector<std::string> ROWS 行 × COLS 列（当前 13 × 19）
     * 作者: yys
    **/
    std::vector<std::string> toLayout() const;

    /**
     * 功能: 设置某格地形（编辑器画图用），越界忽略；砖块会恢复成整块、石头恢复满耐久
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
    std::array<std::array<int, COLS>, ROWS> stoneHp{};          // 石头剩余耐久（仅 Stone 格有意义）
    std::array<std::array<sf::IntRect, COLS>, ROWS> stoneRect{};// 石头剩余部分（素材像素矩形，仅 Stone 格有意义）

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
    sf::Texture campBreakTex;  // 基地被打爆后的废墟图

    sf::Sprite sprite;         // 绘制用（复用）
    bool waterFrame = false;   // 水纹动画帧
    float waterTimer = 0.f;    // 水纹切换计时
    bool campDestroyed = false; // 基地是否已被敌方打爆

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
     * 参数: target 渲染目标; texture 纹理; c 列; r 行; scale 缩放;
     *       tint 染色（用于表现受损状态，默认不染色）
     * 返回: void
     * 作者: yys
    **/
    void drawTile(sf::RenderTarget& target, const sf::Texture& tex, int c, int r,
                  float scale, const sf::Color& tint = sf::Color::White);

    /**
     * 功能: 绘制石头（按受击方向与已挨发数裁剪 stone.png，只画还没被打掉的那部分）
     * 参数: target 渲染目标; c 列; r 行
     * 返回: void
     * 作者: yys
    **/
    void drawStone(sf::RenderTarget& target, int c, int r);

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
    void damageBrick(int c, int r, sf::Vector2f dir, int damage = 1);

    /**
     * 功能: 对指定格石头造成一次伤害：沿子弹来向剥掉一条（4px+2px+2px），
     *       累计 STONE_DURABILITY 发后石头整块碎裂变空地
     * 参数: c 列; r 行; dir 子弹飞行方向（轴对齐）
     * 返回: void
     * 作者: yys
    **/
    void damageStone(int c, int r, sf::Vector2f dir, int damage = 1);
};

#endif //TANK_MAP_H
