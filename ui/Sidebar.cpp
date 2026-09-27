#include "Sidebar.h"

#include <algorithm>
#include <fstream>

#include "ui/TextTexture.h"
#include "common/GamePaths.h"

namespace {

    // —— 信息栏纵向布局（像素）——
    // 三段式，从上到下：上段「敌方坦克」/ 中段「得分」/ 下段「玩家坦克」，
    // 段与段之间各压一条分隔线。数值都写在这里，调版面只改这一处。
    constexpr float LABEL_FONT = 42.f;      // 大标签字号（普通坦克 / 精英坦克 / 玩家积分）
    constexpr float NUMBER_FONT = 64.f;     // 数量字号
    constexpr float SCORE_FONT = 88.f;      // 积分字号（最大，最显眼）
    constexpr float RULE_FONT = 34.f;       // 得分规则字号
    constexpr float TITLE_FONT = 36.f;      // 区块标题字号（"玩家坦克"）
    constexpr float STAT_LABEL_FONT = 32.f; // 属性标签字号（要跟 3 位数值挤在同一行）
    constexpr float STAT_DIGIT_FONT = 48.f; // 属性数值字号（五行属性要塞进 1320 高的侧栏）
    constexpr float STAT_VALUE_GAP = 16.f;  // 标签与数值之间的固定间隙

    // —— 上段：关卡进度 + 敌方坦克 ——
    constexpr float LEVEL_FONT = 34.f;      // 关卡进度字号
    constexpr float LEVEL_Y = 40.f;         // 关卡进度 中心 y（相关信息栏最顶上一行）
    constexpr float ENEMY_LABEL_Y = 112.f;  // "普通坦克" 中心 y
    constexpr float ENEMY_VALUE_Y = 196.f;  // 普通坦克剩余数量 中心 y
    constexpr float ELITE_LABEL_Y = 342.f;  // "精英坦克" 中心 y
    constexpr float ELITE_VALUE_Y = 426.f;  // 精英坦克剩余数量 中心 y

    // —— 中段：得分 ——
    constexpr float SEP_TOP_Y = 500.f;      // 上段 / 中段 之间的分隔线
    constexpr float SCORE_LABEL_Y = 566.f;  // "玩家积分" 中心 y
    constexpr float SCORE_VALUE_Y = 678.f;  // 积分 中心 y
    constexpr float RULE_LABEL_Y = 786.f;   // "得分规则" 中心 y
    constexpr float RULE_LINE1_Y = 830.f;   // 普通坦克 100 分
    constexpr float RULE_LINE2_Y = 866.f;   // 精英坦克 500 分

    // —— 下段：玩家坦克属性 ——
    constexpr float SEP_MID_Y = 906.f;      // 中段 / 下段 之间的分隔线
    constexpr float PLAYER_TITLE_Y = 928.f; // "玩家坦克" 中心 y
    constexpr float STAT_ROW0_Y = 972.f;    // 第一行（生命值）中心 y
    constexpr float STAT_ROW_GAP = 50.f;    // 属性行距
    // 五行属性 = 972 / 1022 / 1072 / 1122 / 1172（多了"防御力"这一行），
    // 下面再排两行技能（Q / R），各带一条冷却进度条。窗口只有 1320 高，
    // 所以数值字号 56 → 48、行距 58 → 50：整段 ≈ 标题 44 + 属性 250 + 技能 104 < 414
    constexpr float SKILL_Q_ROW_Y = 1220.f; // "技能 Q" 行中心 y
    constexpr float SKILL_R_ROW_Y = 1276.f; // "技能 R" 行中心 y
    constexpr float SKILL_BAR_OFF = 20.f;   // 进度条相对行中心的下移量
    // 技能行左侧的图标：Q 用四角星（定身/眩晕）、R 用爆炸火花，都是现成像素素材
    constexpr float SKILL_ICON_H = 40.f;    // 图标显示高度
    constexpr float SKILL_ICON_X = GameConfig::SIDEBAR_X + 22.f;  // 图标左边界
    constexpr float SKILL_LABEL_X = GameConfig::SIDEBAR_X + 74.f; // 标签左边界（给图标让位）
    constexpr float SKILL_BAR_W = 262.f;
    constexpr float SKILL_BAR_H = 8.f;
    const sf::Color SKILL_READY_COLOR(120, 235, 140);  // 就绪（绿）
    const sf::Color SKILL_ACTIVE_COLOR(255, 214, 90);  // 发动中（金）
    const sf::Color SKILL_COOL_COLOR(150, 150, 156);   // 冷却中（灰）
    const sf::Color SKILL_LOCK_COLOR(110, 110, 116);   // 未解锁（暗灰）
    const sf::Color SKILL_CHARGE_COLOR(255, 150, 60);  // 蓄力中（橙，R 要按住 3 秒）
    constexpr float STAT_PAD = 34.f;
    constexpr float SKILL_BAR_X = GameConfig::SIDEBAR_X + STAT_PAD; // 技能 Q 进度条左边界        // 属性行左右留白
    constexpr float GLOW_SECONDS = 1.5f;    // 拾取道具后属性数值的高亮时长

