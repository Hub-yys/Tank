#ifndef TANK_ENEMY_H
#define TANK_ENEMY_H
#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

#include "common/GameConfig.h"

// 前向声明：敌方 AI 要用地图做寻路与视线判定。
// 这里只持有 Map 的指针，所以不必包含 map/Map.h（避免头文件互相牵扯）
class Map;

class EnemyTank {

public:
    // —— 敌方坦克类型（决定击杀得分）——
    //    普通坦克 100 分 / 精英坦克 500 分 / 首领坦克 800 分（见 getScoreValue）
    //    普通坦克（NormalTank）与精英坦克（EliteTank）都已接入：
    //    精英坦克复用普通坦克的同一套贴图、只是染成绿色，刷新规则见 main.cpp
    enum class TankKind { Normal, Elite, Super, Boss };


    /**
     * 功能: 敌方坦克的**共享情报** —— 同一关的全部敌人共用同一份（由 main.cpp 持有）。
     *       任何一辆坦克看到了玩家、或者摸到了玩家基地，都会写进这里，
     *       其余坦克下一帧就能读到 —— 这就是需求里的
     *       「其中一个找到了，就会通知所有在场的坦克」。
     * 作者: yys
    **/
    struct EnemyIntel {
        bool campLocated = false;             // 是否已经有坦克发现了玩家基地
        sf::Vector2f campPos{0.f, 0.f};       // 基地位置（发现之后全体共享）

        // 玩家最后已知位置：任何一辆坦克看见玩家都写到这里，全队共享。
        // 追击冲的是这个位置，而不是玩家的实时坐标 —— 否则敌人就成了
        // 贴着玩家身后同步移动的尾巴
        sf::Vector2f lastSeenPlayerPos{0.f, 0.f};
        float playerMemory = 0.f;             // 这条情报还剩多少秒有效（0 = 忘了）

        // 情报时效每帧递减一次。必须在坦克循环之外调用，
        // 放进循环里会被 N 辆车各扣一遍
        void tickPlayerMemory(float dt) {
            if (playerMemory > dt) playerMemory -= dt;
            else playerMemory = 0.f;
        }

        // 换关时清空：上一关的情报不能带到下一关
        void reset() { *this = EnemyIntel{}; }
    };

    /**
     * 功能: 每帧交给 AI 的战场信息（由 main.cpp 的 runGame 组装好传进来）
     * 作者: yys
    **/
    struct AIContext {
        sf::Vector2f playerPos{0.f, 0.f}; // 玩家当前位置
        bool playerAlive = true;          // 玩家是否还活着
        sf::Vector2f campPos{0.f, 0.f};   // 玩家基地位置
        bool campAlive = true;            // 基地是否还在（被打爆后不再去攻）
        const Map* map = nullptr;         // 地图（视线判定）；为空则退回旧的随机游走
        EnemyIntel* intel = nullptr;      // 全场共享的情报
    };

// 改为 protected：子类（NormalTank 等）需要访问精灵、纹理、位置才能换贴图
protected:
    sf::Sprite enemyTankSprite; //敌方坦克精灵
    sf::Texture enemyTankTexture; //坦克纹理
    float enemyTankSpeed = 500.f; //坦克移动速度（关卡难度 × 车型倍率，在子类构造函数里设定）
    float baseSpeed = 500.f;      //本车的**基础**速度：被技能减速后按它恢复（见 refreshSlowSpeed）
    sf::Vector2f enemyTankPosition = {500.f,700.f}; //坦克的初始位置
    sf::Vector2f enemyTankDirection; //坦克的方向向量
    bool state = false; //敌方坦克的状态 false:死亡 true:存活
    const float scale = 10.f * GameConfig::ART_SCALE; //放大倍数（随格子尺寸同步缩小）
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸
    float moveTimer = 0.f;    //换方向计时器（随机游走 AI）
    sf::Vector2f enemyVelocity = {0.f, 0.f}; //当前速度向量。冰面上它是"惯性"：
                                             //换方向的指令下达后，坦克还会朝旧方向滑一段
    float shootTimer = 2.f;   //攻击频率（距离下一次开火还有多少秒）
    float shootIntervalMin = 1.5f; //开火间隔下限（秒，关卡难度可调）
    float shootIntervalMax = 3.5f; //开火间隔上限（秒，关卡难度可调）
    int health = 3; //生命值
    int defense = 0;   // 防御力：受伤 = 攻击 - 防御（最低掉 1，见 GameConfig::MIN_DAMAGE）
    int attack = 1;    // 攻击力：打玩家时按「攻击 - 玩家防御」结算
    float frozenTime = 0.f; //被技能 Q 定身的剩余秒数（0 = 正常）
    sf::Color baseTint = sf::Color::White; // 这辆坦克的本色（精英绿 / 超级红）
    float slowTime = 0.f;   //被技能 Q 减速的剩余秒数（0 = 正常）
    TankKind kind = TankKind::Normal; //坦克类型（默认普通，决定击杀得分）

