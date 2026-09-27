#include "EnemyTank.h"
#include "common/GamePaths.h"

#include <algorithm> // std::min
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <SFML/Graphics.hpp>

#include "common/GameConfig.h"
#include "map/Map.h" // 敌方 AI 要用地图做寻路与视线判定（头文件里只前向声明了 Map）

/**
 *功能: 计算两个向量的夹角
 *参数: sf::Vector2f sf::Vector2f
 *返回: int
 *作者: yys
**/
static int calAngle(sf::Vector2f vector1, sf::Vector2f vector2) {
    float angle = std::atan2(vector1.x * vector2.y - vector1.y * vector2.x,
                             vector1.x * vector2.x + vector1.y * vector2.y) * 180 / 3.14159f;
    return static_cast<int>(angle);
}

// ===================== 敌方 AI 用到的工具 =====================
// 说明：坦克平时随机游走，只有在"打不到但目标会跑"时才朝目标的最后已知位置挪几步；
//       AI 做三件事：
//       ① 感知 —— 看见玩家就报坐标、摸到基地就把基地位置写进全场共享情报；
//       ② 开火 —— 把车头转向目标，够得着就打；
//       ③ 追击 —— 打不到时朝目标走，但方向一旦定下就坚持一段时间（见 ENEMY_CHASE_COMMIT_TIME）。
//       下面只有"四方向吸附"和"视线判定"两个小工具。

/**
 *功能: 把方向吸附到上/下/左/右四个方向里最接近的那个
 *参数: v 任意方向向量
 *返回: sf::Vector2f 四方向之一
 *作者: yys
**/
static sf::Vector2f snapToAxis(sf::Vector2f v) {
    if (std::fabs(v.x) >= std::fabs(v.y)) return {v.x >= 0.f ? 1.f : -1.f, 0.f};
    return {0.f, v.y >= 0.f ? 1.f : -1.f};
}

/**
 *功能: 世界坐标 → 格坐标（夹紧到地图范围内）。视线判定要沿射线逐格采样，用它
 *参数: map 地图; pos 世界坐标
 *返回: sf::Vector2i 格坐标（列, 行）
 *作者: yys
**/
static sf::Vector2i worldToCell(const Map& map, sf::Vector2f pos) {
    const sf::Vector2f o = map.getOrigin();
    int c = static_cast<int>(std::floor((pos.x - o.x) / Map::TILE_SIZE));
    int r = static_cast<int>(std::floor((pos.y - o.y) / Map::TILE_SIZE));
    c = std::max(0, std::min(Map::COLS - 1, c));
    r = std::max(0, std::min(Map::ROWS - 1, r));
    return {c, r};
}

/**
 *功能: 从 from 沿轴对齐的射线走到 to，看会不会被地形挡住（子弹视线判定）。
 *      砖/石/基地都挡子弹，水/草/冰不挡
 *参数: map 地图; from 起点世界坐标; to 终点世界坐标;
 *      outBrick 输出：挡路的是不是**砖墙**（砖可以打碎开路，石头/基地不行）;
 *      outDist 输出：障碍离 from 多远（像素）
 *返回: bool true=被挡住
 *作者: yys
**/
static bool rayHitsWall(const Map& map, sf::Vector2f from, sf::Vector2f to,
                        bool& outBrick, float& outDist) {
    const sf::Vector2f d = to - from;
    const float reach = std::max(std::fabs(d.x), std::fabs(d.y));
    outBrick = false;
    outDist = 0.f;
    if (reach < 1.f) return false;
    const sf::Vector2f dir = snapToAxis(d);

    // 从半格处开始采样，到终点前留半格 —— 终点所在格本身不算障碍
    // （要打的基地格自己就"挡子弹"，不排除掉的话永远判不出通视）
    const float step = Map::TILE_SIZE * 0.34f;
    for (float t = Map::TILE_SIZE * 0.5f; t < reach - Map::TILE_SIZE * 0.5f; t += step) {
        const sf::Vector2i cell = worldToCell(map, from + dir * t);
        if (!map.blocksBullet(cell.x, cell.y)) continue;
        outBrick = (map.tileAt(cell.x, cell.y) == Map::Tile::Brick);
        outDist = t;
        return true;
    }
    return false;
}

