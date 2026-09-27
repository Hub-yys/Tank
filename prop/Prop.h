#ifndef TANK_PROP_H
#define TANK_PROP_H

#include <SFML/Graphics.hpp>
#include <array>
#include <vector>

#include "common/GameConfig.h"
#include "map/Map.h"

/**
 * 道具种类：**每次只随机刷出其中一种**
 * 作者: yys
 */
namespace PropKind {
    enum Type {
        FireRate = 0,  // 攻速：射击间隔变短
        MoveSpeed,     // 移速：移动速度变快
        Damage,        // 攻击力：子弹伤害 +1（石头 3 发变 2 发、砖块 2 发变 1 发）
        Health,        // 生命值：立即 +1（不是持续效果，不进 PlayerBuff）
        Count          // 种类总数（随机取模用）
    };

    /**
     * 功能: 道具中文名（拾取提示 / 侧栏用）
     * 参数: t 道具种类
     * 返回: const char* 中文名
     * 作者: yys
    **/
    const char* name(Type t);
}

/**
 * 玩家增益：道具效果**永久保留**（跨关也保留），只有整局结束（阵亡 / 通关）才清空。
 * 生命值道具是即时结算的（直接 +1 血），不在这里累计。
 * 作者: yys
 */
struct PlayerBuff {
    int fireRateLevel = 0;   // 攻速等级（每级缩短一次射击间隔）
    int moveSpeedLevel = 0;  // 移速等级（每级 +50 px/s）
    int damageLevel = 0;     // 攻击力等级（每级子弹伤害 +1）

    void reset() { fireRateLevel = 0; moveSpeedLevel = 0; damageLevel = 0; }

    /**
     * 功能: 当前射击间隔（秒）：每级 -0.05s，下限 0.08s
     *       4 发/秒 → 5 → 6.7 → 10 → 12.5（第 4 级触底，再吃也不会更快）
     * 参数: 无
     * 返回: float 射击间隔（秒）
     * 作者: yys
    **/
    float fireInterval() const;

    /**
     * 功能: 当前移动速度（px/s）：每级 +50，上限 900
     *       上限是安全考虑：一帧最多跨 900×0.05=45px，远小于一格 100px，
     *       再快就有可能在一帧内"跨过"一格，导致碰撞检测漏判穿墙
     * 参数: 无
     * 返回: float 移动速度
     * 作者: yys
    **/
    float moveSpeed() const;

    /**
     * 功能: 当前子弹伤害（每发扣掉的耐久）：基础 1，每级 +1
     * 参数: 无
     * 返回: int 伤害值
     * 作者: yys
    **/
    int bulletDamage() const;

    // —— 封顶等级：到顶之后再买就是用积分打水漂，商店要把这两项标成「已满级」——
    //    数值与 Prop.cpp 的换算常量一一对应：
    //      射击间隔 0.25 → 下限 0.08，每级 -0.05 → 第 4 级触底
    //      移动速度 500 → 上限 900，每级 +50    → 第 8 级封顶
    static constexpr int FIRE_RATE_MAX_LEVEL = 4;
    static constexpr int MOVE_SPEED_MAX_LEVEL = 8;

    /**
     * 功能: 攻速是否已触底（再升级射击间隔也不会变短了）
     * 参数: 无
     * 返回: bool true=已满级
     * 作者: yys
    **/
    bool fireRateMaxed() const { return fireRateLevel >= FIRE_RATE_MAX_LEVEL; }

    /**
     * 功能: 移速是否已封顶（再快一帧位移就可能跨过一整格，会穿墙）
     * 参数: 无
     * 返回: bool true=已满级
     * 作者: yys
    **/
    bool moveSpeedMaxed() const { return moveSpeedLevel >= MOVE_SPEED_MAX_LEVEL; }
};

/**
 * 场上单个道具：只管"自己存不存在、还剩几秒、画在哪"。
 * 刷新节奏和配额由 PropField 管。
 * 作者: yys
 */