    constexpr float ICON_SCALE = 8.f;       // 图标放大倍数（素材是 7×7/7×8 像素画）
    constexpr float ICON_GAP = 18.f;        // 图标与数字之间的间距
    constexpr float DIGIT_GAP = 6.f;        // 相邻数字之间的间距（纹理已裁到墨迹边界）

    constexpr float CENTER_X = GameConfig::SIDEBAR_X + GameConfig::SIDEBAR_WIDTH / 2.f;
    constexpr float STAT_LABEL_X = GameConfig::SIDEBAR_X + STAT_PAD;
    // 属性数值用的字形下标起点：前 0~9 是小号(64px)，10~19 是积分大号(88px)，
    // 20~29 是本段的中号(56px)。三套字形拼在同一个 vector 里，靠下标区分。
    constexpr size_t STAT_DIGIT_BASE = 20;

    const sf::Color LABEL_COLOR(165, 165, 165);     // 标签灰
    const sf::Color ENEMY_COLOR(235, 235, 235);     // 普通坦克剩余数量：白
    const sf::Color ELITE_COLOR(90, 230, 110);      // 精英坦克剩余数量：绿（和场上的绿色精英坦克同色系）
    const sf::Color SCORE_COLOR(255, 214, 90);      // 积分：金黄
    const sf::Color LIFE_COLOR(240, 150, 140);      // 生命值：偏红
    const sf::Color DAMAGE_COLOR(255, 165, 90);     // 攻击力：橙
    const sf::Color SPEED_COLOR(140, 230, 140);     // 移动速度：绿
    const sf::Color FIRERATE_COLOR(140, 200, 255);  // 攻击速度：淡蓝
    const sf::Color DEFENSE_COLOR(195, 175, 240);   // 防御力：淡紫（与攻速的淡蓝拉开）
    const sf::Color GLOW_COLOR(255, 240, 120);      // 刚拾取时高亮：亮黄

    // 图标素材是相对路径，CLion 默认工作目录是 cmake-build-debug，
    // 所以先用文件流探测，再回退到项目根目录（与 EnemyTank 的加载策略一致）
    bool loadTexture(sf::Texture& tex, const std::string& path) {
        auto readable = [](const std::string& p) {
            std::ifstream f(p, std::ios::binary);
            return f.good();
        };
        if (readable(path) && tex.loadFromFile(path)) return true;
        const std::string absPath = GamePaths::resolve(path);
        return readable(absPath) && tex.loadFromFile(absPath);
    }