/**
 *功能: 两点之间是否通视（没有任何挡子弹的地形）
 *参数: map 地图; from 起点; to 终点
 *返回: bool true=通视
 *作者: yys
**/
static bool hasClearShot(const Map& map, sf::Vector2f from, sf::Vector2f to) {
    bool brick = false;
    float dist = 0.f;
    return !rayHitsWall(map, from, to, brick, dist);
}

/**
 *功能: 防止坦克超过边界
 *参数: param
 *返回: return
 *作者: yys
**/
void EnemyTank::preOverBorder(sf::RenderWindow &window) {
    // 以边框内沿为边界，敌方坦克不能越过黄色边框。
    // 边界同样用场地的宽高（GameConfig::FIELD_*）：窗口右侧是信息栏，
    // 若用窗口宽度钳制，敌方坦克会跑到信息栏里
    (void) window; // 边界与窗口无关，保留参数是为了不改动调用方
    if (enemyTankPosition.x - scaledSize.x / 2.f < GameConfig::BORDER_THICKNESS)
        enemyTankPosition.x = GameConfig::BORDER_THICKNESS + scaledSize.x / 2.f; //左边界
    if (enemyTankPosition.x + scaledSize.x / 2.f > GameConfig::FIELD_WIDTH - GameConfig::BORDER_THICKNESS)
        enemyTankPosition.x = GameConfig::FIELD_WIDTH - GameConfig::BORDER_THICKNESS - scaledSize.x / 2.f; //右边界
    if (enemyTankPosition.y - scaledSize.y / 2.f < GameConfig::BORDER_THICKNESS)
        enemyTankPosition.y = GameConfig::BORDER_THICKNESS + scaledSize.y / 2.f; //上边界
    if (enemyTankPosition.y + scaledSize.y / 2.f > GameConfig::FIELD_HEIGHT - GameConfig::BORDER_THICKNESS)
        enemyTankPosition.y = GameConfig::FIELD_HEIGHT - GameConfig::BORDER_THICKNESS - scaledSize.y / 2.f; //下边界
    enemyTankSprite.setPosition(enemyTankPosition);
}


bool EnemyTank::loadTextureWithFallback(const std::string& path) {
    // 先用文件流探测再交给 SFML 加载：直接调 loadFromFile 的话，
    // 相对路径失败时 SFML 会往 stderr 刷一屏红色错误，很难看
    auto readable = [](const std::string& p) {
        std::ifstream f(p, std::ios::binary);
        return f.good();
    };
    if (readable(path) && enemyTankTexture.loadFromFile(path)) return true;
    // 相对路径（如 "img/enemy/e1_0_0.png"）在 CLion 里会加载失败，
    // 因为默认工作目录是 cmake-build-debug 而不是项目根目录，这里回退一次
    const std::string absPath = GamePaths::resolve(path);
    return readable(absPath) && enemyTankTexture.loadFromFile(absPath);
}

void EnemyTank::initTank(const std::string& texturePath, sf::Vector2f position) {
    enemyTankPosition = position; //设置坦克初始位置
    if (!loadTextureWithFallback(texturePath)) {
        std::cerr << "加载图片失败: " << texturePath << std::endl;
    }
    enemyTankSprite.setTexture(enemyTankTexture); //设置坦克纹理
    state = true;
    enemyTankSprite.setScale(scale, scale);
    enemyTankSprite.setPosition(enemyTankPosition);
    enemyTankSprite.setOrigin(enemyTankTexture.getSize().x / 2.f, enemyTankTexture.getSize().y / 2.f);
    //设置旋转中心为坦克的精灵的中心
    // —— 碰撞/贴边尺寸**固定按一格见方**（取宽度当边长），不看精灵真实高度 ——
    // 敌方素材是 13×15，比一格还高。照包围盒算会有两个致命后果：
    //   ① 贴边钳制把中心挡在格心之外（底线那一行永远够不到格心），
    //      而 AI 的"先对齐格心再前进"就永远无法满足 → 坦克原地卡死；
    //   ② 判定框纵向压到上下相邻两行，在单行横向通道里被判成撞墙，寸步难行。
    // 玩家坦克一直就是这么做的（见 Tank::setModel），这里对齐它的做法。
    const float side = enemyTankSprite.getGlobalBounds().width;
    scaledSize = sf::Vector2f(side, side);
    enemyTankDirection = sf::Vector2f(0.f, -1.f); //设置坦克的初始方向 向上
}

