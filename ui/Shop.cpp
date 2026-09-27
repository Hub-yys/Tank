#include "Shop.h"

#include <algorithm>

#include "audio/Audio.h"
#include "common/GameConfig.h"
#include "ui/TextTexture.h"
#include "ui/ViewUtil.h"
#include "common/GamePaths.h"

namespace {

    const sf::Color TITLE_COLOR(255, 214, 90);   // 标题金黄
    const sf::Color NAME_COLOR(235, 235, 235);   // 商品名
    const sf::Color PRICE_COLOR(255, 214, 90);   // 单价（买得起）
    const sf::Color DIM_TEXT(96, 96, 102);       // 灰字（已购买 / 满级 / 不可用）
    const sf::Color HINT_COLOR(150, 150, 156);   // 卡片底部小字
    const sf::Color OK_COLOR(120, 235, 140);     // 成功反馈（绿）
    const sf::Color BAD_COLOR(255, 120, 110);    // 失败反馈（红）
    const sf::Color CARD_BG(26, 26, 30, 240);
    const sf::Color CARD_BG_SEL(54, 42, 20, 245);
    const sf::Color CTRL_BG(52, 52, 60);
    const sf::Color CTRL_BG_HOT(80, 80, 94);
    const sf::Color CTRL_BG_OFF(32, 32, 36);
    const sf::Color TOTAL_COLOR(225, 225, 228);

    // 生命值 / 攻击力没有满级上限，给一个"足够大"的数（MAX 仍受积分余额限制）
    constexpr int CAP_INF = 99;

    // 数量控件上的字：顺序必须与 Shop::Ctrl 一致（− / MIN / 输入框 / + / MAX）
    //                              MINUS  MIN  INPUT  PLUS  MAX
    constexpr int CTRL_LABEL_SLOT[5] = {0,    1,   -1,    2,    3};

    // 道具图标：prop1~prop4 依次是 攻速 / 移速 / 攻击力 / 生命值（与 Prop.cpp 一致）
    const char* const PROP_ICONS[4] = {
            "img/prop/prop1.png",
            "img/prop/prop2.png",
            "img/prop/prop3.png",
            "img/prop/prop4.png",
    };

} // namespace

void Shop::rebuildSlots(const PlayerBuild& build, int clearedLevel) {
    slots.clear();
    // —— 机型：已买下的 + 已经开放的，都要有自己的一栏 ——
    //    没到解锁关卡的档**根本不出现**（需求：开放新机型时才新增商品栏）；
    //    已买下的保留在列表里、灰显，让玩家看得到成长轨迹
    for (int tier = 1; tier < PlayerBuildInfo::MODEL_COUNT; ++tier) {
        const bool bought = (build.modelIndex >= tier);
        const bool unlocked = (clearedLevel >= PlayerBuildInfo::MODEL_UNLOCK_LEVEL[tier]);
        if (bought || unlocked) slots.push_back(ITEM_MODEL2 + (tier - 1));
    }
    slots.push_back(ITEM_HEALTH);
    slots.push_back(ITEM_DAMAGE);
    slots.push_back(ITEM_MOVE);
    slots.push_back(ITEM_FIRE);
    if (cursor >= static_cast<int>(slots.size())) cursor = static_cast<int>(slots.size()) - 1;
    if (cursor < 0) cursor = 0;
}

sf::FloatRect Shop::cardRect(int index) const {
    const int n = static_cast<int>(slots.size());
    if (n <= 0) return sf::FloatRect(0.f, 0.f, 0.f, 0.f);
    const int rows = (n + COLS - 1) / COLS;
    const float totalH = static_cast<float>(rows) * CARD_H +
                         static_cast<float>(rows - 1) * CARD_GAP_Y;
    const float top0 = GRID_TOP + (GRID_BOTTOM - GRID_TOP - totalH) / 2.f; // 整块垂直居中
    const int row = index / COLS;
    const int col = index % COLS;
    const int inRow = std::min(COLS, n - row * COLS);           // 最后一行可能不满
    const float rowW = static_cast<float>(inRow) * CARD_W +
                       static_cast<float>(inRow - 1) * CARD_GAP_X;
    const float rowLeft = PANEL_X + (PANEL_W - rowW) / 2.f;      // 行内居中
    return sf::FloatRect(rowLeft + static_cast<float>(col) * (CARD_W + CARD_GAP_X),
                         top0 + static_cast<float>(row) * (CARD_H + CARD_GAP_Y),
                         CARD_W, CARD_H);
}

