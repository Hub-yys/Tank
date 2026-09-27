#ifndef TANK_SIDEBAR_H
#define TANK_SIDEBAR_H

#include <SFML/Graphics.hpp>
#include <array>
#include <string>
#include <vector>

#include "common/GameConfig.h"
#include "prop/Prop.h"

/**
 * 功能: 游戏右侧信息栏，按「敌方 / 得分 / 玩家」三段从上到下排布：
 *         上段 —— 关卡进度 + 敌方坦克数量（普通 / 精英各自独立计数）
 *         中段 —— 玩家积分 + 击杀得分规则
 *         下段 —— 玩家坦克属性（生命值 / 攻击力 / 移动速度 / 攻击速度）
 *       下段四项显示的是**实际数值**（攻击力=单发伤害、移动速度=像素/秒、
 *       攻击速度=每秒发数），吃到道具后数值当场变大，一眼能看出加成。
 *
 *       信息栏固定在场地右边框外侧（x 从 GameConfig::SIDEBAR_X 起，
 *       宽 GameConfig::SIDEBAR_WIDTH，高度与窗口一致），坦克和子弹进不来。
 *
 *       文字用 GDI+ 预生成纹理（SFML 2.6.1 渲染中文有缺陷，见 TextTexture.h）；
 *       数字额外用 0~9 十张字形纹理拼接绘制 —— 分值每帧都在变，
 *       如果每次变化都重新渲染文字纹理，GDI+ 的开销会拖慢帧率。
 * 作者: yys
 */
class Sidebar {

public:
    /**
     * 功能: 初始化信息栏：生成标签/提示文字纹理与 0~9 字形纹理，加载图标
     *       （GDI+ 渲染较慢，整局游戏只构造一次，放在主循环外）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    Sidebar();

    /**
     * 功能: 绘制信息栏（场地右边框外侧的整条区域）
     * 参数: target 渲染目标; enemyRemaining 普通坦克剩余数量;
     *       eliteRemaining 精英坦克剩余数量（两类各自独立计数）;
     *       playerHealth 玩家生命值; playerScore 玩家积分;
     *       level 当前关卡序号（1 起，传 0 表示不显示关卡行）;
     *       levelCount 关卡总数;
     *       buff 玩家当前增益 —— 下段三项属性（攻击力/移速/攻速）由它换算;
     *       qUnlocked 技能 Q 是否已解锁（买下第一台新机型才有）;
     *       qCooldownLeft 技能 Q 剩余冷却（秒，0=就绪）;
     *       qActive 技能 Q 此刻是否正在生效（定身/减速中）
     *       qCooldownTotal Q 的冷却总时长（机型Ⅴ会缩短，进度条按比例算）
     *       rUnlocked / rCooldownLeft / rCooldownTotal 大招 R 的对应项（R 是瞬发）
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderTarget& target, int enemyRemaining, int eliteRemaining,
              int playerHealth, int playerScore, int level = 0, int levelCount = 0,
              const PlayerBuff& buff = PlayerBuff(), bool qUnlocked = false,
              float qCooldownLeft = 0.f, bool qActive = false, float qCooldownTotal = 15.f,
              bool rUnlocked = false, float rCooldownLeft = 0.f, float rCooldownTotal = 60.f,
              float rChargeRatio = 0.f, int playerDefense = 0);

    /**
     * 功能: 推进属性行的高亮倒计时（拾取道具后对应行亮 1.5 秒）
     * 参数: dt 帧间隔（秒）
     * 返回: void
     * 作者: yys
    **/
    void update(float dt);

    /**
     * 功能: 记一次拾取：对应属性行的数值高亮 1.5 秒，提示玩家刚吃到的是哪一种
     * 参数: kind 道具种类（PropKind::Type）
     * 返回: void
     * 作者: yys
    **/
    void notePickup(int kind);

private:
    // 下段「玩家坦克」四行属性，从上到下
    enum StatRow {
        STAT_HEALTH = 0,   // 生命值
        STAT_DEFENSE,      // 防御力（受伤 = 攻击 - 防御，最低 1 点）
        STAT_DAMAGE,       // 攻击力（单发伤害）
        STAT_MOVE_SPEED,   // 移动速度（像素/秒）
        STAT_FIRE_RATE,    // 攻击速度（发/秒）
        STAT_COUNT
    };

    sf::Texture enemyLabelTexture;   // "普通坦克"
    sf::Texture eliteLabelTexture;   // "精英坦克"
    sf::Texture scoreLabelTexture;   // "玩家积分"
    sf::Texture ruleLabelTexture;    // "得分规则"
    sf::Texture playerTitleTexture;  // "玩家坦克"（下段区块标题）
    sf::Texture statLabelTextures[STAT_COUNT]; // "生命值"/"攻击力"/"移动速度"/"攻击速度"
    sf::Texture skillQIconTexture;   // 技能 Q 的图标（四角星：定身 / 眩晕）
    sf::Texture skillRIconTexture;   // 技能 R 的图标（爆炸火花：全屏轰炸）
    sf::Texture skillLabelTexture;   // "技能 Q"
    sf::Texture skillRLabelTexture;  // "技能 R"
    // 状态文字纹理按槽位分开存：Q 和 R 若共用一个缓存，
    // 两行各画一次会互相把纹理覆盖掉（第一行画完后纹理已被第二行换掉）
    sf::Texture skillStateTextures[2];   // [0]=Q  [1]=R
    std::string renderedSkillStates[2];  // 两张纹理各自对应的文字