    // 把文字纹理裁到"墨迹边界"（alpha>0 的最小外接矩形）。
    // GDI+ 测出来的尺寸包含字符两侧的留白，直接拼接数字会得到"2 0"这种大间隙；
    // 裁掉空白后，字与字的间距全部由 DIGIT_GAP 统一控制，数字才紧凑好看。
    sf::Texture cropToInk(const sf::Texture& src) {
        const sf::Image img = src.copyToImage();
        const sf::Vector2u size = img.getSize();
        if (size.x == 0 || size.y == 0) return src;
        unsigned minX = size.x, minY = size.y, maxX = 0, maxY = 0;
        bool any = false;
        for (unsigned y = 0; y < size.y; ++y) {
            for (unsigned x = 0; x < size.x; ++x) {
                if (img.getPixel(x, y).a == 0) continue;
                any = true;
                minX = std::min(minX, x);
                minY = std::min(minY, y);
                maxX = std::max(maxX, x);
                maxY = std::max(maxY, y);
            }
        }
        if (!any) return src; // 全透明（空纹理）就原样返回
        const unsigned w = maxX - minX + 1;
        const unsigned h = maxY - minY + 1;
        sf::Image cropped;
        cropped.create(w, h, sf::Color::Transparent);
        cropped.copy(img, 0, 0, sf::IntRect(static_cast<int>(minX), static_cast<int>(minY),
                                            static_cast<int>(w), static_cast<int>(h)));
        sf::Texture tex;
        if (!tex.loadFromImage(cropped)) return src;
        tex.setSmooth(true);
        return tex;
    }

} // namespace

std::vector<sf::Texture> Sidebar::makeDigitTextures(unsigned int fontSize, const sf::Color& color) {
    std::vector<sf::Texture> digits;
    digits.reserve(10);
    for (int d = 0; d <= 9; ++d) {
        digits.push_back(cropToInk(makeTextTexture(std::to_string(d), fontSize, color)));
    }
    return digits;
}

Sidebar::Sidebar() {
    // —— 上段：敌方坦克 ——
    enemyLabelTexture = makeTextTexture("普通坦克", static_cast<unsigned int>(LABEL_FONT), LABEL_COLOR);
    eliteLabelTexture = makeTextTexture("精英坦克", static_cast<unsigned int>(LABEL_FONT), LABEL_COLOR);

    // —— 中段：得分 ——
    scoreLabelTexture = makeTextTexture("玩家积分", static_cast<unsigned int>(LABEL_FONT), LABEL_COLOR);
    ruleLabelTexture = makeTextTexture("得分规则", static_cast<unsigned int>(RULE_FONT), LABEL_COLOR);
    // 两行（颜色和场上对应的坦克一致，便于对号入座）
    legendTextures.push_back(makeTextTexture("普通坦克  100 分", static_cast<unsigned int>(RULE_FONT),
                                             sf::Color(200, 200, 200)));
    legendTextures.push_back(makeTextTexture("精英坦克  500 分", static_cast<unsigned int>(RULE_FONT),
                                             sf::Color(90, 230, 110)));

    // —— 下段：玩家坦克（区块标题 + 四行属性标签）——
    playerTitleTexture = makeTextTexture("玩家坦克", static_cast<unsigned int>(TITLE_FONT), SCORE_COLOR);
    statLabelTextures[STAT_HEALTH] = makeTextTexture("生命值", static_cast<unsigned int>(STAT_LABEL_FONT),
                                                     LABEL_COLOR);
    statLabelTextures[STAT_DEFENSE] = makeTextTexture("防御力", static_cast<unsigned int>(STAT_LABEL_FONT),
                                                      LABEL_COLOR);
    statLabelTextures[STAT_DAMAGE] = makeTextTexture("攻击力", static_cast<unsigned int>(STAT_LABEL_FONT),
                                                     LABEL_COLOR);
    statLabelTextures[STAT_MOVE_SPEED] = makeTextTexture("移动速度",
                                                         static_cast<unsigned int>(STAT_LABEL_FONT),
                                                         LABEL_COLOR);
    statLabelTextures[STAT_FIRE_RATE] = makeTextTexture("攻击速度",
                                                        static_cast<unsigned int>(STAT_LABEL_FONT),
                                                        LABEL_COLOR);

    // —— 两套数字字形：小号用于数量/属性，大号用于积分 ——
    digitTextures = makeDigitTextures(static_cast<unsigned int>(NUMBER_FONT), sf::Color::White);
    std::vector<sf::Texture> bigDigits = makeDigitTextures(static_cast<unsigned int>(SCORE_FONT), sf::Color::White);
    // 积分用大号字形：直接追加在后面，下标 = 10 + 数字
    for (auto& t : bigDigits) digitTextures.push_back(std::move(t));
    // 第三套：下段属性数值用的中号字形（下标 20~29）
    std::vector<sf::Texture> midDigits =
            makeDigitTextures(static_cast<unsigned int>(STAT_DIGIT_FONT), sf::Color::White);
    for (auto& t : midDigits) digitTextures.push_back(std::move(t));

    // —— 敌方坦克小图标 ——
    loadTexture(enemyIconTexture, "img/ui/eIcon.png");
    // —— 技能图标：Q = 四角星（star2，13×13），R = 爆炸火花（boom1_3，16×16）——
    loadTexture(skillQIconTexture, "img/effect/star/star2.png");
    loadTexture(skillRIconTexture, "img/effect/boom/boom1/boom1_3.png");

    // —— 底色与两条分隔线 ——
    background.setSize(sf::Vector2f(GameConfig::SIDEBAR_WIDTH, GameConfig::WINDOW_HEIGHT));
    background.setPosition(sf::Vector2f(GameConfig::SIDEBAR_X, 0.f));
    background.setFillColor(sf::Color(16, 16, 16)); //比战场纯黑略亮一点，区分开

    const sf::Vector2f sepSize(GameConfig::SIDEBAR_WIDTH - 80.f, 3.f);
    separatorTop.setSize(sepSize);
    separatorTop.setPosition(sf::Vector2f(GameConfig::SIDEBAR_X + 40.f, SEP_TOP_Y));
    separatorTop.setFillColor(sf::Color(70, 70, 70));

    separatorMid.setSize(sepSize);
    separatorMid.setPosition(sf::Vector2f(GameConfig::SIDEBAR_X + 40.f, SEP_MID_Y));
    separatorMid.setFillColor(sf::Color(70, 70, 70));

    // —— 技能 Q 那一行 ——
    skillLabelTexture = makeTextTexture("技能 Q", 32, sf::Color(200, 200, 205));
    skillRLabelTexture = makeTextTexture("技能 R", 32, sf::Color(200, 200, 205));
    renderedSkillStates[0].clear();
    renderedSkillStates[1].clear();
    skillBarBg.setFillColor(sf::Color(44, 44, 48));
    skillBarFill.setFillColor(sf::Color(120, 190, 235));
}