sf::FloatRect Shop::ctrlRect(int index, int ctrl) const {
    const sf::FloatRect c = cardRect(index);
    const float y = c.top + CTRL_CY_OFF - CTRL_H / 2.f;
    const bool model = (index >= 0 && index < static_cast<int>(slots.size())) &&
                       isModelItem(slots[static_cast<size_t>(index)]);
    if (model) {
        // 机型卡只画 − / 输入框 / + 三个控件，按三槽居中排布；
        // MIN / MAX 对它没有意义，返回一个屏外矩形（画和点击都不会碰到）
        if (ctrl == CTRL_MIN || ctrl == CTRL_MAX)
            return sf::FloatRect(-2000.f, -2000.f, 0.f, 0.f);
        const int order[3] = { CTRL_MINUS, CTRL_INPUT, CTRL_PLUS };
        int pos = 0;
        for (int k = 0; k < 3; ++k)
            if (order[k] == ctrl) pos = k;
        const float total = 2.f * CTRL_BTN_W + CTRL_INPUT_W + 2.f * CTRL_GAP;
        float x = c.left + c.width / 2.f - total / 2.f;
        for (int k = 0; k < pos; ++k)
            x += ((order[k] == CTRL_INPUT) ? CTRL_INPUT_W : CTRL_BTN_W) + CTRL_GAP;
        const float w = (ctrl == CTRL_INPUT) ? CTRL_INPUT_W : CTRL_BTN_W;
        return sf::FloatRect(x, y, w, CTRL_H);
    }
    const float total = 4.f * CTRL_BTN_W + CTRL_INPUT_W + 4.f * CTRL_GAP;
    float x = c.left + c.width / 2.f - total / 2.f;
    for (int k = 0; k < ctrl; ++k) {
        x += ((k == CTRL_INPUT) ? CTRL_INPUT_W : CTRL_BTN_W) + CTRL_GAP;
    }
    const float w = (ctrl == CTRL_INPUT) ? CTRL_INPUT_W : CTRL_BTN_W;
    return sf::FloatRect(x, y, w, CTRL_H);
}

int Shop::cardAt(const sf::Vector2f& p, int& outCtrl) const {
    outCtrl = -1;
    for (int i = 0; i < static_cast<int>(slots.size()); ++i) {
        if (!cardRect(i).contains(p.x, p.y)) continue;
        for (int k = 0; k < CTRL_COUNT; ++k) {
            if (ctrlRect(i, k).contains(p.x, p.y)) {
                outCtrl = k;
                break;
            }
        }
        return i;
    }
    return -1;
}

std::string Shop::itemName(int index) const {
    if (isModelItem(index))
        return std::string("坦克") + PlayerBuildInfo::modelName(modelTierOf(index));
    switch (index) {
        case ITEM_HEALTH: return "生命值";
        case ITEM_DAMAGE: return "攻击力";
        case ITEM_MOVE: return "移动速度";
        case ITEM_FIRE: return "攻击速度";
        default: return "";
    }
}

int Shop::priceOf(int item) {
    if (isModelItem(item)) return PlayerBuildInfo::modelPrice(modelTierOf(item));
    switch (item) {
        case ITEM_HEALTH: return GameConfig::SHOP_PRICE_HEALTH;
        case ITEM_DAMAGE: return GameConfig::SHOP_PRICE_DAMAGE;
        case ITEM_MOVE: return GameConfig::SHOP_PRICE_MOVE;
        case ITEM_FIRE: return GameConfig::SHOP_PRICE_FIRE;
        default: return 0;
    }
}