EnemyTank::EnemyTank() {
    initTank(GamePaths::resolve("img/enemy/e1_0_0.png"), enemyTankPosition); //默认加载
}

void EnemyTank::onHitBy(sf::Vector2f attackerPos) {
    // 需求：被打中之后**立马反击**。
    // 做法是把攻击者记下来、进入反击状态，并把开火倒计时清零 ——
    // 下一帧 AI 一判定"对准了"就立刻打出去，中间不会再等一个射击间隔。
    retaliatePos = attackerPos;
    retaliateTimer = GameConfig::ENEMY_RETALIATE_TIME;
    // 反应时间：不是下一帧就回敬，而是隔 ENEMY_RETALIATE_DELAY 秒再开火。
    // 直接覆盖倒计时（而不是取较大值）—— 否则本来还在长冷却里的话，
    // "反击"要等到冷却走完才发生，那就不是反击了
    shootTimer = GameConfig::ENEMY_RETALIATE_DELAY;
    // 车头（= 炮口）当场转过去：先"发现有人打我"，隔一拍再还击，
    // 看起来比瞬间回敬自然得多
    faceTowards(attackerPos);
}

void EnemyTank::notifyBlocked() {
    // 撞墙了：冷静一会儿，这段时间先随机游走，别继续顶着墙朝目标推
    aiChaseCooldown = GameConfig::ENEMY_CHASE_COOLDOWN;
    setRandomDirection();
}

void EnemyTank::faceTowards(sf::Vector2f p) {
    const sf::Vector2f d = p - enemyTankPosition;
    enemyTankDirection = snapToAxis(d);
    // 坦克纹理朝上，SFML 顺时针旋转：上=0° 右=90° 下=180° 左=270°
    const float angle = std::atan2(enemyTankDirection.y, enemyTankDirection.x) * 180.f / 3.14159f + 90.f;
    enemyTankSprite.setRotation(angle);
}

void EnemyTank::refreshIntel(const AIContext& ai) {
    EnemyIntel& intel = *ai.intel;
    const Map& map = *ai.map;

    // 看见玩家 → 把位置写进全场共享情报，并刷新记忆时长。
    // 谁看见的都行：这就是"其中一个找到了，会通知所有在场的坦克"。
    // 注意记的是"最后已知位置"，之后玩家跑掉不再被看见时，敌人来这儿搜而不是继续跟
    aiSeesPlayer = false;
    if (ai.playerAlive) {
        const sf::Vector2f d = ai.playerPos - enemyTankPosition;
        const float dist = std::sqrt(d.x * d.x + d.y * d.y);
        if (dist <= GameConfig::ENEMY_SIGHT_RANGE &&
            hasClearShot(map, enemyTankPosition, ai.playerPos)) {
            aiSeesPlayer = true;
            intel.lastSeenPlayerPos = ai.playerPos;
            intel.playerMemory = GameConfig::ENEMY_CHASE_MEMORY_TIME;
        }
    }

    // 摸到 / 看到玩家基地 → **通报全场**。
    // intel 是全队共用的一份，这里一写，其余坦克下一帧就都知道了 ——
    // 这就是需求里的"其中一个找到了，会通知所有在场的坦克"
    if (!intel.campLocated && ai.campAlive) {
        const sf::Vector2f d = ai.campPos - enemyTankPosition;
        const float dist = std::sqrt(d.x * d.x + d.y * d.y);
        if (dist <= GameConfig::ENEMY_CAMP_FIND_RANGE ||
            (dist <= GameConfig::ENEMY_SIGHT_RANGE && hasClearShot(map, enemyTankPosition, ai.campPos))) {
            intel.campLocated = true;
            intel.campPos = ai.campPos;
        }
    }
}