float Sidebar::numberWidth(int value, size_t base) const {
    const std::string text = std::to_string(value < 0 ? 0 : value);
    float w = 0.f;
    for (size_t i = 0; i < text.size(); ++i) {
        const size_t idx = base + static_cast<size_t>(text[i] - '0');
        if (idx >= digitTextures.size()) continue;
        if (i > 0) w += DIGIT_GAP;
        w += static_cast<float>(digitTextures[idx].getSize().x);
    }
    return w;
}

void Sidebar::drawNumberAt(sf::RenderTarget& target, int value, float leftX, float centerY,
                           const sf::Color& color, size_t base) {
    const std::string text = std::to_string(value < 0 ? 0 : value);
    float x = leftX;
    for (size_t i = 0; i < text.size(); ++i) {
        const size_t idx = base + static_cast<size_t>(text[i] - '0');
        if (idx >= digitTextures.size()) continue;
        if (i > 0) x += DIGIT_GAP; // 数字之间留一点缝（无间隔时两位数会糊在一起）
        const sf::Texture& tex = digitTextures[idx];
        // resetRect=true：必须重置纹理矩形，否则精灵会沿用上一张纹理的尺寸
        // （曾经因此把 7×7 的图标按上一张文字纹理的宽高画成一大块色块）
        sprite.setTexture(tex, true);
        sprite.setColor(color);
        sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(tex.getSize().y) / 2.f));
        sprite.setPosition(sf::Vector2f(x, centerY));
        sprite.setScale(sf::Vector2f(1.f, 1.f));
        target.draw(sprite);
        x += static_cast<float>(tex.getSize().x);
    }
}

