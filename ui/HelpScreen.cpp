#include "HelpScreen.h"

#include <utility>

#include "common/GameConfig.h"
#include "ui/TextTexture.h"
#include "ui/ViewUtil.h"

namespace {

    // 窗口尺寸统一走 GameConfig（全屏切换后逻辑坐标不变，这里取一次即可）
    constexpr float WINDOW_W = static_cast<float>(GameConfig::WINDOW_WIDTH);
    constexpr float WINDOW_H = static_cast<float>(GameConfig::WINDOW_HEIGHT);

    const sf::Color TITLE_COLOR(255, 214, 90);   // 标题金黄
    const sf::Color LABEL_COLOR(255, 214, 90);   // 键位 / 词条（金）
    const sf::Color TEXT_COLOR(226, 226, 230);   // 说明（浅灰白）
    const sf::Color DIM_TAB(130, 130, 138);      // 未选中的页签
    const sf::Color TAB_BG(26, 26, 30);
    const sf::Color TAB_BG_SEL(58, 46, 20);
    const sf::Color HINT_COLOR(150, 150, 156);

    // —— 第 1 页：操作 ——
    const std::vector<std::pair<std::string, std::string>> OP_ROWS = {
            {"W A S D",             "移动坦克（方向键不控制坦克）"},
            {"J",                   "开火，射速受「攻击速度」影响"},
            {"Q",                   "技能 Q：定住普通坦克、减速精英与超级（机型Ⅱ 解锁，冷却 30 秒）"},
            {"按住 R 3 秒",         "大招 R：全屏轰炸（机型Ⅳ 解锁，冷却 60 秒）"},
            {"Esc",                 "暂停菜单：保存并退出 / 退出游戏"},
            {"回车 / 空格",         "菜单确认；商店里 = 购买并继续下一关"},
            {"数字键 / Backspace",  "商店里直接输入购买数量 / 删掉一位"},
            {"F1 / F2",             "调试用：F1 跳过本关，F2 清场（照常计分）"},
    };

    // —— 第 2 页：玩法 ——
    const std::vector<std::pair<std::string, std::string>> RULE_ROWS = {
            {"目标",     "打光本关的普通坦克与精英坦克即过关，一共 15 关"},
            {"失败",     "基地被打爆，或者自己的子弹打中了自家基地"},
            {"普通坦克", "血 2 / 攻 1 / 防 0，与机型Ⅰ 同底子，击毁 100 分"},
            {"精英坦克", "第 3 关起登场，攻 2 / 防 1，击毁 500 分"},
            {"超级坦克", "第 10 关起登场，红色、属性为精英 2 倍（1000 分），只能减速不能定身"},
            {"道具",     "每 30 秒随机刷一种，7 秒不捡就消失（刷新次数不减）"},
            {"积分商店", "每关打完开启（最后一关后不开）：买机型 / 生命 / 攻击 / 移速 / 攻速"},
            {"机型",     "Ⅰ→Ⅴ 逐档解锁，只能一档一档买；每档全属性 +1 级，机型Ⅴ +2 级"},
            {"地形",     "砖墙两发破 / 石头 3 耐久 / 冰面打滑 / 草地遮挡 / 水挡车不挡子弹"},
            {"伤害",     "伤害 = 攻击力 − 防御力（最低 1 点）；道具与机型都永久保留"},
    };

} // namespace

void HelpScreen::buildRows(std::vector<Row>& rows,
                           const std::vector<std::pair<std::string, std::string>>& items) {
    rows.clear();
    rows.reserve(items.size());
    for (const auto& it : items) {
        Row r;
        r.label = makeTextTexture(it.first, 38, LABEL_COLOR);
        r.text = makeTextTexture(it.second, 34, TEXT_COLOR);
        rows.push_back(std::move(r));
    }
}

HelpScreen::HelpScreen() {
    titleTexture = makeTextTexture("操作说明", 72, TITLE_COLOR);
    subtitleTexture = makeTextTexture("HOW TO PLAY", 36, sf::Color(150, 150, 158));
    tabTextures[0] = makeTextTexture("操作", 40, DIM_TAB);
    tabTextures[1] = makeTextTexture("玩法", 40, DIM_TAB);
    tabSelTextures[0] = makeTextTexture("操作", 46, TITLE_COLOR);
    tabSelTextures[1] = makeTextTexture("玩法", 46, TITLE_COLOR);
    for (int p = 0; p < PAGE_COUNT; ++p) {
        pageIndicators[p] = makeTextTexture(std::to_string(p + 1) + " / " +
                                            std::to_string(PAGE_COUNT), 34, HINT_COLOR);
    }
    hintTexture = makeTextTexture("← →  /  A D  翻页        回车 / Esc  返回", 30, HINT_COLOR);
    backTexture = makeTextTexture("返回", 40, sf::Color(20, 20, 20));

    buildRows(opRows, OP_ROWS);
    buildRows(ruleRows, RULE_ROWS);

    overlay.setSize(sf::Vector2f(WINDOW_W, WINDOW_H));
    overlay.setFillColor(sf::Color(8, 8, 10, 252)); // 实底：说明是独立一屏

    tabBg.setSize(sf::Vector2f(TAB_W, TAB_H));
    backBg.setSize(sf::Vector2f(BACK_BTN_W, BACK_BTN_H));
    backBg.setPosition((WINDOW_W - BACK_BTN_W) / 2.f, BACK_BTN_Y);
    backBg.setFillColor(TITLE_COLOR);
}