void EnemyTank::chooseTarget(const AIContext& ai) {
    aiHasTarget = false;
    aiChaseWhenBlocked = false;

    // ① 正在反击：死盯攻击者。距离和视野都不管 —— 挨了打当然知道是谁打的
    if (retaliateTimer > 0.f) {
        aiTargetPos = retaliatePos;
        aiHasTarget = true;
        aiChaseWhenBlocked = true; // 打不到就追过去
        return;
    }

    // ② 自己看得见玩家（视野内 + 通视）→ 瞄他；这一枪打不到就追过去
    if (aiSeesPlayer) {
        aiTargetPos = ai.playerPos;
        aiHasTarget = true;
        aiChaseWhenBlocked = true;
        return;
    }

    // ②' 现在看不见，但全队还记得玩家最后出现在哪儿（可能是队友报的）→ 去那儿搜。
    //     追"最后已知位置"而不是实时坐标，敌人就不会变成贴着玩家身后的尾巴；
    //     记忆一过期就退回随机游走
    if (ai.playerAlive && ai.intel->playerMemory > 0.f) {
        aiTargetPos = ai.intel->lastSeenPlayerPos;
        aiHasTarget = true;
        aiChaseWhenBlocked = true;
        return;
    }

    // ③ 基地已经被（自己或队友）发现 → 打基地。
    //    intel 是全队共享的一份，所以"其中一辆发现了，全场都能打它"。
    //    基地是死物、不会跑，打不中就继续随机游走（不追 —— 一追就又变成
    //    全场直扑基地了，之前那版就是这样，目的性太强）
    if (ai.campAlive && ai.intel->campLocated) {
        aiTargetPos = ai.intel->campPos;
        aiHasTarget = true;
        aiChaseWhenBlocked = false;
        return;
    }

    // ④ 什么线索都没有：没有目标，纯随机游走
}

bool EnemyTank::inFiringLine(const Map& map, const sf::Vector2f& target, bool ignoreRange) const {
    const sf::Vector2f d = target - enemyTankPosition;
    const float reach = std::max(std::fabs(d.x), std::fabs(d.y));
    if (reach < 1.f) return false;
    // 射程：太远就够不着（反击时不受这条限制 —— 挨打了立刻还击）
    if (!ignoreRange && reach > GameConfig::ENEMY_ATTACK_RANGE) return false;

    // 视线：被挡住时，只有当挡路的是一块**近处砖墙**才算够得着 ——
    // 打碎它开路。地图上的基地常常被一圈砖墙围死，不会拆墙就永远够不到基地
    bool brick = false;
    float wallDist = 0.f;
    if (!rayHitsWall(map, enemyTankPosition, target, brick, wallDist)) return true;
    return brick && wallDist <= GameConfig::ENEMY_BREACH_RANGE;
}

bool EnemyTank::canFireAt(const Map& map, const sf::Vector2f& target, bool ignoreRange) const {
    if (!inFiringLine(map, target, ignoreRange)) return false;
    // 光够得着还不够：子弹是从车体中心**沿轴向直着飞出去**的，垂直偏差有多少，
    // 弹道就偏离目标中心多少；超过半个车身这一枪就是空枪
    const sf::Vector2f d = target - enemyTankPosition;
    const float ax = std::fabs(d.x);
    const float ay = std::fabs(d.y);
    const bool horizontal = ax >= ay; // 主轴：横向打还是纵向打
    return (horizontal ? ay : ax) <= GameConfig::ENEMY_AIM_TOLERANCE;
}