bool Shop::loadTexture(sf::Texture& tex, const std::string& path) {
    // 先试项目绝对路径（CLion 运行时工作目录是构建目录），再退回相对路径
    if (tex.loadFromFile(GamePaths::resolve(path))) return true;
    return tex.loadFromFile(path);
}

Shop::Shop() {
    titleTexture = makeTextTexture("积分商店", 72, TITLE_COLOR);
    hintTexture = makeTextTexture(
            "↑↓←→ / W A S D 选卡片    数字键 输入数量    Backspace 删一位    "
            "鼠标点 − / MIN / + / MAX    回车 购买并继续    Esc 不买直接继续",
            26, HINT_COLOR);
    buttonTexture = makeTextTexture("购买并继续下一关", 40, sf::Color(20, 20, 20));

    for (int i = 0; i < ITEM_COUNT; ++i) {
        nameTextures[i] = makeTextTexture(itemName(i), 40, NAME_COLOR);
        renderedPrice[i].clear();
        renderedHint[i].clear();
        renderedQty[i].clear();
        qty[i] = 0;
    }
    ctrlLabel[0] = makeTextTexture("−", 40, NAME_COLOR);
    ctrlLabel[1] = makeTextTexture("MIN", 26, NAME_COLOR);
    ctrlLabel[2] = makeTextTexture("+", 40, NAME_COLOR);
    ctrlLabel[3] = makeTextTexture("MAX", 26, NAME_COLOR);

    for (int i = 0; i < PlayerBuildInfo::MODEL_COUNT; ++i) {
        const std::string p = PlayerBuildInfo::modelTexturePath(i);
        modelTextures[i].loadFromFile(p);
    }
    for (int i = 0; i < 4; ++i) loadTexture(propTextures[i], PROP_ICONS[i]);

    overlay.setSize(sf::Vector2f(GameConfig::WINDOW_WIDTH, GameConfig::WINDOW_HEIGHT));
    overlay.setFillColor(sf::Color(6, 6, 8, 246)); // 实底：商店是独立一屏

    panel.setSize(sf::Vector2f(PANEL_W, PANEL_H));
    panel.setPosition(PANEL_X, PANEL_Y);
    panel.setFillColor(sf::Color(20, 20, 24, 250));

    buttonBg.setSize(sf::Vector2f(BTN_W, BTN_H));
    buttonBg.setPosition((GameConfig::WINDOW_WIDTH - BTN_W) / 2.f, BTN_Y);
    buttonBg.setFillColor(TITLE_COLOR);
}

Shop::Offer Shop::offerFor(int item, int score, const PlayerBuff& buff,
                           const PlayerBuild& build) const {
    Offer off;
    off.price = priceOf(item);

    if (isModelItem(item)) {
        // —— 机型：一档一张卡，三个门槛全都落在 cap 上 ——
        //    ① 已购买   → 灰显、不可再买
        //    ② 顺序未到 → 前面的机型还没买（需求：不能跳着买）
        //    ③ 关卡没到 → 还没开放（实际上没开放的档根本不在列表里，这里是兜底）
        const int tier = modelTierOf(item);
        off.unlockLevel = PlayerBuildInfo::MODEL_UNLOCK_LEVEL[tier];
        off.purchased = (build.modelIndex >= tier);
        off.levelLocked = (clearedLevel < off.unlockLevel);
        off.orderLocked = (!off.purchased && tier != build.modelIndex + 1);
        off.cap = (off.purchased || off.levelLocked || off.orderLocked) ? 0 : 1;
    } else if (item == ITEM_HEALTH) {
        off.cap = CAP_INF;
    } else if (item == ITEM_DAMAGE) {
        off.cap = CAP_INF;
    } else if (item == ITEM_MOVE) {
        off.cap = PlayerBuff::MOVE_SPEED_MAX_LEVEL - buff.moveSpeedLevel;
    } else if (item == ITEM_FIRE) {
        off.cap = PlayerBuff::FIRE_RATE_MAX_LEVEL - buff.fireRateLevel;
    }
    if (off.cap < 0) off.cap = 0;
    if (!isModelItem(item)) off.maxed = (off.cap <= 0);

    // MAX：把"其它卡片已经选掉的花费"扣掉后，这件还能买几个
    int others = 0;
    for (int i = 0; i < ITEM_COUNT; ++i) {
        if (i == item) continue;
        others += qty[i] * priceOf(i);
    }
    const int budget = score - others;
    off.maxQty = (off.price > 0 && budget > 0) ? (budget / off.price) : 0;
    if (off.maxQty > off.cap) off.maxQty = off.cap;
    return off;
}