void Sidebar::drawIconNumber(sf::RenderTarget& target, const sf::Texture& icon, int value,
                             float centerY, const sf::Color& color, const sf::Color& iconTint) {
    const float iconW = static_cast<float>(icon.getSize().x) * ICON_SCALE;
    const float iconH = static_cast<float>(icon.getSize().y) * ICON_SCALE;
    const float numW = numberWidth(value);
    // 图标 + 数字作为一个整体水平居中
    const float leftX = CENTER_X - (iconW + ICON_GAP + numW) / 2.f;

    if (icon.getSize().x > 0 && icon.getSize().y > 0) {
        sprite.setTexture(icon, true); // 同上：不重置的话 7×7 图标会按上一张纹理的宽高绘制
        sprite.setColor(iconTint);
        // 必须重置原点：drawNumberAt 为了垂直居中会把 origin 设成 (0, 字高/2)，
        // 不重置的话图标会被整体上移一个字高（道具图标就因此整排画到框外过）
        sprite.setOrigin(sf::Vector2f(0.f, 0.f));
        sprite.setScale(sf::Vector2f(ICON_SCALE, ICON_SCALE));
        sprite.setPosition(sf::Vector2f(leftX, centerY - iconH / 2.f));
        target.draw(sprite);
    }
    drawNumberAt(target, value, leftX + iconW + ICON_GAP, centerY, color);
}

void Sidebar::drawCentered(sf::RenderTarget& target, const sf::Texture& texture,
                           float centerY, const sf::Color& color) {
    if (texture.getSize().x == 0 || texture.getSize().y == 0) return;
    sprite.setTexture(texture, true); // 同上：每次换纹理都要重置纹理矩形
    sprite.setColor(color);
    sprite.setScale(sf::Vector2f(1.f, 1.f));
    sprite.setOrigin(sf::Vector2f(static_cast<float>(texture.getSize().x) / 2.f,
                                  static_cast<float>(texture.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(CENTER_X, centerY));
    target.draw(sprite);
}

void Sidebar::drawStatRow(sf::RenderTarget& target, const sf::Texture& label, int value,
                          float centerY, const sf::Color& color) {
    // 标签靠左。同样要显式重置原点/缩放/颜色：sprite 是本类的共享成员，
    // 上一次 drawCentered 会把 origin 设成纹理中心、drawNumberAt 会设成 (0, 字高/2)。
    float labelW = 0.f;
    if (label.getSize().x > 0 && label.getSize().y > 0) {
        labelW = static_cast<float>(label.getSize().x);
        sprite.setTexture(label, true);
        sprite.setColor(sf::Color::White);
        sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(label.getSize().y) / 2.f));
        sprite.setScale(sf::Vector2f(1.f, 1.f));
        sprite.setPosition(sf::Vector2f(STAT_LABEL_X, centerY));
        target.draw(sprite);
    }
    // 数值紧贴标签右侧（固定间隙）：侧栏只有 330px 宽，
    // 「移动速度 + 500」这种最长的组合用右对齐会跟标签贴死、看起来连成一串。
    drawNumberAt(target, value, STAT_LABEL_X + labelW + STAT_VALUE_GAP, centerY, color,
                 STAT_DIGIT_BASE);
}