void EnemyTank::update(sf::RenderWindow &window, float dateTime, bool onIce, const AIContext& ai) {
    if (!state) return;

    // ============ 决策：能打中就停下打，打不中就追，没目标就随机游走 ============
    bool holdToFire = false; // 本帧停下开火
    bool steered = false;    // 本帧的朝向已经由 AI 定好了（否则走随机游走）

    if (aiChaseCooldown > 0.f) aiChaseCooldown = std::max(0.f, aiChaseCooldown - dateTime);

    if (ai.map != nullptr && ai.intel != nullptr) {
        if (retaliateTimer > 0.f) retaliateTimer = std::max(0.f, retaliateTimer - dateTime);
        refreshIntel(ai);   // 感知：摸到基地 → 写进全场共享情报（含"通报全场"）
        chooseTarget(ai);   // 决策：反击 > 看得见的玩家 > 已发现的基地

        // 需求：**能攻击到才攻击**。够得着 + 炮口真的对上（横向偏差在半格内）
        // 才算"打得到"，否则打出去也是空枪 —— 那种情况改成追击
        aiAiming = aiHasTarget && canFireAt(*ai.map, aiTargetPos, retaliateTimer > 0.f);

        if (aiAiming) {
            // 打得中：停下来把车头摆正，打完这一发。停着不动，所以可以逐帧跟炮口
            holdToFire = true;
            steered = true;
            aiChaseCommit = 0.f;
            faceTowards(aiTargetPos);
        } else if (aiHasTarget && aiChaseWhenBlocked && aiChaseCooldown <= 0.f) {
            // 打不中但目标会跑（玩家 / 攻击者）→ 追过去。只按主轴向走，不做寻路；
            // 撞墙就进冷静期先随机游走。
            // **行进方向一旦定下就坚持 ENEMY_CHASE_COMMIT_TIME 秒**：逐帧朝目标转向
            // 等于把玩家的移动复刻一遍，那就是"跟随"而不是"追击"了；
            // 而且目标处在 45° 方向时主轴会逐帧来回翻转，坦克只会原地抖
            steered = true;
            if (aiChaseCommit > 0.f) {
                aiChaseCommit = std::max(0.f, aiChaseCommit - dateTime);
            } else {
                faceTowards(aiTargetPos);
                aiChaseCommit = GameConfig::ENEMY_CHASE_COMMIT_TIME;
            }
        } else {
            aiChaseCommit = 0.f; // 没在追击：下次决定方向时别被上一次的承诺期拖住
        }
    } else {
        // 没有地图/情报时维持旧行为：到点就朝当前朝向开火
        aiAiming = true;
    }

    // ============ 随机游走（只有在"没被 AI 接管朝向"时才走）============
    if (!steered) {
        moveTimer -= dateTime;
        if (moveTimer <= 0.f) {
            moveTimer = 1.5f + static_cast<float>(rand() % 20) / 10.f; // 1.5 ~ 3.5 秒换一次方向
            setRandomDirection();
        }
    }

    // 停下开火：这一帧不移动
    if (holdToFire) {
        enemyVelocity = sf::Vector2f(0.f, 0.f); // 清掉冰面惯性，否则还会滑出去
        preOverBorder(window);
        return;
    }

    // —— 速度：目标速度 = 当前朝向 × 速度（敌方一直在动，没有"松开按键"这回事）——
    const sf::Vector2f target(enemyTankDirection.x * enemyTankSpeed,
                              enemyTankDirection.y * enemyTankSpeed);
    if (onIce) {
        // 冰面上速度追不上朝向：AI 这一步刚换了方向，坦克还会朝旧方向滑一小段，
        // 看起来就是"刹不住车"（普通地面上等于瞬时贴合，行为和以前完全一样）
        const float k = std::min(1.f, GameConfig::ICE_RESPONSE * dateTime);
        enemyVelocity += (target - enemyVelocity) * k;
    } else {
        enemyVelocity = target;
    }

    // 移动
    sf::Vector2f oldPos = enemyTankPosition;
    enemyTankPosition += enemyVelocity * dateTime;
    preOverBorder(window);   // 限制在窗口内（内部会 setPosition）

    // 撞到边界（位置被钳制住没有移动）→ 立刻换方向 + 进冷静期，避免卡在墙边
    if (std::fabs(enemyTankPosition.x - oldPos.x) < 0.01f &&
        std::fabs(enemyTankPosition.y - oldPos.y) < 0.01f) {
        notifyBlocked();
        enemyVelocity = sf::Vector2f(0.f, 0.f); // 撞墙了就把惯性清掉，免得一直顶着墙
    }
}