    // —— 敌方坦克的战斗 AI 状态 ——
    //    **移动是随机游走**（见 update 里的 moveTimer，和最早的版本一致），
    //    AI 只负责"打谁、要不要挪窝"：
    //      ① 能打中（炮口对上 + 射程内 + 视线通畅）→ 停下来开火；
    //      ② 打不中但看得见玩家 / 正在反击 → 朝**最后已知位置**追过去
    //         （只按主轴向走，不寻路；行进方向一旦定下就坚持 ENEMY_CHASE_COMMIT_TIME 秒）；
    //      ③ 以上都不成立 → 随机游走。
    //    车头和炮口是**同一个方向**（enemyTankDirection）：停下开火时它对着目标，
    //    追击时它就是行进方向，随机游走时它跟着走 —— 所以不会出现"车身横着漂"。
    sf::Vector2f aiTargetPos{0.f, 0.f};   // 当前目标世界坐标
    bool aiHasTarget = false;             // 本帧有没有目标
    bool aiSeesPlayer = false;            // 本帧自己是否看得见玩家（由 refreshIntel 写）
    bool aiChaseWhenBlocked = false;      // 打不中时要不要追过去（玩家/攻击者要追；基地是死物，不追）
    float retaliateTimer = 0.f;           // 反击剩余时间（秒，>0 = 正在反击）
    sf::Vector2f retaliatePos{0.f, 0.f};  // 攻击者位置（反击期间死盯这里）
    float aiChaseCooldown = 0.f;          // 撞墙后的"冷静期"（秒）：这段时间先随机游走，
                                          // 免得一直顶着墙朝目标推
    float aiChaseCommit = 0.f;            // 本次追击方向的"承诺期"剩余秒数：
                                          // 这段时间内不改行进方向（见 ENEMY_CHASE_COMMIT_TIME）
    bool aiAiming = false;                // 本帧能不能开火（= 能打中）

    /**
     *功能: 用指定贴图与初始位置初始化坦克（供子类调用）
     *参数: texturePath 贴图路径; position 初始坐标
     *返回: void
     *作者: yys
    **/
    void initTank(const std::string& texturePath, sf::Vector2f position);

    /**
     *功能: 尝试加载贴图，相对路径失败时自动回退到项目根目录再试一次
     *参数: path 贴图路径
     *返回: bool 是否加载成功
     *作者: yys
    **/
    bool loadTextureWithFallback(const std::string& path);

public:
    /**
     *功能: 初始化敌方坦克（默认贴图 e1、默认初始位置），并置为存活状态
     *参数: 无
     *返回: 无
     *作者: yys
    **/
    explicit EnemyTank();

    /**
     *功能: 析构函数（多态基类必须有虚析构，否则通过基类指针删除子类会未定义行为）
     *参数: 无
     *返回: 无
     *作者: yys
    **/
    virtual ~EnemyTank() = default;

    /**
     *功能: 敌方坦克的一帧：
     *      ① 打得中（射程内 + 视线通畅 + 主轴向偏差够小）→ 停下开火，车头逐帧对准目标；
     *      ② 打不中但目标会跑（玩家 / 刚打过自己的攻击者）→ 朝**最后已知位置**追，
     *         行进方向定下后坚持 ENEMY_CHASE_COMMIT_TIME 秒才允许改（逐帧转向就变成了
     *         跟随玩家），只按主轴向走、不寻路；
     *      ③ 其余情况（没目标 / 目标是死物基地 / 撞墙冷静期）→ 随机游走；
     *      ④ 被玩家打中 → 立刻把车头转过去并进入反击状态（见 onHitBy）。
     *      车头和炮口是同一个方向向量，所以不会出现"车身横着漂"。
     *      能不能开火看 isAimingTarget()，子弹沿 getTankDirection() 飞。
     *参数: window 窗口（用于钳制边界）; dateTime 帧间隔（秒）;
     *      onIce 是否站在冰面上（冰面上换方向后会带惯性漂一段，见 GameConfig::ICE_RESPONSE）;
     *      ai 战场信息（玩家/基地位置 + 地图 + 全场共享情报）
     *返回: void
     *作者: yys
    **/
    void update(sf::RenderWindow& window, float dateTime, bool onIce, const AIContext& ai);