    sf::Texture enemyIconTexture;    // img/ui/eIcon.png（敌方坦克小图标）

    std::vector<sf::Texture> digitTextures;  // 0~9 小号字形；下标 10~19 是大号（积分用）
    std::vector<sf::Texture> legendTextures; // 得分规则那一行

    // —— 关卡进度（信息栏最顶部一行）——
    sf::Texture levelTexture;   // "第 N 关 / 共 M 关"
    int renderedLevel = -1;     // 上面那张纹理对应的关卡号（变化才重建，GDI+ 渲染不便宜）

    // 各道具拾取后的高亮剩余时间（按 PropKind 下标存，绘制时映射到对应属性行）
    std::array<float, PropKind::Count> propGlow{};

    sf::RectangleShape background;    // 信息栏底色（比纯黑略亮，和战场区分开）
    sf::RectangleShape separatorTop;  // 敌方段 / 得分段 之间的分隔线
    sf::RectangleShape separatorMid;  // 得分段 / 玩家段 之间的分隔线
    sf::RectangleShape skillBarBg;    // 技能 Q 冷却进度条（底）
    sf::RectangleShape skillBarFill;  // 技能 Q 冷却进度条（已恢复的部分）
    sf::Sprite sprite;                // 复用同一个精灵绘制各纹理

    /**
     * 功能: 生成 0~9 十张数字字形纹理（同字号同颜色，便于拼接任意数值）
     * 参数: fontSize 字号(像素); color 颜色
     * 返回: std::vector<sf::Texture> 下标即数字本身
     * 作者: yys
    **/
    static std::vector<sf::Texture> makeDigitTextures(unsigned int fontSize, const sf::Color& color);

    /**
     * 功能: 计算一个整数用数字纹理拼出来的总宽度（像素）
     * 参数: value 数值（负数按 0 算）; base 字形起始下标（0=小号，10=大号）
     * 返回: float 总宽度
     * 作者: yys
    **/
    float numberWidth(int value, size_t base = 0) const;

    /**
     * 功能: 以左对齐方式绘制一个整数（逐位拼接数字纹理）
     * 参数: target 渲染目标; value 数值; leftX 左边起始 x;
     *       centerY 垂直中心 y; color 文字颜色（给白色字形染色）;
     *       base 字形起始下标（0=小号，10=大号）
     * 返回: void
     * 作者: yys
    **/
    void drawNumberAt(sf::RenderTarget& target, int value, float leftX, float centerY,
                      const sf::Color& color, size_t base = 0);

    /**
     * 功能: 绘制「小图标 + 数字」一行，整体在信息栏内水平居中
     * 参数: target 渲染目标; icon 图标纹理; value 数值; centerY 垂直中心 y;
     *       color 数字颜色
     * 返回: void
     * 作者: yys
    **/
    void drawIconNumber(sf::RenderTarget& target, const sf::Texture& icon, int value,
                        float centerY, const sf::Color& color,
                        const sf::Color& iconTint = sf::Color::White);

    /**
     * 功能: 绘制一行居中文字（标签/规则说明）
     * 参数: target 渲染目标; texture 文字纹理; centerY 垂直中心 y; color 染色
     * 返回: void
     * 作者: yys
    **/
    void drawCentered(sf::RenderTarget& target, const sf::Texture& texture,
                      float centerY, const sf::Color& color);

    /**
     * 功能: 绘制下段的一行「标签靠左 + 数值靠右」的玩家属性
     * 参数: target 渲染目标; label 属性标签纹理; value 数值; centerY 该行中心 y;
     *       color 数值颜色
     * 返回: void
     * 作者: yys
    **/
    void drawStatRow(sf::RenderTarget& target, const sf::Texture& label, int value,
                     float centerY, const sf::Color& color);

    /**
     * 功能: 画下段最后一行「技能 Q」：状态文字 + 冷却进度条
     * 参数: target 渲染目标; unlocked 是否已解锁;
     *       cooldownLeft 剩余冷却（秒，0=就绪）; active 是否正在生效
     * 返回: void
     * 作者: yys
    **/
    void drawSkillRow(sf::RenderTarget& target, int slot, const sf::Texture& icon,
                      const sf::Texture& label, float rowY, bool unlocked,
                      float cooldownLeft, bool active, float cooldownTotal,
                      float chargeRatio = 0.f);
};

#endif //TANK_SIDEBAR_H