void EnemyTank::setRandomDirection() {
    switch (rand() % 4) {
        case 0:  enemyTankDirection = {0.f, -1.f}; break;   // 上
        case 1:  enemyTankDirection = {0.f, 1.f};  break;   // 下
        case 2:  enemyTankDirection = {-1.f, 0.f}; break;   // 左
        default: enemyTankDirection = {1.f, 0.f};  break;   // 右
    }
    // 坦克纹理朝上，SFML 顺时针旋转：上=0° 右=90° 下=180° 左=270°
    float angle = std::atan2(enemyTankDirection.y, enemyTankDirection.x) * 180.f / 3.14159f + 90.f;
    enemyTankSprite.setRotation(angle);
}

void EnemyTank::setMoveSpeed(float speed) {
    if (speed <= 0.f) return;
    enemyTankSpeed = speed;
    baseSpeed = speed; // 记下基础速度：技能减速结束后按它恢复（见 refreshSlowSpeed）
}

void EnemyTank::refreshSlowSpeed() {
    // 被技能 Q 减速时降到 SKILL_Q_ELITE_SLOW 倍，否则回到本车的基础速度
    enemyTankSpeed = isSlowed() ? baseSpeed * GameConfig::SKILL_Q_ELITE_SLOW : baseSpeed;
}

void EnemyTank::setMaxHealth(int hp) {
    health = (hp > 0) ? hp : 1; // 至少留 1 点，否则一出生就是"已死亡"状态
}

void EnemyTank::setShootIntervalRange(float minSeconds, float maxSeconds) {
    shootIntervalMin = (minSeconds > 0.f) ? minSeconds : 0.1f;
    shootIntervalMax = (maxSeconds > shootIntervalMin) ? maxSeconds : shootIntervalMin;
    // 首发的等待时间也压到这个区间内，否则调高难度后敌人还是先愣 2 秒才开火
    if (shootTimer > shootIntervalMax) shootTimer = shootIntervalMax;
}

bool EnemyTank::shouldShoot(float dateTime, bool willingToFire) {
    if (!state) return false;
    // 倒计时**无条件**推进：没对准也不能把冷却冻住，否则"对准"和"能开火"
    // 会互相等对方，敌人一枪都打不出来
    shootTimer -= dateTime;
    if (shootTimer > 0.f) return false;              // 还没到点
    if (!willingToFire) {                            // 到点了但这一帧不想打：攒着，下帧对准就打
        shootTimer = 0.f;
        return false;
    }
    // 开火间隔在 [shootIntervalMin, shootIntervalMax] 之间随机取（关卡难度可调），
    // 比固定节奏更像人：不然同屏几个敌人的子弹会排成一排同时飞来
    const float span = shootIntervalMax - shootIntervalMin;
    shootTimer = shootIntervalMin +
                 ((span > 0.f) ? span * static_cast<float>(rand() % 1000) / 1000.f : 0.f);
    return true;
}

void EnemyTank::tickSkill(float dt) {
    if (frozenTime > 0.f) frozenTime = std::max(0.f, frozenTime - dt);
    if (slowTime > 0.f) slowTime = std::max(0.f, slowTime - dt);
}

void EnemyTank::setBaseTint(sf::Color c) {
    baseTint = c;
    enemyTankSprite.setColor(c);
}

