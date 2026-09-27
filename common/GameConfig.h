#ifndef COMMON_GAMECONFIG_H
#define COMMON_GAMECONFIG_H

/**
 * 功能: 游戏全局配置常量（地图尺寸、场地/边框、右侧信息栏、窗口尺寸）
 * 参数: 无
 * 返回: 无
 * 作者: yys
 */
namespace GameConfig {

    // —— 地图尺寸与格子边长（像素）——
    // 19 列 × 13 行，每格 100px（坦克、子弹、瓦片都按一格 100px 绘制）
    // 注意：Map 类的 COLS/ROWS/TILE_SIZE 直接引用这里，两边不会写歪
    static constexpr int MAP_COLS = 19;
    static constexpr int MAP_ROWS = 13;
    static constexpr float MAP_TILE_SIZE = 100.f;

    // —— 全项目统一的"同步缩小"系数 ——
    // 原来是 15×10 地图、每格 130px。现在改成 19×13、每格 100px：
    // 场地的像素尺寸几乎没变（1920×1320 vs 1970×1320），但格子更多、装得下
    // 更丰富的地形，同时每个元素都缩小到原来的 100/130 ≈ 76.9%。
    // **所有精灵的缩放都要乘它**（坦克 / 子弹 / 爆炸 / 瓦片 / 道具），
    // 否则会出现"格子变小了、坦克还是原来那么大"的错位。
    // 移动速度（px/s）**不乘**它：场地像素尺寸没变，不乘才能保持原来的
    // 过场时间与关卡节奏（敌人速度、刷新间隔、射击间隔都还是原来的手感）。
    static constexpr float REFERENCE_TILE_SIZE = 130.f; // 调整前的一格边长
    static constexpr float ART_SCALE = MAP_TILE_SIZE / REFERENCE_TILE_SIZE; // 100/130 ≈ 0.769

    // 坦克碰撞盒在精灵包围盒基础上**内缩**的像素数（贴墙判定用）。
    // 它必须跟着元素一起缩，否则格子变小后内缩量相对变大，坦克会更容易卡住
    static constexpr float TANK_HITBOX_INSET = 6.f * ART_SCALE;

    // 黄色边框厚度（像素）：坦克/子弹的边界钳制都以边框内沿为准
    // （main.cpp 的场地边框、Tank/EnemyTank 的越界钳制、Bullet 的销毁边界都用它）
    static constexpr float BORDER_THICKNESS = 10.f;

    // —— 游戏场地（地图 + 四周边框）——
    // 地图原点正好落在边框内沿，最外圈格子的中心与坦克边界钳制位置
    // 精确对齐（10+65=75），否则贴边那一列/行会因偏移 10px 而卡住走不动
    static constexpr float FIELD_WIDTH =
            static_cast<float>(MAP_COLS) * MAP_TILE_SIZE + 2.f * BORDER_THICKNESS;  // 1920
    static constexpr float FIELD_HEIGHT =
            static_cast<float>(MAP_ROWS) * MAP_TILE_SIZE + 2.f * BORDER_THICKNESS;  // 1320

    // —— 右侧信息栏（显示敌方坦克剩余数量 / 玩家生命值 / 玩家积分）——
    // 信息栏贴在场地右边框外侧，坦克和子弹都进不去（边界钳制只认场地范围）
    static constexpr float SIDEBAR_WIDTH = 330.f;
    static constexpr float SIDEBAR_X = FIELD_WIDTH; // 信息栏左边界

    // 窗口尺寸 = 场地 + 右侧信息栏（高度与场地一致）
    static constexpr float WINDOW_WIDTH = FIELD_WIDTH + SIDEBAR_WIDTH; // 2250
    static constexpr float WINDOW_HEIGHT = FIELD_HEIGHT;               // 1320

    // —— 冰面打滑（地图里的 Ice 格）——
    // 坦克在冰面上时速度不再"瞬时贴合"按键方向，而是按这个速率朝目标速度逼近，
    // 于是松手后还会继续往前滑、急转弯时会朝旧方向漂移。数值越小越滑：
    // 松手后的滑行距离 ≈ 移动速度 ÷ 该值（玩家 500 ÷ 4 = 125px，约一格多一点）。
    // 移动速度没跟着元素一起缩，所以这里也保持原值：滑行距离原来约 1 格、
    // 现在约 1.25 格，冰面的"刹不住"手感反而更明显一点
    // 非冰面用的速率远大于它，等于瞬时贴合 —— 普通地面的手感和以前完全一样。
    static constexpr float ICE_RESPONSE = 4.f;