void Sidebar::drawSkillRow(sf::RenderTarget& target, int slot, const sf::Texture& icon,
                          const sf::Texture& label, float rowY, bool unlocked,
                          float cooldownLeft, bool active, float cooldownTotal,
                          float chargeRatio) {
    // ① 图标：按统一高度等比缩放，垂直居中于本行（未解锁时压暗，一眼看出还没拿到）
    if (icon.getSize().x > 0 && icon.getSize().y > 0) {
        const float k = SKILL_ICON_H / static_cast<float>(icon.getSize().y);
        sprite.setTexture(icon, true);
        sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(icon.getSize().y) / 2.f));
        sprite.setScale(sf::Vector2f(k, k));
        sprite.setPosition(sf::Vector2f(SKILL_ICON_X, rowY));
        sprite.setColor(unlocked ? sf::Color::White : sf::Color(105, 105, 112));
        target.draw(sprite);
        sprite.setColor(sf::Color::White);
        sprite.setScale(sf::Vector2f(1.f, 1.f));
    }

    float labelW = 0.f;
    if (label.getSize().x > 0) {
        labelW = static_cast<float>(label.getSize().x);
        sprite.setTexture(label, true);
        sprite.setColor(sf::Color::White);
        sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(label.getSize().y) / 2.f));
        sprite.setScale(sf::Vector2f(1.f, 1.f));
        sprite.setPosition(sf::Vector2f(SKILL_LABEL_X, rowY));
        target.draw(sprite);
    }

    // 状态文字：冷却按**整秒**显示 —— 这样每秒最多重建一次纹理，
    // 不会每帧都去调 GDI+（那会把帧率拖垮）
    std::string state;
    sf::Color color;
    if (!unlocked) {
        state = "未解锁";
        color = SKILL_LOCK_COLOR;
    } else if (chargeRatio > 0.f) {
        // R 正在蓄力：按住不放，条子涨满才发动（中途被打中会被打断）
        state = "蓄力中";
        color = SKILL_CHARGE_COLOR;
    } else if (active) {
        state = "发动中";
        color = SKILL_ACTIVE_COLOR;
    } else if (cooldownLeft > 0.f) {
        state = "冷却 " + std::to_string(static_cast<int>(cooldownLeft + 0.999f)) + "s";
        color = SKILL_COOL_COLOR;
    } else {
        state = "就绪";
        color = SKILL_READY_COLOR;
    }
    sf::Texture& stateTex = skillStateTextures[slot];
    std::string& cached = renderedSkillStates[slot];
    if (state != cached) {
        stateTex = makeTextTexture(state, 32, color);
        cached = state;
    }
    if (stateTex.getSize().x > 0) {
        sprite.setTexture(stateTex, true);
        sprite.setColor(sf::Color::White);
        sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(stateTex.getSize().y) / 2.f));
        sprite.setScale(sf::Vector2f(1.f, 1.f));
        sprite.setPosition(sf::Vector2f(SKILL_LABEL_X + labelW + STAT_VALUE_GAP, rowY));
        target.draw(sprite);
    }

    // 进度条：纯矩形，不涉及纹理重建。
    //  · 蓄力中 → 橙色，涨满即发动（R）
    //  · 冷却中 → 蓝色，涨满即就绪（Q / R 通用）
    if (unlocked && (chargeRatio > 0.f || cooldownLeft > 0.f)) {
        const bool charging = (chargeRatio > 0.f);
        float ratio = charging
                      ? chargeRatio
                      : 1.f - cooldownLeft / cooldownTotal; // 冷却总时长随机型变（PlayerBuild）
        if (ratio < 0.f) ratio = 0.f;
        if (ratio > 1.f) ratio = 1.f;
        skillBarFill.setFillColor(charging ? SKILL_CHARGE_COLOR : sf::Color(120, 190, 235));
        const float barY = rowY + SKILL_BAR_OFF;
        skillBarBg.setSize(sf::Vector2f(SKILL_BAR_W, SKILL_BAR_H));
        skillBarBg.setPosition(SKILL_BAR_X, barY);
        target.draw(skillBarBg);
        skillBarFill.setSize(sf::Vector2f(SKILL_BAR_W * ratio, SKILL_BAR_H));
        skillBarFill.setPosition(SKILL_BAR_X, barY);
        target.draw(skillBarFill);
    }
}

void Sidebar::update(float dt) {
    for (float& t : propGlow) {
        if (t > 0.f) {
            t -= dt;
            if (t < 0.f) t = 0.f;
        }
    }
}

void Sidebar::notePickup(int kind) {
    if (kind >= 0 && kind < PropKind::Count) {
        propGlow[static_cast<size_t>(kind)] = GLOW_SECONDS;
    }
}