void EnemyTank::setDimmed(bool on) {
    // 被技能 Q 影响时把坦克本身压暗（需求：亮度变低即可，不画任何覆盖矩形）。
    // **相对本色**压暗：写死白色会把精英的绿、超级的红整个抹掉，
    // 而 setDimmed 是每帧调的 —— 染色坦克因此从来就没显示成彩色（真实 bug）
    if (on) {
        enemyTankSprite.setColor(sf::Color(static_cast<sf::Uint8>(baseTint.r * 150 / 255),
                                           static_cast<sf::Uint8>(baseTint.g * 150 / 255),
                                           static_cast<sf::Uint8>(baseTint.b * 150 / 255)));
    } else {
        enemyTankSprite.setColor(baseTint);
    }
}

void EnemyTank::draw(sf::RenderWindow &window) {
    if (state) {
        window.draw(enemyTankSprite);
    }
}

sf::Vector2f EnemyTank::getTankDirection() {
    return this->enemyTankDirection;
}

sf::Vector2f EnemyTank::getTankPositon() {
    return this->enemyTankPosition;
}

sf::Sprite EnemyTank::getEnemyTankSprite() {
    return this->enemyTankSprite;
}

sf::FloatRect EnemyTank::getTankBounds() const {
    // scaledSize 在 initTank 里被固定成"一格见方"，这里以它为准（不用精灵包围盒）
    return sf::FloatRect(enemyTankPosition.x - scaledSize.x / 2.f,
                         enemyTankPosition.y - scaledSize.y / 2.f,
                         scaledSize.x, scaledSize.y);
}

void EnemyTank::destroy() {
    state = false;
}

void EnemyTank::setTankPosition(sf::Vector2f newPos) {
    enemyTankPosition = newPos;
    enemyTankSprite.setPosition(enemyTankPosition);
    // 位置被强制改动（出生 / 撞墙回退）时清掉惯性，避免残余速度让坦克继续往墙里顶
    enemyVelocity = sf::Vector2f(0.f, 0.f);
}

bool EnemyTank::getEnemyTankState() {
    return this->state;
}

int EnemyTank::getHealth() {
    return this->health;
}

void EnemyTank::setDefense(int def) {
    defense = (def < 0) ? 0 : def;
}

int EnemyTank::getDefense() const {
    return defense;
}

void EnemyTank::setAttack(int atk) {
    attack = (atk < 0) ? 0 : atk;
}

int EnemyTank::getAttack() const {
    return attack;
}

int EnemyTank::damageFrom(int atk) const {
    int dmg = atk - defense;
    if (dmg < GameConfig::MIN_DAMAGE) dmg = GameConfig::MIN_DAMAGE; // 再怎么防也至少掉 1
    return dmg;
}

void EnemyTank::setHealth(int reduce) {
    if (health > 0) health = health - reduce;
    if (health <= 0 && state) destroy();
}

void EnemyTank::setTankKind(TankKind k) {
    kind = k;
}

EnemyTank::TankKind EnemyTank::getTankKind() const {
    return kind;
}

int EnemyTank::getScoreValue() const {
    // —— 击杀得分表：普通 100 / 精英 500 / 首领 800 ——
    // 实战中每击毁一只普通坦克加 100 分、精英坦克加 500 分；
    // 首领坦克尚未接入（没有任何代码会 setTankKind(Boss)），分数先占个位
    switch (kind) {
        case TankKind::Elite: return GameConfig::SCORE_ELITE;  // 精英坦克（每击败一辆 +500 分）
        case TankKind::Super: return GameConfig::SCORE_ELITE * GameConfig::SUPER_STAT_MULT; // 超级 1000 分
        case TankKind::Boss:  return GameConfig::SCORE_BOSS;   // 首领坦克（暂未使用）
        case TankKind::Normal:
        default:              return GameConfig::SCORE_NORMAL; // 普通坦克
    }
}

void EnemyTank::pushBy(sf::Vector2f offset, sf::RenderWindow& window) {
    if (!state) return; //已死亡不再参与挤压
    enemyTankPosition += offset;
    preOverBorder(window); //推开后仍要钳制在窗口内，避免被挤出边界
}