    /**
     *功能: 被玩家打中时调用：立刻把炮口转向攻击者并进入反击状态，
     *      同时把开火计时清零 —— 下一帧就能还击（需求：被攻击后立马反击）
     *参数: attackerPos 攻击者（玩家）的位置
     *返回: void
     *作者: yys
    **/
    void onHitBy(sf::Vector2f attackerPos);

    /**
     *功能: 本帧是否已经瞄准了目标（主轴向对准 + 射程内 + 视线不被地形挡住，
     *      或挡住的是近处砖墙、可以打碎开路）。main.cpp 只在它为 true 时才开火，
     *      子弹方向就是当前炮口朝向（getTankDirection）
     *参数: 无
     *返回: bool true=可以开火
     *作者: yys
    **/
    bool isAimingTarget() const { return aiAiming; }

    /**
     *功能: 通知 AI「本帧撞墙了」：进入一段冷静期，这段时间先随机游走，
     *      别继续顶着墙朝目标推
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void notifyBlocked();

    /**
     *功能: 开火节奏计时：按攻击间隔计时，倒计时到 0 时重置计时并返回 true。
     *      **倒计时每帧都走**（不管这一帧想不想开火）；只有 willingToFire 为真
     *      时才真正"打出去"并重置间隔。这样冷却不会被"没对准"卡住 ——
     *      一旦对准就能立刻开火，而不是从零开始重新等一个射击间隔
     *参数: dateTime 帧间隔（秒）;
     *      willingToFire 这一帧是否愿意开火（由 isAimingTarget() 决定）
     *返回: bool 本帧是否应该发射一颗子弹
     *作者: yys
    **/
    bool shouldShoot(float dateTime, bool willingToFire = true);

    /**
     *功能: 把敌方坦克绘制到窗口（已死亡的不绘制）
     *参数: window 目标窗口
     *返回: void
     *作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     *功能: 防止敌方坦克越过窗口边框（场地边界），越界时钳制回边框内沿
     *参数: window 窗口
     *返回: void
     *作者: yys
    **/
    void preOverBorder(sf::RenderWindow& window);

    /**
     *功能: 获取敌方坦克当前的方向向量（车头朝向 = 行进方向 = 开火方向）
     *参数: 无
     *返回: sf::Vector2f 方向向量
     *作者: yys
    **/
    sf::Vector2f getTankDirection();

    /**
     *功能: 获取敌方坦克当前的位置坐标
     *参数: 无
     *返回: sf::Vector2f 位置坐标
     *作者: yys
    **/
    sf::Vector2f getTankPositon();

    /**
     *功能: 获取敌方坦克的精灵（碰撞检测时用其包围盒）
     *参数: 无
     *返回: sf::Sprite 敌方坦克精灵的副本
     *作者: yys
    **/
    sf::Sprite getEnemyTankSprite();

    /**
     *功能: 敌方坦克的**碰撞盒**（一格见方，随格子尺寸缩放）。
     *      注意它不等于精灵包围盒：敌方素材 13×15 比一格高，拿精灵包围盒去
     *      判撞墙会"压"到上下相邻两行，坦克在单行通道里会被误判成撞墙走不动。
     *      撞墙判定请用这个，子弹命中判定仍用 getEnemyTankSprite()（按外观更合理）
     *参数: 无
     *返回: sf::FloatRect 碰撞盒
     *作者: yys
    **/
    sf::FloatRect getTankBounds() const;

    /**
     *功能: 销毁敌方坦克（状态置为死亡，死亡后不再移动/射击/绘制）
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void destroy();

    /**
     *功能: 直接设置敌方坦克的位置（碰撞回退/指定出生点时用，与精灵同步）
     *参数: newPos 新的位置坐标
     *返回: void
     *作者: yys
    **/
    void setTankPosition(sf::Vector2f newPos);

    /**
     *功能: 获取敌方坦克的存活状态
     *参数: 无
     *返回: bool true:存活 false:死亡
     *作者: yys
    **/
    bool getEnemyTankState();

