//
// Created by 86176 on 2026/9/17.
//


#ifndef TANK_ELITETANK_H

#define TANK_ELITETANK_H

#include <string>
#include <SFML/Graphics.hpp>

#include "enemyTank/EnemyTank.h"
#include "enemyTank/NormalTank.h"

/**
 * 功能: 精英坦克：外观与普通坦克**完全一致**（复用 e1/e2/e3 同一套像素画，
 *       连贴图文件都不另做），只把精灵整体染成绿色，方便和普通坦克区分。
 *
 *       数值强度也由本类自己决定（见下方的 STAT_SCALE / ATTACK / DEFENSE
 *       和 healthFrom）：血量、移动速度按 (1 + 2/3) 倍放大，射击间隔反过来
 *       除以它（间隔越短射得越密）。关卡只提供"普通坦克的基准值"，
 *       倍率一律是本车型的属性。
 *       本类另外负责两件事：长什么样（绿色）、值多少分（500 分）。
 * 作者: yys
 */
class EliteTank : public EnemyTank {

public:
    // ================== 精英坦克的属性 ==================
    // 精英 = 普通坦克 × (1 + 2/3)：血量 / 速度放大，射击间隔反过来缩小（射得更密）。
    // 这个倍率是"精英这一档"的定义，超级坦克也复用它（再 ×2），所以放在这里。
    // 逐关变强直接复用 NormalTank 的公式，本类只负责套上倍率。
    static constexpr float STAT_SCALE = 1.f + GameConfig::ELITE_STAT_BONUS; // 5/3
    static constexpr int   ATTACK  = 2; // 攻击力（普通 1 → 精英 2）
    static constexpr int   DEFENSE = 1; // 防御力（普通 0 → 精英 1）

    /**
     *功能: 精英坦克的血量换算：至少比普通坦克多 1 点，再按 5/3 向上取整
     *参数: baseHealth 普通坦克的生命值
     *返回: int 精英坦克的生命值
     *作者: yys
    **/
    static int healthFrom(int baseHealth) {
        const int scaled = (baseHealth * 5 + 2) / 3;      // ceil(base × 5/3)
        const int atLeast = baseHealth + 1;               // 至少比普通多 1 点
        return (scaled > atLeast) ? scaled : atLeast;
    }

    /**
     *功能: 第 level 关精英坦克的生命值
     *参数: level 关卡序号（1 起）
     *返回: int 生命值
     *作者: yys
    **/
    static int healthForLevel(int level) { return healthFrom(NormalTank::healthForLevel(level)); }

    /**
     *功能: 第 level 关精英坦克的移动速度（普通 ×5/3）
     *参数: level 关卡序号（1 起）
     *返回: float 速度（像素/秒）
     *作者: yys
    **/
    static float speedForLevel(int level) { return NormalTank::speedForLevel(level) * STAT_SCALE; }

    /**
     *功能: 第 level 关精英坦克的射击间隔下限（普通 ÷5/3，即射速 ×5/3）
     *参数: level 关卡序号（1 起）
     *返回: float 秒
     *作者: yys
    **/
    static float shootMinForLevel(int level) { return NormalTank::shootMinForLevel(level) / STAT_SCALE; }

    /**
     *功能: 第 level 关精英坦克的射击间隔上限
     *参数: level 关卡序号（1 起）
     *返回: float 秒
     *作者: yys
    **/
    static float shootMaxForLevel(int level) { return NormalTank::shootMaxForLevel(level) / STAT_SCALE; }

    /**
     *功能: 初始化精英坦克：贴图与普通坦克同一套（只染色不同），
     *      五项属性 = 普通坦克 ×5/3
     *参数: skin 外观类型（与普通坦克同一套 E1/E2/E3，仅颜色不同）;
     *      position 初始坐标;
     *      level 关卡序号（1 起）
     *返回: 无
     *作者: yys
    **/
    explicit EliteTank(NormalTank::Skin skin = NormalTank::Skin::E1,
                       sf::Vector2f position = sf::Vector2f(500.f, 700.f),
                       int level = 1);
};

#endif //TANK_ELITETANK_H