    // —— 敌方坦克的战斗 AI ——
    //    移动以**随机游走**为主，只在"打不到但目标会跑"时才朝目标挪几步：
    //      看见玩家就打 / 被玩家打中立刻反击 / 任何一辆发现基地后把位置共享给全场
    //      （见 EnemyTank::EnemyIntel）。
    //    **距离一律按"格"折算**（写成 MAP_TILE_SIZE 的倍数）：
    //    这样格子尺寸调整时 AI 的感知范围会跟着一起缩
    static constexpr float ENEMY_SIGHT_RANGE = MAP_TILE_SIZE * 4.75f;      // 视野半径（约 4.75 格）
    static constexpr float ENEMY_ATTACK_RANGE = MAP_TILE_SIZE * 5.4f;      // 开火距离上限（约 5.4 格）
    // 主轴向的垂直偏差小于它才算"对准"，可以开火。**必须小于半格**：
    // 子弹是从坦克中心沿轴向直线飞出去的，垂直偏差有多少，弹道就偏离目标中心多少；
    // 目标（坦克/基地）宽约一格，偏差超过半格这一枪就必然打空。
    // 取 0.5 格是这个上限里最宽松的值 —— 坦克改成随机游走之后，"对准"只能靠
    // 自己走位撞上，窗口开大一点才不至于半天不开一枪
    static constexpr float ENEMY_AIM_TOLERANCE = MAP_TILE_SIZE * 0.5f;
    static constexpr float ENEMY_BREACH_RANGE = MAP_TILE_SIZE * 2.f;       // 前方 2 格内的砖墙可打碎开路
    static constexpr float ENEMY_CAMP_FIND_RANGE = MAP_TILE_SIZE * 3.25f;  // 逼近基地这么近就算"找到了"
    static constexpr float ENEMY_RETALIATE_TIME = 3.f;     // 被打中后死盯攻击者的时长（秒）
    // 挨打之后隔多久才还击（秒）—— 反应时间，不是"下一帧就回敬"。
    // 0 = 立刻反击（原来的行为，看起来太机械）
    static constexpr float ENEMY_RETALIATE_DELAY = 0.6f;
    // 撞墙之后先随机游走这么久（秒）再继续追目标 —— 否则会一直顶着墙朝目标推
    static constexpr float ENEMY_CHASE_COOLDOWN = 0.8f;
    // 全队记住"玩家最后出现位置"的时长（秒）。追的是这个位置而不是玩家的实时坐标：
    // 实时坐标追着跑，敌人就变成贴着玩家身后的尾巴，玩家一动它就跟着动
    static constexpr float ENEMY_CHASE_MEMORY_TIME = 2.5f;
    // 一次追击方向至少坚持这么久（秒）才允许改主意。逐帧朝目标转向有两个毛病：
    // ① 完全同步玩家的移动；② 目标处在 45° 方向时主轴会在两帧之间来回翻转，原地抖动
    static constexpr float ENEMY_CHASE_COMMIT_TIME = 0.5f;

    // —— 道具（攻速 / 移速 / 攻击力 / 生命值）——
    // 每 PROP_SPAWN_INTERVAL 秒刷出一个（每次只随机一种），场上只存在
    // PROP_LIFETIME 秒；超时消失时**刷新次数不减少**，只有被玩家捡到才扣配额。
    static constexpr float PROP_SPAWN_INTERVAL = 30.f; // 刷新间隔（秒）
    static constexpr float PROP_LIFETIME = 7.f;        // 场上存在时长（秒）
    static constexpr float PROP_BLINK_AT = 3.f;        // 剩余多少秒开始闪烁提醒

    // —— 地形硬度：攻击力不足就打不动（子弹照样被挡下，但不掉耐久）——
    //    石头 3 点：攻击 3 时每次扣 1（3 发碎），攻击 4 扣 2（2 发），攻击 5 扣 3（1 发）
    static constexpr int STONE_HARDNESS = 3;
    static constexpr int MIN_DAMAGE = 1;                // 伤害下限：攻击 - 防御 至少也要掉 1

    // —— 玩家基础数值（道具增益以它们为基准，见 prop/Prop.h 的 PlayerBuff）——
    static constexpr float PLAYER_MOVE_SPEED = 500.f;  // 基础移动速度（px/s）
    static constexpr float PLAYER_FIRE_INTERVAL = 0.25f; // 基础射击间隔（秒）
    static constexpr int PLAYER_BASE_HEALTH = 3;        // 基础生命值（机型Ⅰ：血 2 / 攻 1 / 防 0）
    static constexpr int PLAYER_BASE_ATTACK = 1;        // 基础攻击力（子弹伤害 = 攻击 - 目标防御，最低 1）
    static constexpr int PLAYER_BASE_DEFENSE = 1;       // 基础防御力