    /** 技能 Q：定身 / 减速。只对发动瞬间在场的敌人调用，之后刷出的不设置 */
    void freeze(float seconds) { frozenTime = seconds; }
    void chill(float seconds) { slowTime = seconds; }
    void tickSkill(float dt);                 // 每帧递减（定身的也要递减，否则永远定住）
    bool isFrozen() const { return frozenTime > 0.f; }
    bool isSlowed() const { return slowTime > 0.f; }
    void setDimmed(bool on);                  // 视觉：被技能影响时把坦克本身压暗
    /**
     *功能: 设定这辆坦克的**本色**（精英=绿、超级=红）。
     *      必须走这里，而不是直接 sprite.setColor ——
     *      setDimmed 每帧都会重设颜色，直接设会被它冲掉，
     *      红/绿染色在屏幕上根本不会出现（这个 bug 真实存在过）
     *参数: c 本色（默认白色）
     *返回: void
     *作者: yys
    **/
    void setBaseTint(sf::Color c);

    /**
     *功能: 随机选一个方向（上/下/左/右）并旋转坦克朝向
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void setRandomDirection();

    /**
     *功能: 获取敌方坦克当前生命值
     *参数: 无
     *返回: int 剩余生命值
     *作者: yys
    **/
    int getHealth();

    /**
     *功能: 设置防御力（受伤 = 攻击 - 防御）
     *参数: def 防御力
     *返回: void
     *作者: yys
    **/
    void setDefense(int def);

    /**
     *功能: 获取防御力
     *参数: 无
     *返回: int 防御力
     *作者: yys
    **/
    int getDefense() const;

    /**
     *功能: 设置攻击力
     *参数: atk 攻击力
     *返回: void
     *作者: yys
    **/
    void setAttack(int atk);

    /**
     *功能: 获取攻击力
     *参数: 无
     *返回: int 攻击力
     *作者: yys
    **/
    int getAttack() const;

    /**
     *功能: 按「攻击 - 防御」算出这一击实际该扣多少血（最低 1）
     *参数: atk 来袭方的攻击力
     *返回: int 实际伤害
     *作者: yys
    **/
    int damageFrom(int atk) const;

    /**
     *功能: 扣除生命值，生命值扣到 0 时销毁坦克
     *参数: reduce 本次扣除的生命值
     *返回: void
     *作者: yys
    **/
    void setHealth(int reduce);

    /**
     *功能: 获取移动速度
     *参数: 无
     *返回: float 速度（像素/秒）
     *作者: yys
    **/
    float getMoveSpeed() const { return enemyTankSpeed; }

    /**
     *功能: 获取射击间隔区间下限（秒）
     *参数: 无
     *返回: float 下限
     *作者: yys
    **/
    float getShootIntervalMin() const { return shootIntervalMin; }

    /**
     *功能: 获取射击间隔区间上限（秒）
     *参数: 无
     *返回: float 上限
     *作者: yys
    **/
    float getShootIntervalMax() const { return shootIntervalMax; }

    /**
     *功能: 设置**基础**移动速度（各车型的构造函数调用：关卡难度 × 车型倍率）。
     *      会一并记下 baseSpeed，之后被技能减速 / 恢复都以它为准
     *参数: speed 速度（像素/秒）
     *返回: void
     *作者: yys
    **/
    void setMoveSpeed(float speed);

    /**
     *功能: 按"是否正被技能 Q 减速"刷新移动速度：被减速时降到
     *      GameConfig::SKILL_Q_ELITE_SLOW 倍，否则恢复成本车自己的基础速度。
     *      基础速度由 setMoveSpeed() 记下 —— 这样 main.cpp 不必知道
     *      精英 / 超级坦克的速度究竟是多少（那是各车型自己的属性）
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void refreshSlowSpeed();

    /**
     *功能: 设置生命值上限（关卡难度用：越靠后的关卡敌人越抗打）
     *参数: hp 生命值（玩家每发子弹扣 1，所以 hp 就是"要打几枪"）
     *返回: void
     *作者: yys
    **/
    void setMaxHealth(int hp);

    /**
     *功能: 设置射击间隔区间（关卡难度用：越靠后的关卡射得越密）
     *      shouldShoot 每次开火后在 [minSeconds, maxSeconds] 里随机取下一个间隔，
     *      所以传区间而不是定值，敌人的开火节奏不会像节拍器一样死板
     *参数: minSeconds 最短间隔（秒）; maxSeconds 最长间隔（秒）
     *返回: void
     *作者: yys
    **/
    void setShootIntervalRange(float minSeconds, float maxSeconds);