void Sidebar::draw(sf::RenderTarget& target, int enemyRemaining, int eliteRemaining,
                   int playerHealth, int playerScore, int level, int levelCount,
                   const PlayerBuff& buff,
                   bool qUnlocked, float qCooldownLeft, bool qActive, float qCooldownTotal,
                   bool rUnlocked, float rCooldownLeft, float rCooldownTotal,
                   float rChargeRatio, int playerDefense) {
    target.draw(background);

    // ==================== 上段：敌方坦克 ====================
    // —— 关卡进度（信息栏最顶上那一行）——
    //    "普通坦克"标签中心在 y=112、字号 42，文字顶边约 91；
    //    这一行中心 40、字号 34，占 23~57，正好挤在它上面不打架
    if (level > 0 && levelCount > 0) {
        if (level != renderedLevel) {
            levelTexture = makeTextTexture(
                    "第 " + std::to_string(level) + " 关 / 共 " + std::to_string(levelCount) + " 关",
                    static_cast<unsigned int>(LEVEL_FONT), SCORE_COLOR);
            renderedLevel = level;
        }
        drawCentered(target, levelTexture, LEVEL_Y, sf::Color::White);
    }

    // —— 普通坦克剩余数量 ——
    drawCentered(target, enemyLabelTexture, ENEMY_LABEL_Y, sf::Color::White);
    drawIconNumber(target, enemyIconTexture, enemyRemaining, ENEMY_VALUE_Y, ENEMY_COLOR);

    // —— 精英坦克剩余数量（图标也染绿，和场上的绿色精英坦克对得上）——
    drawCentered(target, eliteLabelTexture, ELITE_LABEL_Y, sf::Color::White);
    drawIconNumber(target, enemyIconTexture, eliteRemaining, ELITE_VALUE_Y, ELITE_COLOR, ELITE_COLOR);

    target.draw(separatorTop);

    // ==================== 中段：得分 ====================
    // —— 玩家积分 ——
    drawCentered(target, scoreLabelTexture, SCORE_LABEL_Y, sf::Color::White);
    drawNumberAt(target, playerScore, CENTER_X - numberWidth(playerScore, 10) / 2.f,
                 SCORE_VALUE_Y, SCORE_COLOR, 10); // 下标 10 起是大号字形

    // —— 得分规则 ——
    drawCentered(target, ruleLabelTexture, RULE_LABEL_Y, sf::Color::White);
    drawCentered(target, legendTextures[0], RULE_LINE1_Y, sf::Color::White);
    drawCentered(target, legendTextures[1], RULE_LINE2_Y, sf::Color::White);

    target.draw(separatorMid);

    // ==================== 下段：玩家坦克 ====================
    drawCentered(target, playerTitleTexture, PLAYER_TITLE_Y, sf::Color::White);

    // 显示的是**实际数值**（吃到道具当场变大）：
    //   攻击力   = 单发伤害（基础 1，每级 +1）
    //   移动速度 = 像素/秒（基础 500，每级 +50）
    //   攻击速度 = 每秒发数（射击间隔的倒数，基础 4 发/秒）
    //   防御力   = 受伤减免（受伤 = 攻击 - 防御，最低 1 点）
    const int values[STAT_COUNT] = {
            playerHealth,
            playerDefense,
            buff.bulletDamage(),
            static_cast<int>(buff.moveSpeed()),
            static_cast<int>(1.f / buff.fireInterval() + 0.5f),
    };
    const sf::Color colors[STAT_COUNT] = {LIFE_COLOR, DEFENSE_COLOR, DAMAGE_COLOR,
                                          SPEED_COLOR, FIRERATE_COLOR};
    // 道具种类 → 属性行：刚吃到的那一种，对应行的数值亮 1.5 秒，让玩家知道加了哪项。
    // 「防御力」没有对应道具（道具和机型加成都会涨它，但没有单独的防御道具），记 -1 跳过高亮
    const int kinds[STAT_COUNT] = {
            static_cast<int>(PropKind::Health), -1,
            static_cast<int>(PropKind::Damage), static_cast<int>(PropKind::MoveSpeed),
            static_cast<int>(PropKind::FireRate),
    };
    for (int i = 0; i < STAT_COUNT; ++i) {
        const float rowY = STAT_ROW0_Y + STAT_ROW_GAP * static_cast<float>(i);
        const bool glow = (kinds[i] >= 0) &&
                          propGlow[static_cast<size_t>(kinds[i])] > 0.f;
        drawStatRow(target, statLabelTextures[i], values[i], rowY, glow ? GLOW_COLOR : colors[i]);
    }

    // 最后一行：技能 Q（未解锁 / 就绪 / 发动中 / 冷却 Ns + 进度条）
    drawSkillRow(target, 0, skillQIconTexture, skillLabelTexture, SKILL_Q_ROW_Y, qUnlocked,
                 qCooldownLeft, qActive, qCooldownTotal);
    drawSkillRow(target, 1, skillRIconTexture, skillRLabelTexture, SKILL_R_ROW_Y, rUnlocked,
                 rCooldownLeft, false, rCooldownTotal, rChargeRatio); // R 没有"发动中"，但有"蓄力中"
}