void EnemyTank::resolveOverlap(std::vector<std::unique_ptr<EnemyTank>>& tanks, sf::RenderWindow& window) {
    for (size_t i = 0; i < tanks.size(); ++i) {
        if (!tanks[i]->getEnemyTankState()) continue; //已死亡不参与挤压
        for (size_t j = i + 1; j < tanks.size(); ++j) {
            if (!tanks[j]->getEnemyTankState()) continue;
            sf::FloatRect rectA = tanks[i]->getEnemyTankSprite().getGlobalBounds();
            sf::FloatRect rectB = tanks[j]->getEnemyTankSprite().getGlobalBounds();
            sf::FloatRect overlap;
            if (!rectA.intersects(rectB, overlap)) continue; //没有重叠
            // 两个中心点的相对位置，决定各自往哪边退
            sf::Vector2f centerA(rectA.left + rectA.width / 2.f, rectA.top + rectA.height / 2.f);
            sf::Vector2f centerB(rectB.left + rectB.width / 2.f, rectB.top + rectB.height / 2.f);
            sf::Vector2f delta = centerB - centerA;
            sf::Vector2f push;
            // 沿重叠较小的那个轴分离，位移最小、看起来最自然
            if (overlap.width < overlap.height) {
                float half = overlap.width / 2.f + 0.5f; //+0.5f 留一点间隙，避免贴边反复触发
                push = sf::Vector2f(delta.x >= 0.f ? -half : half, 0.f);
            } else {
                float half = overlap.height / 2.f + 0.5f;
                push = sf::Vector2f(0.f, delta.y >= 0.f ? -half : half);
            }
            // 两个中心完全重合时 delta 为零向量，给个默认方向防止卡死
            if (delta.x == 0.f && delta.y == 0.f) push = sf::Vector2f(-1.f, 0.f);
            tanks[i]->pushBy(push, window);   // A 往反方向退
            tanks[j]->pushBy(-push, window);  // B 往正方向退
            tanks[i]->setRandomDirection();   // 各自换方向，避免继续顶在一起
            tanks[j]->setRandomDirection();
        }
    }
}

void EnemyTank::resolvePlayerOverlap(std::vector<std::unique_ptr<EnemyTank>>& tanks,
                                     const sf::FloatRect& playerBounds, sf::RenderWindow& window) {
    for (auto& tank : tanks) {
        if (!tank->getEnemyTankState()) continue; //已死亡不参与
        sf::FloatRect rect = tank->getEnemyTankSprite().getGlobalBounds();
        sf::FloatRect overlap;
        if (!rect.intersects(playerBounds, overlap)) continue; //没有重叠
        // 两个中心点的相对位置，决定敌方坦克往哪边退
        sf::Vector2f centerTank(rect.left + rect.width / 2.f, rect.top + rect.height / 2.f);
        sf::Vector2f centerPlayer(playerBounds.left + playerBounds.width / 2.f,
                                  playerBounds.top + playerBounds.height / 2.f);
        sf::Vector2f delta = centerTank - centerPlayer;
        sf::Vector2f push;
        // 沿重叠较小的那个轴把敌方坦克整体推出玩家（玩家不可移动，推的距离是完整重叠量）
        if (overlap.width < overlap.height) {
            float dist = overlap.width + 0.5f; //+0.5f 留一点间隙，避免贴边反复触发
            push = sf::Vector2f(delta.x >= 0.f ? dist : -dist, 0.f);
        } else {
            float dist = overlap.height + 0.5f;
            push = sf::Vector2f(0.f, delta.y >= 0.f ? dist : -dist);
        }
        // 两个中心完全重合时 delta 为零向量，给个默认方向防止卡死
        if (delta.x == 0.f && delta.y == 0.f) push = sf::Vector2f(1.f, 0.f);
        tank->pushBy(push, window);   // 把敌方坦克从玩家身上推开
        tank->setRandomDirection();   // 换方向，避免继续顶着玩家
    }
}