void HelpScreen::drawText(sf::RenderTarget& target, const sf::Texture& tex, float cx, float cy,
                          sf::Color color) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(cx, cy));
    sprite.setColor(color);
    target.draw(sprite);
    sprite.setColor(sf::Color::White);
}

void HelpScreen::drawTextLeft(sf::RenderTarget& target, const sf::Texture& tex, float leftX,
                              float cy, sf::Color color) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(leftX, cy));
    sprite.setColor(color);
    target.draw(sprite);
    sprite.setColor(sf::Color::White);
}

void HelpScreen::drawRows(sf::RenderTarget& target, const std::vector<Row>& rows) {
    for (size_t i = 0; i < rows.size(); ++i) {
        const float y = ROW_TOP + static_cast<float>(i) * ROW_GAP;
        drawTextLeft(target, rows[i].label, LABEL_LEFT, y, LABEL_COLOR);
        drawTextLeft(target, rows[i].text, TEXT_LEFT, y, TEXT_COLOR);
    }
}

int HelpScreen::run(sf::RenderWindow& window) {
    page = 0;
    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return -1;
            }

            if (event.type == sf::Event::KeyPressed) {
                switch (event.key.code) {
                    case sf::Keyboard::Escape:
                    case sf::Keyboard::Enter:
                    case sf::Keyboard::Space:
                        return 0; // 返回
                    case sf::Keyboard::Left:
                    case sf::Keyboard::A:
                        page = (page + PAGE_COUNT - 1) % PAGE_COUNT;
                        break;
                    case sf::Keyboard::Right:
                    case sf::Keyboard::D:
                        page = (page + 1) % PAGE_COUNT;
                        break;
                    default:
                        break;
                }
            }

            // 鼠标：点页签切页，点「返回」按钮 / 右上角 X 返回
            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f m = ViewUtil::mousePosition(window);
                if (backBg.getGlobalBounds().contains(m.x, m.y)) return 0;
                // 不设"看不见的关闭区"：返回只有 Esc / 回车 / 底部「返回」按钮三个入口
                for (int p = 0; p < PAGE_COUNT; ++p) {
                    const float total = PAGE_COUNT * TAB_W + (PAGE_COUNT - 1) * TAB_GAP;
                    const float x0 = (WINDOW_W - total) / 2.f +
                                     static_cast<float>(p) * (TAB_W + TAB_GAP);
                    if (sf::FloatRect(x0, TAB_TOP, TAB_W, TAB_H).contains(m.x, m.y)) {
                        page = p;
                        break;
                    }
                }
            }
        }

        ViewUtil::apply(window);
        window.clear(sf::Color::Black);

        window.draw(overlay);
        drawText(window, titleTexture, WINDOW_W / 2.f, TITLE_Y);
        drawText(window, subtitleTexture, WINDOW_W / 2.f, SUBTITLE_Y);

        // 页签
        const float total = PAGE_COUNT * TAB_W + (PAGE_COUNT - 1) * TAB_GAP;
        const sf::Vector2f mouse = ViewUtil::mousePosition(window);
        for (int p = 0; p < PAGE_COUNT; ++p) {
            const float x0 = (WINDOW_W - total) / 2.f + static_cast<float>(p) * (TAB_W + TAB_GAP);
            const sf::FloatRect r(x0, TAB_TOP, TAB_W, TAB_H);
            const bool sel = (p == page);
            const bool hot = r.contains(mouse.x, mouse.y);
            tabBg.setPosition(x0, TAB_TOP);
            tabBg.setFillColor(sel ? TAB_BG_SEL : (hot ? sf::Color(52, 52, 60) : TAB_BG));
            window.draw(tabBg);
            drawText(window, sel ? tabSelTextures[p] : tabTextures[p],
                     x0 + TAB_W / 2.f, TAB_Y);
        }
        // 「1 / 2」：页数固定，构造时生成一次即可
        drawText(window, pageIndicators[page], WINDOW_W - 170.f, TAB_Y);

        drawRows(window, page == 0 ? opRows : ruleRows);

        const bool backHot = backBg.getGlobalBounds().contains(mouse.x, mouse.y);
        backBg.setFillColor(backHot ? sf::Color(255, 236, 150) : TITLE_COLOR);
        window.draw(backBg);
        drawText(window, backTexture, backBg.getPosition().x + BACK_BTN_W / 2.f,
                 backBg.getPosition().y + BACK_BTN_H / 2.f);
        drawText(window, hintTexture, WINDOW_W / 2.f, HINT_Y);

        window.display();
    }
    return -1; // 窗口被关闭
}