std::string Shop::priceTextFor(int item, const Offer& off) const {
    if (isModelItem(item)) {
        if (off.purchased) return "已购买";
        if (off.levelLocked) return "第 " + std::to_string(off.unlockLevel) + " 关结束后解锁";
        if (off.orderLocked)
            return "需先买 " + std::string(PlayerBuildInfo::modelName(modelTierOf(item) - 1));
    } else if (off.maxed) {
        return "已满级";
    }
    return "单价 " + std::to_string(off.price) + " 分";
}

std::string Shop::hintTextFor(int item, const Offer& off, const PlayerBuff& buff,
                              const PlayerBuild& build) const {
    std::string cur;
    if (isModelItem(item)) {
        const int tier = modelTierOf(item);
        const int gain = PlayerBuildInfo::modelStatGain(tier);
        if (off.purchased) {
            cur = "已装备 · 全属性 +" + std::to_string(gain) + " 级";
        } else if (off.levelLocked) {
            cur = "第 " + std::to_string(off.unlockLevel) + " 关结束后解锁";
        } else if (off.orderLocked) {
            cur = "先买下 " + std::string(PlayerBuildInfo::modelName(tier - 1));
        } else {
            // 买下这一档会带来什么
            cur = "全属性 +" + std::to_string(gain) + " 级";
            if (tier == 1) cur += " · 解锁技能 Q";
            else if (tier == 3) cur += " · 解锁大招 R";
            else if (tier >= PlayerBuildInfo::MODEL_COUNT - 1) cur += " · 技能冷却大幅缩短";
        }
        return cur;
    }
    switch (item) {
        case ITEM_HEALTH:
            cur = "每关开局生命 " +
                  std::to_string(GameConfig::PLAYER_BASE_HEALTH + build.healthBonus +
                                 build.statBonusLevels());
            break;
        case ITEM_DAMAGE:
            cur = "子弹伤害 " + std::to_string(buff.bulletDamage() + build.statBonusLevels());
            break;
        case ITEM_MOVE:
            cur = "移速 " + std::to_string(static_cast<int>(buff.moveSpeed()) +
                                           build.statBonusLevels() * 50) + " px/s";
            break;
        case ITEM_FIRE: {
            const float interval = std::max(0.05f,
                                            buff.fireInterval() - 0.05f * build.statBonusLevels());
            cur = "攻速 " + std::to_string(static_cast<int>(1.f / interval + 0.5f)) + " 发/秒";
            break;
        }
        default:
            break;
    }
    if (off.maxed) cur += " · 已买满";
    else if (off.maxQty > 0) cur += " · 最多可买 " + std::to_string(off.maxQty) + " 件";
    else cur += " · 积分不足（单价 " + std::to_string(off.price) + " 分）";
    return cur;
}

void Shop::clampQty(int item, int score, const PlayerBuff& buff, const PlayerBuild& build) {
    const Offer off = offerFor(item, score, buff, build);
    if (qty[item] > off.maxQty) qty[item] = off.maxQty;
    if (qty[item] < 0) qty[item] = 0;
}