    /**
     *功能: 设置敌方坦克类型（普通/精英/首领，决定击杀得分）
     *参数: k 坦克类型
     *返回: void
     *作者: yys
    **/
    void setTankKind(TankKind k);

    /**
     *功能: 获取敌方坦克类型
     *参数: 无
     *返回: TankKind 坦克类型
     *作者: yys
    **/
    TankKind getTankKind() const;

    /**
     *功能: 击杀得分表：普通坦克 100 分，精英坦克 500 分，首领坦克 800 分
     *参数: 无
     *返回: int 击毁这只坦克应加的分数
     *作者: yys
    **/
    int getScoreValue() const;

    /**
     *功能: 按偏移量推开敌方坦克（碰撞分离用，推开后仍会钳制在窗口边框内）
     *参数: offset 位移偏移量; window 窗口（推开后需钳制边界）
     *返回: void
     *作者: yys
    **/
    void pushBy(sf::Vector2f offset, sf::RenderWindow& window);

    /**
     *功能: 解决敌方坦克之间的重叠，两两检测包围盒后沿重叠最小的轴互相推开
     *参数: tanks 敌方坦克容器; window 窗口（推开后需钳制边界）
     *返回: void
     *作者: yys
    **/
    static void resolveOverlap(std::vector<std::unique_ptr<EnemyTank>>& tanks, sf::RenderWindow& window);

    /**
     *功能: 解决敌方坦克与玩家坦克的重叠。玩家视为固定障碍物，只把敌方坦克
     *      沿重叠最小的轴推出玩家包围盒，并让其换方向，避免一直顶着玩家
     *参数: tanks 敌方坦克容器; playerBounds 玩家坦克的包围盒; window 窗口（推开后需钳制边界）
     *返回: void
     *作者: yys
    **/
    static void resolvePlayerOverlap(std::vector<std::unique_ptr<EnemyTank>>& tanks,
                                     const sf::FloatRect& playerBounds, sf::RenderWindow& window);

private:
    /**
     *功能: 刷新全场共享情报（EnemyIntel）：
     *      ① 看得见玩家 → 记下玩家最后已知位置并续期；
     *      ② 还没人发现基地、而自己已经逼近基地（或有通视）→ 把基地位置广播给全场；
     *      ③ 每帧递减「玩家最后已知位置」的有效期
     *参数: ai 战场信息
     *返回: void
     *作者: yys
    **/
    void refreshIntel(const AIContext& ai);

    /**
     *功能: 按优先级挑本帧要打的目标：
     *      反击中（刚挨打）> 视野里看得见的玩家 > 全队记忆里的玩家最后位置
     *      > 已被（自己或队友）发现的基地 > 没有目标
     *      同时决定"打不中时要不要追过去"：玩家 / 攻击者会跑，所以要追；
     *      基地是死物，打不中就继续随机游走
     *参数: ai 战场信息
     *返回: void
     *作者: yys
    **/
    void chooseTarget(const AIContext& ai);

    /**
     *功能: 判断目标是不是"够得着"：在射程内 + 视线通畅。
     *      视线被**近处砖墙**挡住时也算够得着（打碎它开路）——
     *      地图上的基地常常被一圈砖墙包住，不打穿就永远够不着。
     *      这一条用来决定"炮口要不要转过去"，不含横向偏差要求
     *参数: map 地图; target 目标世界坐标; ignoreRange 是否忽略射程限制（反击时用）
     *返回: bool true=够得着
     *作者: yys
    **/
    bool inFiringLine(const Map& map, const sf::Vector2f& target, bool ignoreRange) const;

    /**
     *功能: 判断现在开火能不能打中：在 inFiringLine 的基础上，还要求主轴向的
     *      垂直偏差够小（子弹是从车体中心沿轴向直着飞出去的，偏差太大就是空枪）
     *参数: map 地图; target 目标世界坐标; ignoreRange 是否忽略射程限制（反击时用）
     *返回: bool true=这一枪能打中
     *作者: yys
    **/
    bool canFireAt(const Map& map, const sf::Vector2f& target, bool ignoreRange) const;

    /**
     *功能: 把**车头**转向某点（吸附到上/下/左/右四个方向并同步精灵旋转）。
     *      车头和炮口是同一个方向，所以这一步同时也决定了行进方向
     *参数: p 目标世界坐标
     *返回: void
     *作者: yys
    **/
    void faceTowards(sf::Vector2f p);
};


#endif //TANK_ENEMY_H
