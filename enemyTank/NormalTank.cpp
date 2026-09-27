//
// Created by 86176 on 2026/8/28.
//

#include <algorithm>
#include <iostream>

#include "NormalTank.h"


// ===================== 普通坦克的属性：逐关变强的公式 =====================
// 这里就是"普通坦克这一车型"的完整数值定义。精英 / 超级坦克都从它换算出去，
// 关卡（Level::Params）只告诉我们"第几关"，不参与具体数字。

int NormalTank::healthForLevel(int level) {
    if (level < 1) level = 1;
    // 第 1~3 关 1 血、4~6 关 2 血、7~9 关 3 血……（玩家一发子弹扣 1 点）
    return BASE_HEALTH + (level - 1) / LEVELS_PER_EXTRA_HEALTH;
}

float NormalTank::speedForLevel(int level) {
    if (level < 1) level = 1;
    // 每关 +30，封顶 SPEED_CAP（玩家是 500，敌方留一点余量，否则玩家永远甩不掉）
    return std::min(SPEED_CAP, BASE_SPEED + static_cast<float>(level - 1) * SPEED_STEP);
}

float NormalTank::shootMinForLevel(int level) {
    if (level < 1) level = 1;
    // 每关 -0.1 秒（射得更密），到 SHOOT_FLOOR 就不再快了 —— 再密玩家没法躲
    return std::max(SHOOT_FLOOR, BASE_SHOOT_MIN - static_cast<float>(level - 1) * SHOOT_STEP);
}

float NormalTank::shootMaxForLevel(int level) {
    // 保持基准值里"下限 : 上限"的比例，开火节奏的抖动幅度不随关卡变
    return shootMinForLevel(level) * (BASE_SHOOT_MAX / BASE_SHOOT_MIN);
}

NormalTank::NormalTank(Skin skin, sf::Vector2f position, int level) {
    // 三种外观各自对应的贴图，属性完全一致，只有图片不同
    static const std::string skinPaths[] = {
            "img/enemy/e1_0_0.png",
            "img/enemy/e2_0_0.png",
            "img/enemy/e3_0_0.png"
    };
    int index = static_cast<int>(skin);
    initTank(skinPaths[index], position); //复用基类的初始化流程（贴图 + 位置 + 缩放 + 朝向）

    // —— 普通坦克的五项属性（全部由本类自己按关卡算）——
    // 精英 / 超级坦克的倍率换算在各自的类里，见 EliteTank.cpp / SuperTank.cpp
    setMaxHealth(healthForLevel(level));
    setMoveSpeed(speedForLevel(level));
    setShootIntervalRange(shootMinForLevel(level), shootMaxForLevel(level));
    setAttack(BASE_ATTACK);
    setDefense(BASE_DEFENSE);
    setTankKind(TankKind::Normal); // 击杀分值由 EnemyTank::getScoreValue() 按类型返回（100 分）
}