bool Shop::checkout(int& score, PlayerBuff& buff, PlayerBuild& build, int& outSpent) {
    int total = 0;
    for (int i = 0; i < ITEM_COUNT; ++i) {
        total += qty[i] * priceOf(i);
    }
    if (total > score) { // 正常夹紧后不会发生，兜底
        say("积分不足：还差 " + std::to_string(total - score) + " 分", false);
        Audio::instance().play(Audio::HitWall);
        return false;
    }
    for (int i = 0; i < ITEM_COUNT; ++i) {
        const int n = qty[i];
        if (n <= 0) continue;
        if (isModelItem(i)) {
            // 机型：只能一档一档往上买，所以直接推到买下的那一档；
            // 同时按需求给**全属性 +1 级**（机型Ⅴ 那一档 +2）
            const int tier = modelTierOf(i);
            build.modelIndex = tier;
            build.modelStatBonus += PlayerBuildInfo::modelStatGain(tier);
        } else if (i == ITEM_HEALTH) {
            build.healthBonus += n;
        } else if (i == ITEM_DAMAGE) {
            buff.damageLevel += n;
        } else if (i == ITEM_MOVE) {
            buff.moveSpeedLevel += n;
        } else if (i == ITEM_FIRE) {
            buff.fireRateLevel += n;
        }
        qty[i] = 0;
    }
    score -= total;
    outSpent = total;
    return true;
}

void Shop::say(const std::string& text, bool ok) {
    message = text;
    messageOk = ok;
    messageTimer = MSG_SECONDS;
}

void Shop::sayWhyNot(int item, const Offer& off) {
    if (off.purchased) {
        say(itemName(item) + "已经买过了，不用重复购买", false);
    } else if (off.levelLocked) {
        say(itemName(item) + "要到第 " + std::to_string(off.unlockLevel) + " 关结束后才开放", false);
    } else if (off.orderLocked) {
        say("得先买下 " + std::string(PlayerBuildInfo::modelName(modelTierOf(item) - 1)) +
            "，机型要一档一档换", false);
    } else if (off.maxed) {
        say(itemName(item) + "已经满级了，再买也不会变强", false);
    } else {
        say(itemName(item) + "积分不足（单价 " + std::to_string(off.price) + " 分）", false);
    }
}

void Shop::refreshDynamic(int score, const PlayerBuff& buff, const PlayerBuild& build) {
    const std::string sub = "第 " + std::to_string(clearedLevel) + " 关 通过   ·   当前积分 " +
                            std::to_string(score) + " 分";
    if (sub != renderedSubtitle) {
        subtitleTexture = makeTextTexture(sub, 38, sf::Color(200, 200, 205));
        renderedSubtitle = sub;
    }

    for (int i = 0; i < ITEM_COUNT; ++i) {
        const Offer off = offerFor(i, score, buff, build);

        const std::string pt = priceTextFor(i, off);
        if (pt != renderedPrice[i]) {
            sf::Color c = PRICE_COLOR;
            if (off.purchased || off.maxed) c = DIM_TEXT;                // 已买到 / 已满级：灰
            else if (off.levelLocked || off.orderLocked) c = HINT_COLOR; // 还没轮到的：暗灰
            priceTextures[i] = makeTextTexture(pt, 26, c);
            renderedPrice[i] = pt;
        }

        const std::string ht = hintTextFor(i, off, buff, build);
        if (ht != renderedHint[i]) {
            hintTextures[i] = makeTextTexture(ht, 24, HINT_COLOR);
            renderedHint[i] = ht;
        }

        const std::string qt = std::to_string(qty[i]);
        if (qt != renderedQty[i]) {
            qtyTextures[i] = makeTextTexture(qt, 40, off.maxQty > 0 ? NAME_COLOR : DIM_TEXT);
            renderedQty[i] = qt;
        }
    }

    int total = 0;
    for (int i = 0; i < ITEM_COUNT; ++i) total += qty[i] * priceOf(i);
    const std::string tt = "合计 " + std::to_string(total) + " 分";
    if (tt != renderedTotal) {
        totalTexture = makeTextTexture(tt, 40, total > 0 ? TOTAL_COLOR : HINT_COLOR);
        renderedTotal = tt;
    }
}

