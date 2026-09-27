//
// Created by 86176 on 2026/9/17.
//

#include "EliteTank.h"

/**
 * 功能: 精英坦克的染色系数。
 *
 *       素材 e1/e2/e3 是灰白像素画（不透明像素均值约 RGB(159,169,184)），
 *       sf::Sprite::setColor 是**逐分量相乘**：灰白 × 纯绿 = 绿色，
 *       也就是"把白色部分换成绿色"，暗部依旧保持暗，像素画的层次不会丢。
 * 作者: yys
 */
static const sf::Color ELITE_TINT(0, 255, 0);

EliteTank::EliteTank(NormalTank::Skin skin, sf::Vector2f position, int level) {
    // 与普通坦克共用同一套贴图路径（需求：加载的图片与普通坦克一致）
    static const std::string skinPaths[] = {
            "img/enemy/e1_0_0.png",
            "img/enemy/e2_0_0.png",
            "img/enemy/e3_0_0.png"
    };
    const int index = static_cast<int>(skin);
    initTank(skinPaths[index], position); //复用基类的初始化流程（贴图 + 位置 + 缩放 + 朝向）

    // 染成绿色：必须在 initTank 之后 —— initTank 里的 setTexture 会重置精灵状态
    setBaseTint(ELITE_TINT); // 走接口设本色，否则会被 setDimmed 每帧冲成白色

    // —— 精英坦克的五项属性：普通坦克 ×(1+2/3) ——
    // 血量、移动速度放大，射击间隔反过来除以它（间隔越短射得越密）。
    // 逐关变强完全复用 NormalTank 的公式，本类只负责套倍率
    setMaxHealth(healthForLevel(level));
    setMoveSpeed(speedForLevel(level));
    setShootIntervalRange(shootMinForLevel(level), shootMaxForLevel(level));
    setAttack(ATTACK);
    setDefense(DEFENSE);

    // 标记为精英：击杀分值由 EnemyTank::getScoreValue() 按类型返回（500 分）
    setTankKind(TankKind::Elite);
}
