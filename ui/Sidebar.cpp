#include "Sidebar.h"

#include <algorithm>
#include <fstream>

#include "ui/TextTexture.h"

namespace {

    // —— 信息栏纵向布局（像素）——
    // 从上到下三块：敌方坦克剩余数量 / 玩家生命值 / 玩家积分，
    // 最下面附击杀得分规则。数值都写在这里，调版面只改这一处。
    constexpr float LABEL_FONT = 42.f;      // 标签字号
    constexpr float NUMBER_FONT = 64.f;     // 数量/生命字号
    constexpr float SCORE_FONT = 88.f;      // 积分字号（最大，最显眼）
    constexpr float RULE_FONT = 34.f;       // 得分规则字号

    constexpr float LEVEL_FONT = 34.f;      // 关卡进度字号
    constexpr float LEVEL_Y = 40.f;         // 关卡进度 中心 y（相关信息栏最顶上一行）

    constexpr float ENEMY_LABEL_Y = 90.f;   // "敌方坦克" 中心 y
    constexpr float ENEMY_VALUE_Y = 200.f;  // 敌方剩余数量 中心 y
    constexpr float LIFE_LABEL_Y = 400.f;   // "玩家生命" 中心 y
    constexpr float LIFE_VALUE_Y = 510.f;   // 生命值 中心 y
    constexpr float SCORE_LABEL_Y = 710.f;  // "玩家积分" 中心 y
    constexpr float SCORE_VALUE_Y = 840.f;  // 积分 中心 y
    constexpr float SEPARATOR_Y = 980.f;    // 分隔线 y
    constexpr float RULE_LABEL_Y = 1040.f;  // "得分规则" 中心 y
    constexpr float RULE_LINE1_Y = 1120.f;  // 普通坦克 100 分
    constexpr float RULE_LINE2_Y = 1185.f;  // 精英坦克 300 分
    constexpr float RULE_LINE3_Y = 1250.f;  // 首领坦克 500 分

    constexpr float ICON_SCALE = 8.f;       // 图标放大倍数（素材是 7×7/7×8 像素画）
    constexpr float ICON_GAP = 18.f;        // 图标与数字之间的间距
    constexpr float DIGIT_GAP = 6.f;        // 相邻数字之间的间距（纹理已裁到墨迹边界）

    constexpr float CENTER_X = GameConfig::SIDEBAR_X + GameConfig::SIDEBAR_WIDTH / 2.f;

    const sf::Color LABEL_COLOR(165, 165, 165);  // 标签灰
    const sf::Color ENEMY_COLOR(235, 235, 235);  // 敌方剩余数量：白
    const sf::Color LIFE_COLOR(240, 150, 140);   // 生命值：偏红
    const sf::Color SCORE_COLOR(255, 214, 90);   // 积分：金黄