int Shop::run(sf::RenderWindow& window, int& score, PlayerBuff& buff, PlayerBuild& build,
              int levelIndex) {
    clearedLevel = levelIndex;
    cursor = 0;
    for (int i = 0; i < ITEM_COUNT; ++i) qty[i] = 0;
    message.clear();
    renderedMessage.clear();
    messageTimer = 0.f;
    renderedSubtitle.clear();
    for (int i = 0; i < ITEM_COUNT; ++i) {
        renderedPrice[i].clear();
        renderedHint[i].clear();
        renderedQty[i].clear();
    }
    renderedTotal.clear();
    rebuildSlots(build, clearedLevel); // 商品栏：已开放/已购买的机型各一栏 + 四个属性

    sf::Clock clock;
    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        if (messageTimer > 0.f) {
            messageTimer -= dt;
            if (messageTimer <= 0.f) message.clear();
        }

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return QUIT;
            }

            const int slotCount = static_cast<int>(slots.size());
            if (event.type == sf::Event::KeyPressed && slotCount > 0) {
                switch (event.key.code) {
                    case sf::Keyboard::Escape:
                        return CONTINUE; // 不买，直接进下一关
                    case sf::Keyboard::Enter:
                    case sf::Keyboard::Space: {
                        int spent = 0;
                        if (!checkout(score, buff, build, spent)) break; // 买不起就留在店里
                        Audio::instance().play(Audio::Click);
                        return CONTINUE;
                    }
                    case sf::Keyboard::Up:
                    case sf::Keyboard::W:
                        cursor = std::max(0, cursor - COLS);
                        break;
                    case sf::Keyboard::Down:
                    case sf::Keyboard::S:
                        cursor = std::min(slotCount - 1, cursor + COLS);
                        break;
                    case sf::Keyboard::Left:
                    case sf::Keyboard::A:
                        cursor = std::max(0, cursor - 1);
                        break;
                    case sf::Keyboard::Right:
                    case sf::Keyboard::D:
                        cursor = std::min(slotCount - 1, cursor + 1);
                        break;
                    case sf::Keyboard::BackSpace:
                        qty[slots[static_cast<size_t>(cursor)]] /= 10; // 退掉一位数
                        break;
                    default:
                        break;
                }
            }

            // 数字直接敲进输入框（超上限自动夹紧；敲 0 就是 MIN，敲很大的数就是 MAX）
            if (event.type == sf::Event::TextEntered && slotCount > 0) {
                const sf::Uint32 u = event.text.unicode;
                if (u >= static_cast<sf::Uint32>('0') && u <= static_cast<sf::Uint32>('9')) {
                    const int digit = static_cast<int>(u - static_cast<sf::Uint32>('0'));
                    int& q = qty[slots[static_cast<size_t>(cursor)]];
                    int v = q * 10 + digit;
                    if (v > 999) v = digit; // 别让它无限长下去
                    q = v;
                }
            }

            if (event.type == sf::Event::MouseMoved) {
                const sf::Vector2f mouse = ViewUtil::toLogical(window, event.mouseMove.x,
                                                               event.mouseMove.y);
                int dummy = -1;
                const int idx = cardAt(mouse, dummy);
                if (idx >= 0) cursor = idx;
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f mouse = ViewUtil::mousePosition(window);

                if (buttonBg.getGlobalBounds().contains(mouse.x, mouse.y)) {
                    int spent = 0;
                    if (!checkout(score, buff, build, spent)) break;
                    Audio::instance().play(Audio::Click);
                    return CONTINUE;
                }

                int ctrl = -1;
                const int idx = cardAt(mouse, ctrl);
                if (idx >= 0) {
                    cursor = idx;
                    const int item = slots[static_cast<size_t>(idx)];
                    int& q = qty[item];
                    const Offer off = offerFor(item, score, buff, build);
                    if (ctrl == CTRL_MINUS) {
                        if (q > 0) --q;
                        Audio::instance().play(Audio::Click);
                    } else if (ctrl == CTRL_MIN) {
                        q = 0;
                        Audio::instance().play(Audio::Click);
                    } else if (ctrl == CTRL_PLUS || ctrl == CTRL_MAX) {
                        if (off.maxQty <= 0) {
                            sayWhyNot(item, off);
                            Audio::instance().play(Audio::HitWall);
                        } else {
                            q = (ctrl == CTRL_MAX) ? off.maxQty : q + 1;
                            Audio::instance().play(Audio::Click);
                        }
                    }
                }
            }
        }

        // 每次事件处理后统一夹紧：保证合计永远不会超过积分
        for (int i = 0; i < ITEM_COUNT; ++i) clampQty(i, score, buff, build);

        refreshDynamic(score, buff, build);
        ViewUtil::apply(window); // 逻辑坐标适配（窗口 / 全屏切换后自动跟上）
        window.clear(sf::Color::Black);
        draw(window, score, buff, build);
        window.display();
    }
    return QUIT; // 窗口被关闭
}

