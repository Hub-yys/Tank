//
// Created on 2026/9/18：超级坦克（精英的 2 倍属性 / 红色 / e4 大模型）
//

#include "SuperTank.h"

/**
 * 功能: 超级坦克的染色系数。
 *       与精英同理：素材是灰白像素画，setColor 是逐分量相乘，
 *       灰白 × 纯红 = 红色，暗部仍是暗的，像素画的层次不会丢。
 * 作者: yys
 */
static const sf::Color SUPER_TINT(255, 40, 40);

SuperTank::SuperTank(sf::Vector2f position, int level) {
    // e4 是四套敌方模型里最大的一套（185 个不透明像素 vs e1 的 135），
    // 正好用来当"超级坦克"的升级模型
    initTank("img/enemy/e4_0_0.png", position);
    setBaseTint(SUPER_TINT); // 走接口设本色，否则会被 setDimmed 每帧冲成白色

    // —— 超级坦克的五项属性：在**精英的属性**上再 ×2 ——
    // 精英那一档的换算（普通 ×5/3）复用 EliteTank 的静态函数，
    // 本类只负责"再翻一倍"这一层关系
    setMaxHealth(healthForLevel(level));                         // 血 ×2
    setMoveSpeed(speedForLevel(level));                          // 速度与精英相同，**不翻倍**
    setShootIntervalRange(shootMinForLevel(level),               // 间隔再 ÷2 = 射速 ×2
                          shootMaxForLevel(level));
    setAttack(ATTACK);   // 精英攻 2 → 超级 4
    setDefense(DEFENSE); // 精英防 1 → 超级 2

    setTankKind(TankKind::Super);
}