    // 图标素材是相对路径，CLion 默认工作目录是 cmake-build-debug，
    // 所以先用文件流探测，再回退到项目根目录（与 EnemyTank 的加载策略一致）
    bool loadTexture(sf::Texture& tex, const std::string& path) {
        auto readable = [](const std::string& p) {
            std::ifstream f(p, std::ios::binary);
            return f.good();
        };
        if (readable(path) && tex.loadFromFile(path)) return true;
        const std::string absPath = "D:/CLionProject/Tank/" + path;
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
    // —— 标签与规则说明：一次性生成纹理（整局只做一次）——
    enemyLabelTexture = makeTextTexture("敌方坦克", static_cast<unsigned int>(LABEL_FONT), LABEL_COLOR);
    lifeLabelTexture = makeTextTexture("玩家生命", static_cast<unsigned int>(LABEL_FONT), LABEL_COLOR);
    scoreLabelTexture = makeTextTexture("玩家积分", static_cast<unsigned int>(LABEL_FONT), LABEL_COLOR);
    ruleLabelTexture = makeTextTexture("得分规则", static_cast<unsigned int>(RULE_FONT), LABEL_COLOR);

    // —— 得分规则三行（字号小一点，颜色区分三档敌人）——
    legendTextures.push_back(makeTextTexture("普通坦克  100 分", static_cast<unsigned int>(RULE_FONT),
                                             sf::Color(200, 200, 200)));
    legendTextures.push_back(makeTextTexture("精英坦克  300 分", static_cast<unsigned int>(RULE_FONT),
                                             sf::Color(255, 214, 90)));
    legendTextures.push_back(makeTextTexture("首领坦克  500 分", static_cast<unsigned int>(RULE_FONT),
                                             sf::Color(232, 90, 80)));

    // —— 两套数字字形：小号用于数量/生命，大号用于积分 ——
    digitTextures = makeDigitTextures(static_cast<unsigned int>(NUMBER_FONT), sf::Color::White);
    std::vector<sf::Texture> bigDigits = makeDigitTextures(static_cast<unsigned int>(SCORE_FONT), sf::Color::White);
    // 积分用大号字形：直接追加在后面，下标 = 10 + 数字
    for (auto& t : bigDigits) digitTextures.push_back(std::move(t));

    // —— 图标 ——
    loadTexture(enemyIconTexture, "img/ui/eIcon.png");
    loadTexture(lifeIconTexture, "img/ui/pIcon.png");

    // —— 底色与分隔线 ——
    background.setSize(sf::Vector2f(GameConfig::SIDEBAR_WIDTH, GameConfig::WINDOW_HEIGHT));
    background.setPosition(sf::Vector2f(GameConfig::SIDEBAR_X, 0.f));
    background.setFillColor(sf::Color(16, 16, 16)); //比战场纯黑略亮一点，区分开

    separator.setSize(sf::Vector2f(GameConfig::SIDEBAR_WIDTH - 80.f, 3.f));
    separator.setPosition(sf::Vector2f(GameConfig::SIDEBAR_X + 40.f, SEPARATOR_Y));
    separator.setFillColor(sf::Color(70, 70, 70));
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
                             float centerY, const sf::Color& color) {
    const float iconW = static_cast<float>(icon.getSize().x) * ICON_SCALE;
    const float iconH = static_cast<float>(icon.getSize().y) * ICON_SCALE;
    const float numW = numberWidth(value);
    // 图标 + 数字作为一个整体水平居中
    const float leftX = CENTER_X - (iconW + ICON_GAP + numW) / 2.f;

    if (icon.getSize().x > 0 && icon.getSize().y > 0) {
        sprite.setTexture(icon, true); // 同上：不重置的话 7×7 图标会按上一张纹理的宽高绘制
        sprite.setColor(sf::Color::White);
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

void Sidebar::draw(sf::RenderTarget& target, int enemyRemaining, int playerHealth, int playerScore,
                   int level, int levelCount) {
    target.draw(background);

    // —— 关卡进度（信息栏最顶上那一行）——
    //    "敌方坦克"标签中心在 y=90、字号 42，文字顶边约 69；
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

    // —— 敌方坦克剩余数量 ——
    drawCentered(target, enemyLabelTexture, ENEMY_LABEL_Y, sf::Color::White);
    drawIconNumber(target, enemyIconTexture, enemyRemaining, ENEMY_VALUE_Y, ENEMY_COLOR);

    // —— 玩家生命值 ——
    drawCentered(target, lifeLabelTexture, LIFE_LABEL_Y, sf::Color::White);
    drawIconNumber(target, lifeIconTexture, playerHealth, LIFE_VALUE_Y, LIFE_COLOR);

    // —— 玩家积分 ——
    drawCentered(target, scoreLabelTexture, SCORE_LABEL_Y, sf::Color::White);
    drawNumberAt(target, playerScore, CENTER_X - numberWidth(playerScore, 10) / 2.f,
                 SCORE_VALUE_Y, SCORE_COLOR, 10); // 下标 10 起是大号字形

    // —— 得分规则 ——
    target.draw(separator);
    drawCentered(target, ruleLabelTexture, RULE_LABEL_Y, sf::Color::White);
    drawCentered(target, legendTextures[0], RULE_LINE1_Y, sf::Color::White);
    drawCentered(target, legendTextures[1], RULE_LINE2_Y, sf::Color::White);
    drawCentered(target, legendTextures[2], RULE_LINE3_Y, sf::Color::White);
}