void Shop::drawText(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy,
                    sf::Color color) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true); // resetRect=true：换纹理必须重置，否则沿用上一张的宽高
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(cx, cy));
    sprite.setColor(color);
    window.draw(sprite);
    sprite.setColor(sf::Color::White);
}

void Shop::drawTextLeft(sf::RenderWindow& window, const sf::Texture& tex, float leftX, float cy,
                        sf::Color color) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(leftX, cy));
    sprite.setColor(color);
    window.draw(sprite);
    sprite.setColor(sf::Color::White);
}

void Shop::drawTextRight(sf::RenderWindow& window, const sf::Texture& tex, float rightX, float cy,
                         sf::Color color) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x),
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(rightX, cy));
    sprite.setColor(color);
    window.draw(sprite);
    sprite.setColor(sf::Color::White);
}

void Shop::drawIcon(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy,
                    sf::Color tint) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    const float longest = static_cast<float>(std::max(tex.getSize().x, tex.getSize().y));
    const float k = (longest > 0.f) ? ICON_PX / longest : 1.f;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setScale(sf::Vector2f(k, k));
    sprite.setPosition(sf::Vector2f(cx, cy));
    sprite.setColor(tint);
    window.draw(sprite);
    sprite.setColor(sf::Color::White);
    sprite.setScale(sf::Vector2f(1.f, 1.f));
}

