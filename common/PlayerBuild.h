#ifndef TANK_PLAYERBUILD_H
#define TANK_PLAYERBUILD_H

#include <string>
#include "common/GamePaths.h"

/**
 * 功能: 玩家在「积分商店」里买到的东西，跨关保留（整局结束才清）。
 *
 *       与 PlayerBuff 分开存是有意的：
 *         · PlayerBuff   = 局内捡道具捡来的三项等级（攻速 / 移速 / 攻击力），靠运气
 *         · PlayerBuild  = 花钱买的"底子"（额外生命 / 机型），靠积累的积分
 *       两者都在 runCampaign 里存活，一起带过每一关。
 *
 *       注意：生命值不像另外三项那样能塞进 PlayerBuff —— 因为 Tank 是每关新建的
 *       （开局固定 3 血），所以"额外生命"必须是跨关保留的一份数，开局再叠加。
 * 作者: yys
 */
struct PlayerBuild {
    int healthBonus = 0; // 额外生命：每关开局生命 = PLAYER_BASE_HEALTH + 它
    int modelIndex = 0;  // 机型档位（0 = 机型 Ⅰ，最大 MODEL_COUNT - 1）
    // 买机型带来的**全属性等级**累加值：每买一档 +1，机型Ⅴ 那一档 +2。
    // 生命 / 攻击力 / 移速 / 攻速 / 防御力 全都按它加成 ——
    // 落在数值上就是：移速 +50/级、射击间隔 -0.05s/级、子弹伤害 +1/级、
    // 开局生命 +1/级、防御力 +1/级（防御越高，被同一种子弹打掉的血越少）
    int modelStatBonus = 0;

    /**
     * 功能: 技能 Q 是否已解锁 —— 买下**第一台新机型**（机型 Ⅰ → Ⅱ）即解锁。
     *       默认机型 Ⅰ 不带技能，所以第一次买机型既是换模型、也是拿技能
     * 参数: 无
     * 返回: bool true=已解锁（可按 Q 发动）
     * 作者: yys
    **/
    bool skillQUnlocked() const { return modelIndex >= 1; }
    /** 大招 R：机型 Ⅳ 起解锁（全屏轰炸） */
    bool skillRUnlocked() const { return modelIndex >= 3; }
    /** Q 强化：机型 Ⅲ 起，普通坦克定身 5 秒、精英坦克也能被定住 2 秒 */
    bool qEnhanced() const { return modelIndex >= 2; }
    /** 机型 Ⅴ：Q 冷却与 R 冷却都大幅缩短 */
    bool fastCooldown() const { return modelIndex >= 4; }
    /** 机型带来的全属性加成等级（买机型时累加，见 modelStatBonus 的注释） */
    int statBonusLevels() const { return modelStatBonus; }
};

namespace PlayerBuildInfo {

    // 可选机型数量：Ⅰ~Ⅳ 用 p1 套件里现成的 4 种造型，Ⅴ 是另外画的一台重型
    static constexpr int MODEL_COUNT = 5;

    // 机型解锁关卡（**通关到第几关之后**才能买下一档）：Ⅱ=2、Ⅲ=4、Ⅳ=7、Ⅴ=10
    // 索引 = 想买的那一档（0 是初始机型Ⅰ，买不到）—— 必须写在 MODEL_COUNT 之后
    static constexpr int MODEL_UNLOCK_LEVEL[MODEL_COUNT] = {1, 2, 4, 7, 10};

    // 每档机型的单价（索引 = 机型档位；初始机型Ⅰ 买不到，价格写 0）
    // 商店里一架机型一张卡片，各自标价，越高级越贵
    static constexpr int MODEL_PRICE[MODEL_COUNT] = {0, 800, 1300, 1900, 2800};

    /**
     * 功能: 买下某一档机型时，**全属性**各提升多少级
     *       需求：每次买机型全面提升 +1，机型Ⅴ 那一档大幅提升 +2
     * 参数: tier 买下的机型档位（1 ~ MODEL_COUNT-1）
     * 返回: int 等级数
     * 作者: yys
    **/
    inline int modelStatGain(int tier) {
        return (tier >= MODEL_COUNT - 1) ? 2 : 1;
    }

    /** 机型单价（越界回退到第一档的价格，保证不会出现 0 元购） */
    inline int modelPrice(int tier) {
        if (tier < 1 || tier >= MODEL_COUNT) return MODEL_PRICE[1];
        return MODEL_PRICE[tier];
    }

    /**
     * 功能: 机型中文名（商店里显示用）
     * 参数: index 机型档位
     * 返回: const char* 名字（越界时退回第一档的名字）
     * 作者: yys
    **/
    inline const char* modelName(int index) {
        static const char* const NAMES[MODEL_COUNT] = {"机型 I", "机型 II", "机型 III",
                                                      "机型 IV", "机型 V"};
        if (index < 0 || index >= MODEL_COUNT) return NAMES[0];
        return NAMES[index];
    }

    /**
     * 功能: 机型贴图路径。每套机型只用得上 _0_0 那一张
     *       （坦克是"一个精灵靠旋转"实现的，不需要方向帧）
     *       素材规格：**必须 13×13**。玩家碰撞盒 = 精灵包围盒内缩一个
     *       TANK_HITBOX_INSET，换成敌方那种 13×15（缩放后比一格还高）会让玩家在
     *       1 格高的横向通道里被墙卡住 —— 这是实打实的操作回归，别改尺寸。
     * 参数: index 机型档位
     * 返回: std::string 贴图绝对路径
     * 作者: yys
    **/
    inline std::string modelTexturePath(int index) {
        if (index < 0 || index >= MODEL_COUNT) index = 0;
        // Ⅰ~Ⅳ 直接用 p1 套件里的 4 种造型；Ⅴ 是另外画的重型。
        // 这 5 张**尺寸并不一致**（13×13 / 13×16 / 13×15 / 14×15 / 13×16）：
        // 显示上保留原比例（越高级越长越宽，压迫感更强），但碰撞盒由
        // Tank::setModel 固定成 13×13 的缩放尺寸 —— 否则 16 高的贴图会让
        // 玩家在一格高的横向通道里被卡住（这个坑真实发生过）。
        if (index <= 3)
            return GamePaths::resolve("img/player/p1/p1_" + std::to_string(index) + "_0.png");
        return GamePaths::resolve("img/player/m5/m5_0_0.png");
    }

}

#endif //TANK_PLAYERBUILD_H