class Prop {

public:
    /**
     * 功能: 在指定位置放出一个道具
     * 参数: type 道具种类; center 中心坐标（世界坐标）
     * 返回: void
     * 作者: yys
    **/
    void spawn(PropKind::Type type, const sf::Vector2f& center);

    /**
     * 功能: 推进存在时间；归零后自动消失（是否被拾取不影响这里）
     * 参数: dt 帧间隔（秒）
     * 返回: void
     * 作者: yys
    **/
    void update(float dt);

    /**
     * 功能: 绘制道具；剩余时间不多时闪烁提醒玩家去捡
     * 参数: window 渲染目标
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window) const;

    bool isActive() const { return active_; }
    void clear() { active_ = false; }
    PropKind::Type kind() const { return type_; }
    float remainSeconds() const { return life_; }

    /**
     * 功能: 道具的碰撞矩形（占一格的方形，比贴图略小一点，避免擦边就算捡到）
     * 参数: 无
     * 返回: sf::FloatRect 全局包围盒
     * 作者: yys
    **/
    sf::FloatRect bounds() const;

private:
    bool active_ = false;                 // 场上是否有一个道具
    PropKind::Type type_ = PropKind::FireRate;
    sf::Vector2f center_{0.f, 0.f};
    float life_ = 0.f;                    // 剩余存在时间（秒）

    // 4 种道具的贴图，整局只加载一次（Prop 可能反复构造/销毁，不能每次都读文件）
    static std::array<sf::Texture, PropKind::Count> textures;
    static bool texturesLoaded;

    /**
     * 功能: 首次使用时加载 4 张道具贴图（相对路径优先，回退到项目根目录）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    static void ensureTextures();
};

/**
 * 道具刷新调度：每 30 秒刷一个，**7 秒没被捡走就消失，且刷新次数不减少**；
 * 只有真的被玩家捡到才扣一次本关配额。配额用完本关不再刷。
 * 作者: yys
 */
class PropField {

public:
    /**
     * 功能: 每关开始时重置：清空场上道具、刷新计时归零、配额设为本关上限
     * 参数: quota 本关可刷新的道具总数（第 N 关 = 2N+1）
     * 返回: void
     * 作者: yys
    **/
    void resetForLevel(int quota);

    /**
     * 功能: 推进刷新计时与场上道具的存在时间；到点就在随机空格刷一个
     * 参数: dt 帧间隔（秒）; map 地图（用来挑空格）;
     *       avoid 需要避开的矩形（敌方坦克、玩家坦克等）
     * 返回: void
     * 作者: yys
    **/
    void update(float dt, const Map& map, const std::vector<sf::FloatRect>& avoid);

    /**
     * 功能: 玩家是否捡到了当前道具；捡到则**扣一次配额**并让道具消失
     * 参数: playerBounds 玩家坦克包围盒
     * 返回: int 捡到的道具种类（PropKind::Type），没捡到返回 -1
     * 作者: yys
    **/
    int tryPickUp(const sf::FloatRect& playerBounds);

    void draw(sf::RenderWindow& window) const { prop_.draw(window); }

    int remaining() const { return remaining_; }        // 本关还能刷几个
    bool hasProp() const { return prop_.isActive(); }
    const Prop& current() const { return prop_; }
    float secondsToNextSpawn() const;                   // 距下次刷新还有几秒（侧栏/调试用）

private:
    Prop prop_;
    float timer_ = 0.f;   // 距下次刷新的计时（秒）
    int remaining_ = 0;   // 本关剩余刷新次数（只有被拾取才减）

    /**
     * 功能: 在地图上挑一个空格中心：必须是空地、不是玩家出生格、不是基地格，
     *       且不与 avoid 里任何矩形相交（避免刷在敌人身上，一出现就捡不到）
     * 参数: map 地图; avoid 需要避开的矩形
     * 返回: bool true=挑到了（结果写入 outCenter）
     * 作者: yys
    **/
    static bool pickSpawnCell(const Map& map, const std::vector<sf::FloatRect>& avoid,
                              sf::Vector2f& outCenter);
};

#endif //TANK_PROP_H
