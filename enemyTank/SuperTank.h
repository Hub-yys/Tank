#ifndef TANK_SUPERTANK_H
#define TANK_SUPERTANK_H

#include <SFML/Graphics.hpp>

#include "EnemyTank.h"
#include "enemyTank/EliteTank.h" // 复用"精英这一档"的数值换算（超级 = 精英 × 2）

/**
 * 功能: 超级坦克 —— 精英坦克的全面强化版
 *
 *       数值由本类自己决定（见构造函数）：在**精英的换算结果**之上，
 *       血量 / 攻击力 / 防御力再 × GameConfig::SUPER_STAT_MULT（2 倍），
 *       射击间隔再 ÷2（射得更密）。速度**不翻倍** —— 精英已经很快，
 *       再翻倍会远超玩家上限，游戏没法玩。
 *       外观：换用 img/enemy/e4_* 这套更大的模型，并整体染成红色
 *       分值：击毁 1000 分（精英 500 的 2 倍）
 *
 *       与 EliteTank 一样：贴图和染色必须在 initTank **之后** 设置，
 *       因为 initTank 里的 setTexture 会重置精灵状态。
 * 作者: yys
 */
class SuperTank : public EnemyTank {
public:
    // ================== 超级坦克的属性 ==================
    // 超级 = 精英 × GameConfig::SUPER_STAT_MULT（2 倍）：
    //   血量 / 攻击力 / 防御力翻倍，射击间隔再 ÷2（射速再 ×2）。
    //   速度**不翻倍** —— 精英已经很快，再翻倍会远超玩家上限，游戏没法玩。
    static constexpr int M = GameConfig::SUPER_STAT_MULT;
    static constexpr int ATTACK  = EliteTank::ATTACK  * M; // 2 → 4
    static constexpr int DEFENSE = EliteTank::DEFENSE * M; // 1 → 2

    /**
     *功能: 第 level 关超级坦克的生命值（精英 ×2）
     *参数: level 关卡序号（1 起）
     *返回: int 生命值
     *作者: yys
    **/
    static int healthForLevel(int level) { return EliteTank::healthForLevel(level) * M; }

    /**
     *功能: 第 level 关超级坦克的移动速度（与精英相同，**不翻倍**）
     *参数: level 关卡序号（1 起）
     *返回: float 速度（像素/秒）
     *作者: yys
    **/
    static float speedForLevel(int level) { return EliteTank::speedForLevel(level); }

    /**
     *功能: 第 level 关超级坦克的射击间隔下限（精英 ÷2，即射速再 ×2）
     *参数: level 关卡序号（1 起）
     *返回: float 秒
     *作者: yys
    **/
    static float shootMinForLevel(int level) { return EliteTank::shootMinForLevel(level) / M; }

    /**
     *功能: 第 level 关超级坦克的射击间隔上限
     *参数: level 关卡序号（1 起）
     *返回: float 秒
     *作者: yys
    **/
    static float shootMaxForLevel(int level) { return EliteTank::shootMaxForLevel(level) / M; }

    /**
     *功能: 构造一台超级坦克（固定用 e4 这套模型，不再随机皮肤）
     *      五项属性 = 精英坦克 ×2
     *参数: position 出生位置（逻辑坐标）;
     *      level 关卡序号（1 起）
     *返回: 无
     *作者: yys
    **/
    explicit SuperTank(sf::Vector2f position = sf::Vector2f(500.f, 700.f),
                       int level = 1);
};

#endif //TANK_SUPERTANK_H