    // —— 击毁得分表（普通 / 精英 / 首领）——
    //    EnemyTank::getScoreValue() 取的就是这三个值；F2 后门一键清场时也按同一张表
    //    补分（含还没刷出来的坦克），保证「打死」和「清场」两条路径的口径一致
    static constexpr int SCORE_NORMAL = 100; // 击毁一辆普通坦克
    static constexpr int SCORE_ELITE = 500;  // 击毁一辆精英坦克
    static constexpr int SCORE_BOSS = 800;   // 首领坦克（暂未接入）

    // —— 积分商店（每关打完后弹出，用累计积分当钱花）——
    //    价格是「每买一次」的单价；买不起 / 已满级的项商店里会灰掉，不会白花积分
    // 机型单价的**基准值**：各档实际价格见 PlayerBuildInfo::MODEL_PRICE
    // （机型 Ⅱ 就用这个数，Ⅲ/Ⅳ/Ⅴ 依次更贵）
    static constexpr int SHOP_PRICE_MODEL = 800;   // 换一档坦克机型（纯外观）
    static constexpr int SHOP_PRICE_HEALTH = 400;  // 每关开局生命 +1
    static constexpr int SHOP_PRICE_DAMAGE = 600;  // 子弹伤害 +1
    static constexpr int SHOP_PRICE_MOVE = 400;    // 移动速度 +1 级（+50 px/s）
    static constexpr int SHOP_PRICE_FIRE = 400;    // 攻击速度 +1 级

    // —— 技能 Q（买下第一台新机型后解锁）——
    //    发动：所有普通坦克被定住（不动也不开火），精英坦克移速减半，持续几秒；
    //    冷却结束后可以再放，整局不限次数
    static constexpr float SKILL_Q_DURATION = 3.f;   // 定住 / 减速持续时长（秒）
    static constexpr float SKILL_Q_COOLDOWN = 30.f;   // 需求：Q 冷却 30 秒（机型Ⅴ减半）  // 冷却（秒）
    static constexpr float SKILL_Q_ELITE_SLOW = 0.5f;
    // —— 机型带来的技能强化（判定见 PlayerBuild）——
    static constexpr float SKILL_Q_DURATION_LONG = 5.f;   // 机型Ⅲ起：普通坦克定身延长到 5 秒
    static constexpr float SKILL_Q_ELITE_CONTROL = 2.f;   // 机型Ⅲ起：精英坦克也能被定住 2 秒
    static constexpr float SKILL_Q_COOLDOWN_FAST = 5.f;   // 机型Ⅴ：Q 冷却 15 → 5 秒
    static constexpr float SKILL_R_COOLDOWN = 60.f;       // 大招 R 的冷却（机型Ⅳ解锁）
    static constexpr float SKILL_R_COOLDOWN_FAST = 10.f;  // 机型Ⅴ：R 冷却 60 → 10 秒
    static constexpr float SKILL_R_CHANNEL = 3.f;         // 按住 R 蓄力多久才发动（秒）
    static constexpr float SKILL_R_FREEZE = 1.0f;         // R 发动时的画面定格时长（秒）
                                                         // （0.45 太快，导弹特效看不清）
    // —— 打完本关最后一辆坦克后的收尾停顿 ——
    //    过关判定命中时不再立刻跳走（原来最后一辆刚炸开、画面当场被积分商店顶掉，
    //    爆炸都看不见），而是用现成的过场提示界面停一下：
    //    按 回车 / 空格 可马上继续，什么都不按则等这么久自动继续
    static constexpr float CLEAR_HOLD_SECONDS = 5.f;

    // —— 敌方三类坦克之间的数值关系 ——
    //    这里只放"两类坦克之间怎么换算"的公共倍率；
    //    **每种坦克自己的属性（血量 / 速度 / 射速 / 攻防是多少、怎么算）写在各自的类里**：
    //      普通坦克 enemyTank/NormalTank.cpp    —— 关卡基础值 1:1
    //      精英坦克 enemyTank/EliteTank.cpp     —— 血 / 速 ×(1+2/3)，射击间隔反过来 ÷ 它
    //      超级坦克 enemyTank/SuperTank.cpp     —— 在精英的基础上血 / 攻 / 防再 ×2
    //    关卡的 Level::Params 只提供"普通坦克的基准值"，倍率一律由车型自己决定
    static constexpr float ELITE_STAT_BONUS = 2.f / 3.f;  // 精英比普通强 2/3（血/速放大，射击间隔缩小）
    static constexpr int SUPER_STAT_MULT = 2;             // 超级坦克 = 精英属性 × 2
    static constexpr int SKILL_R_ELITE_DAMAGE = 2;        // R 对精英扣几点血（普通直接消灭）
    static constexpr int MODEL5_MOVE_LEVELS = 2;          // 机型Ⅴ：移速额外 +2 级
    static constexpr int MODEL5_FIRE_LEVELS = 2;          // 机型Ⅴ：攻速额外 +2 级

}

#endif //COMMON_GAMECONFIG_H
