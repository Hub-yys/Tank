//
// Created by 86176 on 2026/8/28.
//

#ifndef NORMALTANK_H
#define NORMALTANK_H
#include "EnemyTank.h"


// 普通坦克：三种外观（e1/e2/e3），属性完全一致（速度、血量与基类相同）
// 注意是 public 继承 —— class 默认 private 继承，那样基类成员对外全部不可见
//
// ★ 本类是三类敌方坦克的**属性基准**：下面这些常量就是"普通坦克"的完整属性定义，
//   精英坦克（×5/3）和超级坦克（×2）都是从它换算出去的。
//   关卡信息（Level::Params）只提供"第几关"，数值一律由车型自己算 —— 见 statsForLevel()。
class NormalTank : public EnemyTank {

public:
    enum class Skin { E1, E2, E3 }; //三种外观，仅贴图不同

    // ================== 普通坦克的属性（第 1 关的基准值）==================
    static constexpr int   BASE_HEALTH    = 2;     // 生命值：1 血 —— 玩家一发子弹就能打爆
    static constexpr int   BASE_ATTACK    = 1;     // 攻击力（与玩家机型Ⅰ一致）
    static constexpr int   BASE_DEFENSE   = 1;     // 防御力
    static constexpr float BASE_SPEED     = 300.f; // 移动速度（像素/秒）
    static constexpr float BASE_SHOOT_MIN = 2.8f;  // 攻击速度：射击间隔下限（秒，越小射得越快）
    static constexpr float BASE_SHOOT_MAX = 4.8f;  // 攻击速度：射击间隔上限（秒）

    // ================== 逐关变强（第 N 关 = 基准值 + 下面这套步进）==================
    // 每关只往前推一小步，免得第 2 关就卡死
    static constexpr int   LEVELS_PER_EXTRA_HEALTH = 3;    // 每 3 关生命 +1
    static constexpr float SPEED_STEP    = 30.f;           // 每关移速 +30（玩家是 500，所以我们封顶 480）
    static constexpr float SPEED_CAP     = 480.f;          // 移速上限
    static constexpr float SHOOT_STEP    = 0.1f;           // 每关射击间隔 -0.1 秒（射得更密）
    static constexpr float SHOOT_FLOOR   = 1.4f;           // 射击间隔下限（再快就没法躲了）

    /**
     *功能: 第 level 关普通坦克的生命值
     *参数: level 关卡序号（1 起）
     *返回: int 生命值（第 1 关 = 1）
     *作者: yys
    **/
    static int healthForLevel(int level);

    /**
     *功能: 第 level 关普通坦克的移动速度
     *参数: level 关卡序号（1 起）
     *返回: float 速度（像素/秒）
     *作者: yys
    **/
    static float speedForLevel(int level);

    /**
     *功能: 第 level 关普通坦克的射击间隔下限（攻击速度）
     *参数: level 关卡序号（1 起）
     *返回: float 秒
     *作者: yys
    **/
    static float shootMinForLevel(int level);

    /**
     *功能: 第 level 关普通坦克的射击间隔上限（攻击速度）
     *      固定保持基准值里 min:max 的比例，开火节奏的"抖动幅度"不随关卡变
     *参数: level 关卡序号（1 起）
     *返回: float 秒
     *作者: yys
    **/
    static float shootMaxForLevel(int level);

    /**
     *功能: 初始化普通坦克：贴图按 skin 选，五项属性全部按关卡序号自己算出来
     *参数: skin 外观类型 E1/E2/E3;
     *      position 初始坐标;
     *      level 关卡序号（1 起，决定这辆车被强化到什么程度）
     *返回: 无
     *作者: yys
    **/
    explicit NormalTank(Skin skin = Skin::E1,
                        sf::Vector2f position = sf::Vector2f(500.f, 700.f),
                        int level = 1);


};



#endif //NORMALTANK_H