void Shop::draw(sf::RenderWindow& window, int score, const PlayerBuff& buff,
                const PlayerBuild& build) {
    window.draw(overlay);
    window.draw(panel);
    drawText(window, titleTexture, GameConfig::WINDOW_WIDTH / 2.f, TITLE_Y);
    drawText(window, subtitleTexture, GameConfig::WINDOW_WIDTH / 2.f, SUBTITLE_Y);

    const sf::Vector2f mouse = ViewUtil::mousePosition(window);

    for (int i = 0; i < static_cast<int>(slots.size()); ++i) {
        const int item = slots[static_cast<size_t>(i)];
        const sf::FloatRect c = cardRect(i);
        const Offer off = offerFor(item, score, buff, build);
        const bool sel = (i == cursor);
        const float cx = c.left + c.width / 2.f;
        const bool usable = (off.maxQty > 0);

        // ① 卡片底：选中用暖色底，其余暗底（本轮已去掉所有描边，只靠底色区分）
        cardBg.setSize(sf::Vector2f(c.width, c.height));
        cardBg.setPosition(c.left, c.top);
        cardBg.setFillColor(sel ? CARD_BG_SEL : CARD_BG);
        window.draw(cardBg);

        // ② 图标：机型卡画该档的坦克，属性卡用道具图标；买了/锁着的整体调暗
        const bool dimIcon = off.purchased || off.levelLocked || off.orderLocked;
        const sf::Color tint = dimIcon ? sf::Color(120, 120, 126) : sf::Color::White;
        if (isModelItem(item)) {
            drawIcon(window, modelTextures[modelTierOf(item)], cx, c.top + ICON_CY_OFF, tint);
        } else {
            const int iconIndex = (item == ITEM_HEALTH) ? 3
                                 : (item == ITEM_DAMAGE) ? 2
                                 : (item == ITEM_MOVE) ? 1 : 0;
            drawIcon(window, propTextures[iconIndex], cx, c.top + ICON_CY_OFF, tint);
        }

        // ③ 商品名 / ④ 单价小字
        sf::Color nameColor = NAME_COLOR;
        if (off.purchased) nameColor = DIM_TEXT;
        else if (off.levelLocked || off.orderLocked) nameColor = HINT_COLOR;
        drawText(window, nameTextures[item], cx, c.top + NAME_Y_OFF, nameColor);
        drawText(window, priceTextures[item], cx, c.top + PRICE_Y_OFF);

        // ⑤ 数量控件 [−][MIN][输入框][+][MAX]（机型只有三个）
        for (int k = 0; k < CTRL_COUNT; ++k) {
            if (isModelItem(item) && (k == CTRL_MIN || k == CTRL_MAX)) continue;
            const sf::FloatRect r = ctrlRect(i, k);
            const bool hot = r.contains(mouse.x, mouse.y);

            ctrlBg.setSize(sf::Vector2f(r.width, r.height));
            ctrlBg.setPosition(r.left, r.top);
            ctrlBg.setFillColor(usable ? (hot ? CTRL_BG_HOT : CTRL_BG) : CTRL_BG_OFF);
            window.draw(ctrlBg);

            if (k == CTRL_INPUT) {
                drawText(window, qtyTextures[item], r.left + r.width / 2.f,
                         r.top + r.height / 2.f,
                         qty[item] == 0 ? HINT_COLOR : (usable ? sf::Color::White : DIM_TEXT));
            } else {
                const int slot = CTRL_LABEL_SLOT[k];
                if (slot >= 0) {
                    drawText(window, ctrlLabel[slot], r.left + r.width / 2.f,
                             r.top + r.height / 2.f, usable ? NAME_COLOR : DIM_TEXT);
                }
            }
        }

        // ⑥ 卡片底部小字
        drawText(window, hintTextures[item], cx, c.top + HINT_Y_OFF, HINT_COLOR);
    }

    // —— 底部：一行提示（有反馈就显示反馈，没有就显示操作提示）+ 合计 + 按钮 ——
    if (!message.empty()) {
        if (message != renderedMessage) {
            messageTexture = makeTextTexture(message, 30, messageOk ? OK_COLOR : BAD_COLOR);
            renderedMessage = message;
        }
        drawText(window, messageTexture, GameConfig::WINDOW_WIDTH / 2.f, BOTTOM_LINE_Y);
    } else {
        drawText(window, hintTexture, GameConfig::WINDOW_WIDTH / 2.f, BOTTOM_LINE_Y);
    }

    drawText(window, totalTexture, GameConfig::WINDOW_WIDTH / 2.f, TOTAL_Y);

    const bool btnHot = buttonBg.getGlobalBounds().contains(mouse.x, mouse.y);
    buttonBg.setFillColor(btnHot ? sf::Color(255, 236, 150) : TITLE_COLOR);
    window.draw(buttonBg);
    drawText(window, buttonTexture, buttonBg.getPosition().x + BTN_W / 2.f,
             buttonBg.getPosition().y + BTN_H / 2.f);
}
