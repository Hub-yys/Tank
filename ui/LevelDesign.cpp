#include "LevelDesign.h"

#include <algorithm>

#include "common/GameConfig.h"
#include "map/Map.h"
#include "map/MapFile.h"
#include "ui/TextTexture.h"
#include "ui/ViewUtil.h"

namespace {

    const sf::Color TITLE_COLOR(232, 60, 50);   // 大标题红
    const sf::Color ITEM_COLOR(222, 222, 222);  // 条目文字
    const sf::Color SELECT_COLOR(255, 215, 90); // 选中高亮金黄
    const sf::Color HINT_COLOR(200, 200, 200);
    const sf::Color DIM_COLOR(130, 130, 130);
    const sf::Color BUTTON_TEXT(20, 20, 20);    // 按钮上的深色字
    const sf::Color IN_USE_COLOR(140, 255, 170);// "使用中"标记的绿色

    // —— 地图选择层的版面 ——
    constexpr float PICK_TITLE_Y = 80.f;        // 层标题
    constexpr float PICK_HINT_Y = 152.f;        // 层顶部操作说明
    constexpr float PICK_FOOT_Y = 1165.f;       // 层底部（张数 / 页码）
    constexpr float PICK_BUTTON_W = 420.f;
    constexpr float PICK_BUTTON_H = 86.f;
    constexpr float PICK_BUTTON_Y = 1192.f;
    constexpr float PICK_NAME_OFFSET_Y = 46.f;  // 地图名在缩略图下方多少像素（居中）
    constexpr float IN_USE_CHIP_W = 130.f;
    constexpr float IN_USE_CHIP_H = 44.f;

} // namespace

sf::FloatRect LevelDesign::itemRect(int index) {
    // 每条留 14px 间隙，视觉上把 7 关分开；实际内容高 = ITEM_H - 14
    return sf::FloatRect(LIST_X, LIST_TOP + static_cast<float>(index) * ITEM_H, LIST_W, ITEM_H - 14.f);
}

int LevelDesign::itemAt(const sf::Vector2f& point) {
    for (int i = 0; i < Level::COUNT; ++i) {
        if (itemRect(i).contains(point.x, point.y)) return i;
    }
    return -1;
}

sf::FloatRect LevelDesign::pickCardRect(int slot) {
    const int col = slot % PICK_COLS;
    const int row = slot / PICK_COLS;
    return sf::FloatRect(PICK_LEFT + static_cast<float>(col) * (PICK_CARD_W + PICK_GAP_X),
                         PICK_TOP + static_cast<float>(row) * (PICK_CARD_H + PICK_GAP_Y),
                         PICK_CARD_W, PICK_CARD_H);
}

int LevelDesign::pickPageCount() const {
    const int n = static_cast<int>(mapNames.size());
    return std::max(1, (n + PICK_PER_PAGE - 1) / PICK_PER_PAGE);
}

LevelDesign::LevelDesign() {
    titleTexture = makeTextTexture("关卡设计", 62, TITLE_COLOR);
    hintTexture = makeTextTexture("先 ↑↓ 选关卡，再点「选择地图」挑一张图，最后保存并返回", 32, HINT_COLOR);
    footerTexture = makeTextTexture(
            "↑↓ / W S 选关卡     ←→ / A D / 滚轮 换地图     回车 选择地图     Esc 不保存返回",
            30, DIM_COLOR);
    emptyTexture = makeTextTexture("map 目录里一张地图都没有，请先用「地图编辑」创建一张地图",
                                   40, sf::Color(255, 190, 120));

    // —— 可选地图与当前配置 ——
    mapNames = Level::availableMaps();
    levels = Level::load();

    // 把"当前使用的地图名"换算成 mapNames 里的下标；找不到（地图被删了）就落到第 0 张
    chosen.assign(Level::COUNT, 0);
    for (int i = 0; i < Level::COUNT; ++i) {
        const auto it = std::find(mapNames.begin(), mapNames.end(), levels[static_cast<size_t>(i)].mapName);
        chosen[static_cast<size_t>(i)] =
                (it == mapNames.end()) ? 0 : static_cast<int>(it - mapNames.begin());
    }

    // —— 关卡序号文字（固定不变，构造时生成一次）——
    for (int i = 0; i < Level::COUNT; ++i) {
        levelTextures[i] = makeTextTexture("第 " + std::to_string(i + 1) + " 关", 44, ITEM_COLOR);
        renderedMapName[i].clear();
    }
    for (int i = 0; i < Level::COUNT; ++i) refreshMapNameTexture(i);

    // —— 底部按钮：打开地图选择层 ——
    selectMapButtonTexture = makeTextTexture("选择地图", 40, BUTTON_TEXT);
    selectMapButtonRect = sf::FloatRect(THUMB_X + THUMB_W / 2.f - 190.f,
                                        THUMB_Y + THUMB_H + 34.f, 380.f, 86.f);
    selectMapButtonBg.setSize(sf::Vector2f(selectMapButtonRect.width, selectMapButtonRect.height));
    selectMapButtonBg.setPosition(selectMapButtonRect.left, selectMapButtonRect.top);
    selectMapButtonBg.setFillColor(sf::Color(255, 215, 90));

    // —— 地图选择层的文字 ——
    pickNameTextures.resize(mapNames.size());
    for (size_t i = 0; i < mapNames.size(); ++i) {
        pickNameTextures[i] = makeTextTexture(mapNames[i], 38, ITEM_COLOR);
    }
    pickHintTexture = makeTextTexture(
            "↑↓←→ / W A S D 选地图     回车 / 点「保存并返回」确认     Esc 取消",
            30, HINT_COLOR);
    pickFootTexture = makeTextTexture(
            "共 " + std::to_string(mapNames.size()) + " 张地图 · 缩略图按地图文件真实布局渲染",
            26, DIM_COLOR);
    pickSaveTexture = makeTextTexture("保存并返回", 40, BUTTON_TEXT);
    inUseTagTexture = makeTextTexture("使用中", 26, IN_USE_COLOR);

    pickSaveRect = sf::FloatRect((GameConfig::WINDOW_WIDTH - PICK_BUTTON_W) / 2.f,
                                 PICK_BUTTON_Y, PICK_BUTTON_W, PICK_BUTTON_H);
    pickSaveBg.setSize(sf::Vector2f(PICK_BUTTON_W, PICK_BUTTON_H));
    pickSaveBg.setPosition(pickSaveRect.left, pickSaveRect.top);
    pickSaveBg.setFillColor(sf::Color(255, 215, 90));

    inUseBar.setFillColor(IN_USE_COLOR);
    inUseChipBg.setFillColor(sf::Color(12, 30, 16, 225));
    inUseChipBg.setOutlineThickness(2.f);
    inUseChipBg.setOutlineColor(IN_USE_COLOR);

    // —— 静态装饰 ——
    listBg.setFillColor(sf::Color(18, 18, 18, 235));
    listBg.setOutlineThickness(2.f);
    listBg.setOutlineColor(sf::Color(60, 60, 60));

    itemFrame.setFillColor(sf::Color::Transparent);
    itemFrame.setOutlineThickness(4.f);
    itemFrame.setOutlineColor(sf::Color(255, 215, 90));

    thumbBg.setFillColor(sf::Color::Black);

    thumbFrame.setFillColor(sf::Color::Transparent);
    thumbFrame.setOutlineThickness(3.f);
    thumbFrame.setOutlineColor(sf::Color(90, 90, 90));

    pickOverlay.setSize(sf::Vector2f(GameConfig::WINDOW_WIDTH, GameConfig::WINDOW_HEIGHT));
    pickOverlay.setFillColor(sf::Color(8, 8, 8, 244)); // 几乎是实底：把下面的关卡列表压下去

    pickCardBg.setFillColor(sf::Color(22, 22, 22, 240));
    pickCardBg.setOutlineThickness(3.f);

    pickCardFrame.setFillColor(sf::Color::Transparent);
    pickCardFrame.setOutlineThickness(5.f);
    pickCardFrame.setOutlineColor(sf::Color(255, 215, 90));

    pickThumbBg.setFillColor(sf::Color::Black);

    buildThumbnails();
}

void LevelDesign::buildThumbnails() {
    mapThumbs.clear();
    pickThumbs.clear();
    if (mapNames.empty()) return;
    mapThumbs.resize(mapNames.size());
    pickThumbs.resize(mapNames.size());

    Map map; // 复用同一个 Map 实例渲染所有缩略图（内部纹理只加载一次）
    sf::RenderTexture full;
    const bool ok = full.create(static_cast<unsigned>(Map::COLS) * static_cast<unsigned>(Map::TILE_SIZE),
                                static_cast<unsigned>(Map::ROWS) * static_cast<unsigned>(Map::TILE_SIZE));
    if (!ok) return;

    sf::RenderTexture small;
    const bool okSmall = small.create(static_cast<unsigned>(THUMB_W), static_cast<unsigned>(THUMB_H));
    if (!okSmall) return;

    // 选择层网格用的小图。整张地图按 19×13 渲染，两种缩略图都是 ≈3:2，
    // 所以等比缩放系数相同，用同一张原图各缩一次即可
    sf::RenderTexture tiny;
    const bool okTiny = tiny.create(static_cast<unsigned>(PICK_THUMB_W),
                                    static_cast<unsigned>(PICK_THUMB_H));

    for (size_t i = 0; i < mapNames.size(); ++i) {
        std::vector<std::string> rows;
        if (!MapFile::load(MapFile::directory() + mapNames[i] + ".txt", rows)) continue;

        map.applyLayout(rows);
        full.clear(sf::Color::Black);
        map.draw(full);
        full.display();

        const float srcW = static_cast<float>(full.getSize().x);
        const float srcH = static_cast<float>(full.getSize().y);

        // 交给 GPU 缩放（比逐像素 copyToImage 快得多），仍然关掉插值保持像素风
        sf::Sprite scaled(full.getTexture());
        scaled.setScale(THUMB_W / srcW, THUMB_H / srcH);
        small.clear(sf::Color::Black);
        small.draw(scaled);
        small.display();
        mapThumbs[i] = small.getTexture();

        if (okTiny) {
            scaled.setScale(PICK_THUMB_W / srcW, PICK_THUMB_H / srcH);
            tiny.clear(sf::Color::Black);
            tiny.draw(scaled);
            tiny.display();
            pickThumbs[i] = tiny.getTexture();
        }
    }
}

void LevelDesign::refreshMapNameTexture(int levelIndex) {
    if (levelIndex < 0 || levelIndex >= Level::COUNT) return;
    if (mapNames.empty()) return;
    const std::string& name = mapNames[static_cast<size_t>(chosen[static_cast<size_t>(levelIndex)])];
    if (renderedMapName[levelIndex] == name) return; // 没变就不重建（GDI+ 渲染不便宜）
    mapNameTextures[levelIndex] = makeTextTexture(name, 36, SELECT_COLOR);
    renderedMapName[levelIndex] = name;
    renderedTitleLevel = -1; // 右侧大标题也得跟着重建
}

void LevelDesign::switchMap(int levelIndex, int step) {
    if (mapNames.empty() || step == 0) return;
    const int n = static_cast<int>(mapNames.size());
    int& idx = chosen[static_cast<size_t>(levelIndex)];
    idx = ((idx + step) % n + n) % n; // 循环
    refreshMapNameTexture(levelIndex);
}

void LevelDesign::openPicker() {
    if (mapNames.empty()) return;
    const int n = static_cast<int>(mapNames.size());
    pickIndex = chosen[static_cast<size_t>(cursor)];
    if (pickIndex < 0 || pickIndex >= n) pickIndex = 0;
    pickPage = pickIndex / PICK_PER_PAGE; // 光标直接落到这一关正用的那张图上
    renderedPickPage = -1;
    renderedPickLevel = -1;
    mode = Mode::Picking;
}

bool LevelDesign::pickConfirm() {
    if (mapNames.empty()) return false;
    // 选中的地图替换掉当前高亮这一关用的图
    chosen[static_cast<size_t>(cursor)] = pickIndex;
    refreshMapNameTexture(cursor);
    return saveToDisk();
}

bool LevelDesign::saveToDisk() {
    // 把界面上选中的地图写回 levels 再落盘
    for (int i = 0; i < Level::COUNT; ++i) {
        if (mapNames.empty()) continue;
        levels[static_cast<size_t>(i)].mapName = mapNames[static_cast<size_t>(chosen[static_cast<size_t>(i)])];
    }
    if (!Level::save(levels)) {
        toast.show("保存失败：无法写入 " + MapFile::directory() + "levels.cfg", false);
        return false; // 失败时留在界面上让玩家看到原因
    }
    // 成功就不弹提示了：调用方紧接着就返回主菜单，弹了也来不及看。
    // "回到主菜单"本身就是保存成功的反馈
    return true;
}

LevelDesign::PickAction LevelDesign::handlePickEvent(sf::RenderWindow& window, const sf::Event& event) {
    const int n = static_cast<int>(mapNames.size());
    if (n <= 0) return PickAction::Cancel;
    const int pages = pickPageCount();

    if (event.type == sf::Event::KeyPressed) {
        switch (event.key.code) {
            case sf::Keyboard::Escape:
                return PickAction::Cancel; // 取消选择，回关卡列表（不做任何替换）
            case sf::Keyboard::Left:
            case sf::Keyboard::A:
                pickIndex = (pickIndex - 1 + n) % n;
                break;
            case sf::Keyboard::Right:
            case sf::Keyboard::D:
                pickIndex = (pickIndex + 1) % n;
                break;
            case sf::Keyboard::Up:
            case sf::Keyboard::W:
                pickIndex = (pickIndex - PICK_COLS % n + n) % n;
                break;
            case sf::Keyboard::Down:
            case sf::Keyboard::S:
                pickIndex = (pickIndex + PICK_COLS) % n;
                break;
            case sf::Keyboard::Enter:
            case sf::Keyboard::Space:
                return pickConfirm() ? PickAction::Confirm : PickAction::None;
            default:
                return PickAction::None;
        }
        pickPage = pickIndex / PICK_PER_PAGE; // 光标换页时自动翻页
        return PickAction::None;
    }

    if (event.type == sf::Event::MouseWheelScrolled && pages > 1) {
        if (event.mouseWheelScroll.delta > 0.f) pickPage = (pickPage - 1 + pages) % pages;
        else if (event.mouseWheelScroll.delta < 0.f) pickPage = (pickPage + 1) % pages;
        pickIndex = std::min(pickPage * PICK_PER_PAGE, n - 1); // 光标跳到新页第一张
        return PickAction::None;
    }

    if (event.type == sf::Event::MouseMoved) {
        const sf::Vector2f mouse = ViewUtil::toLogical(window, event.mouseMove.x, event.mouseMove.y);
        for (int slot = 0; slot < PICK_PER_PAGE; ++slot) {
            const int index = pickPage * PICK_PER_PAGE + slot;
            if (index >= n) break;
            if (pickCardRect(slot).contains(mouse)) {
                pickIndex = index;
                break;
            }
        }
        return PickAction::None;
    }

    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mouse = ViewUtil::mousePosition(window);
        if (pickSaveRect.contains(mouse.x, mouse.y)) {
            return pickConfirm() ? PickAction::Confirm : PickAction::None;
        }
        for (int slot = 0; slot < PICK_PER_PAGE; ++slot) {
            const int index = pickPage * PICK_PER_PAGE + slot;
            if (index >= n) break;
            if (pickCardRect(slot).contains(mouse)) {
                pickIndex = index;
                break;
            }
        }
    }
    return PickAction::None;
}

int LevelDesign::run(sf::RenderWindow& window) {
    // 一张地图都没有：只显示提示，任意键/点击返回（没有可设计的内容）
    if (mapNames.empty()) {
        while (window.isOpen()) {
            sf::Event event{};
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return -1;
                }
                if (event.type == sf::Event::KeyPressed || event.type == sf::Event::MouseButtonPressed) {
                    return -1;
                }
            }
            ViewUtil::apply(window); // 逻辑坐标适配
            window.clear(sf::Color(10, 10, 10));
            draw(window);
            window.display();
        }
        return -1;
    }

    sf::Clock clock;
    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        toast.update(dt);

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return -1;
            }

            // 提示框显示期间：任意键/点击先关掉提示
            if (toast.visible()) {
                if (event.type == sf::Event::KeyPressed || event.type == sf::Event::MouseButtonPressed) {
                    toast.dismiss();
                }
                continue;
            }

            // —— 地图选择层：整层接管事件 ——
            if (mode == Mode::Picking) {
                switch (handlePickEvent(window, event)) {
                    case PickAction::Confirm:
                        return 0; // 已替换 + 写盘成功 → 回主菜单
                    case PickAction::Cancel:
                        mode = Mode::Browse; // 取消：回关卡列表，配置不变
                        break;
                    case PickAction::Close:
                        window.close();
                        return -1;
                    case PickAction::None:
                    default:
                        break;
                }
                continue;
            }

            if (event.type == sf::Event::KeyPressed) {
                switch (event.key.code) {
                    case sf::Keyboard::Escape:
                        return -1; // 不保存返回
                    case sf::Keyboard::Up:
                    case sf::Keyboard::W:
                        cursor = (cursor - 1 + Level::COUNT) % Level::COUNT;
                        break;
                    case sf::Keyboard::Down:
                    case sf::Keyboard::S:
                        cursor = (cursor + 1) % Level::COUNT;
                        break;
                    case sf::Keyboard::Left:
                    case sf::Keyboard::A:
                        switchMap(cursor, -1);
                        break;
                    case sf::Keyboard::Right:
                    case sf::Keyboard::D:
                        switchMap(cursor, +1);
                        break;
                    case sf::Keyboard::Enter:
                    case sf::Keyboard::Space:
                        openPicker(); // 和点「选择地图」按钮一个效果
                        break;
                    default:
                        break;
                }
            }

            // 滚轮：在鼠标所在的那一关上换地图
            if (event.type == sf::Event::MouseWheelScrolled) {
                const sf::Vector2f mouse = ViewUtil::mousePosition(window);
                const int idx = itemAt(mouse);
                if (idx >= 0) {
                    cursor = idx;
                    if (event.mouseWheelScroll.delta != 0.f) {
                        switchMap(idx, event.mouseWheelScroll.delta > 0.f ? -1 : +1);
                    }
                }
            }

            if (event.type == sf::Event::MouseMoved) {
                const sf::Vector2f mouse = ViewUtil::toLogical(window, event.mouseMove.x, event.mouseMove.y);
                const int idx = itemAt(mouse);
                if (idx >= 0) cursor = idx;
            }

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f mouse = ViewUtil::mousePosition(window);
                if (selectMapButtonRect.contains(mouse.x, mouse.y)) {
                    openPicker();
                    break;
                }
                const int idx = itemAt(mouse);
                if (idx >= 0) {
                    // 点已经选中的那一关 = 直接翻到下一张地图；点别的关卡 = 先切过去
                    if (idx == cursor) switchMap(idx, +1);
                    else cursor = idx;
                }
            }
        }

        ViewUtil::apply(window); // 逻辑坐标适配（窗口 / 全屏切换后自动跟上）
        window.clear(sf::Color(10, 10, 10));
        draw(window);
        window.display();
    }
    return -1; // 窗口被关闭
}

void LevelDesign::drawText(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true); // resetRect=true：换纹理时必须重置，否则沿用上一张的宽高
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(cx, cy));
    window.draw(sprite);
}

void LevelDesign::drawTextLeft(sf::RenderWindow& window, const sf::Texture& tex, float leftX, float cy) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(leftX, cy));
    window.draw(sprite);
}

void LevelDesign::drawPicker(sf::RenderWindow& window) {
    const float winW = GameConfig::WINDOW_WIDTH;
    const int n = static_cast<int>(mapNames.size());
    const int pages = pickPageCount();

    window.draw(pickOverlay);

    // 标题跟着关卡走（"第 N 关 · 选择地图"），只在关卡变化时重建
    if (renderedPickLevel != cursor) {
        pickTitleTexture = makeTextTexture("第 " + std::to_string(cursor + 1) + " 关   ·   选择地图",
                                           56, SELECT_COLOR);
        renderedPickLevel = cursor;
    }
    drawText(window, pickTitleTexture, winW / 2.f, PICK_TITLE_Y);
    drawText(window, pickHintTexture, winW / 2.f, PICK_HINT_Y);

    for (int slot = 0; slot < PICK_PER_PAGE; ++slot) {
        const int index = pickPage * PICK_PER_PAGE + slot;
        if (index >= n) break;

        const sf::FloatRect card = pickCardRect(slot);
        const bool isCursor = (index == pickIndex);
        const bool inUse = (index == chosen[static_cast<size_t>(cursor)]);

        pickCardBg.setSize(sf::Vector2f(card.width, card.height));
        pickCardBg.setPosition(card.left, card.top);
        pickCardBg.setOutlineColor(isCursor ? sf::Color(255, 215, 90) : sf::Color(70, 70, 70));
        window.draw(pickCardBg);

        // 缩略图（黑底 + 图片，小图已经是 480×320，1:1 直接画）
        pickThumbBg.setSize(sf::Vector2f(PICK_THUMB_W, PICK_THUMB_H));
        pickThumbBg.setPosition(card.left, card.top);
        window.draw(pickThumbBg);
        const sf::Texture& thumb = pickThumbs[static_cast<size_t>(index)];
        if (thumb.getSize().x > 0) {
            sprite.setTexture(thumb, true);
            sprite.setOrigin(sf::Vector2f(0.f, 0.f));
            sprite.setPosition(sf::Vector2f(card.left, card.top));
            window.draw(sprite);
        }

        // 地图名（缩略图正下方居中）
        if (index < static_cast<int>(pickNameTextures.size())) {
            const sf::Texture& nameTex = pickNameTextures[static_cast<size_t>(index)];
            if (nameTex.getSize().x > 0) {
                sprite.setTexture(nameTex, true);
                sprite.setOrigin(sf::Vector2f(static_cast<float>(nameTex.getSize().x) / 2.f,
                                              static_cast<float>(nameTex.getSize().y) / 2.f));
                sprite.setPosition(sf::Vector2f(card.left + PICK_CARD_W / 2.f,
                                                card.top + PICK_THUMB_H + PICK_NAME_OFFSET_Y));
                window.draw(sprite);
            }
        }

        // 「使用中」：这一关当前正用着这张图（换成别张之前，一眼能看到原来选的是哪张）
        if (inUse) {
            inUseBar.setSize(sf::Vector2f(PICK_CARD_W, 8.f));
            inUseBar.setPosition(card.left, card.top);
            window.draw(inUseBar);

            const float chipX = card.left + PICK_CARD_W - IN_USE_CHIP_W - 10.f;
            const float chipY = card.top + 12.f;
            inUseChipBg.setSize(sf::Vector2f(IN_USE_CHIP_W, IN_USE_CHIP_H));
            inUseChipBg.setPosition(chipX, chipY);
            window.draw(inUseChipBg);
            drawText(window, inUseTagTexture, chipX + IN_USE_CHIP_W / 2.f, chipY + IN_USE_CHIP_H / 2.f);
        }

        // 选中卡片加一圈高亮框
        if (isCursor) {
            pickCardFrame.setSize(sf::Vector2f(card.width, card.height));
            pickCardFrame.setPosition(card.left, card.top);
            window.draw(pickCardFrame);
        }
    }

    // 底部：多于一页时显示页码，否则显示地图张数（两者同一行，不叠加）
    if (pages > 1) {
        if (pickPage != renderedPickPage) {
            pickPageTexture = makeTextTexture(
                    "第 " + std::to_string(pickPage + 1) + " / " + std::to_string(pages) +
                    " 页（滚轮翻页）· 共 " + std::to_string(n) + " 张地图",
                    26, DIM_COLOR);
            renderedPickPage = pickPage;
        }
        drawText(window, pickPageTexture, winW / 2.f, PICK_FOOT_Y);
    } else {
        drawText(window, pickFootTexture, winW / 2.f, PICK_FOOT_Y);
    }

    // 「保存并返回」（鼠标悬停变亮）
    const sf::Vector2f mouse = ViewUtil::mousePosition(window);
    const bool hot = pickSaveRect.contains(mouse.x, mouse.y);
    pickSaveBg.setFillColor(hot ? sf::Color(255, 236, 150) : sf::Color(255, 215, 90));
    window.draw(pickSaveBg);
    drawText(window, pickSaveTexture, pickSaveRect.left + pickSaveRect.width / 2.f,
             pickSaveRect.top + pickSaveRect.height / 2.f);
}

void LevelDesign::draw(sf::RenderWindow& window) {
    const float winW = GameConfig::WINDOW_WIDTH;

    drawText(window, titleTexture, winW / 2.f, 76.f);
    drawText(window, hintTexture, winW / 2.f, 148.f);
    drawText(window, footerTexture, winW / 2.f, GameConfig::WINDOW_HEIGHT - 46.f);

    if (mapNames.empty()) {
        drawText(window, emptyTexture, winW / 2.f, GameConfig::WINDOW_HEIGHT / 2.f);
        toast.draw(window);
        return;
    }

    // —— 左侧：7 个关卡条目 ——
    listBg.setSize(sf::Vector2f(LIST_W + 24.f, static_cast<float>(Level::COUNT) * ITEM_H + 10.f));
    listBg.setPosition(LIST_X - 12.f, LIST_TOP - 12.f);
    window.draw(listBg);

    for (int i = 0; i < Level::COUNT; ++i) {
        const sf::FloatRect r = itemRect(i);
        const bool active = (i == cursor);

        itemBg.setSize(sf::Vector2f(r.width, r.height));
        itemBg.setPosition(r.left, r.top);
        itemBg.setFillColor(active ? sf::Color(48, 34, 18, 240) : sf::Color(26, 26, 26, 220));
        window.draw(itemBg);

        if (active) {
            itemFrame.setSize(sf::Vector2f(r.width, r.height));
            itemFrame.setPosition(r.left, r.top);
            window.draw(itemFrame);
        }

        drawTextLeft(window, levelTextures[i], r.left + 30.f, r.top + r.height / 2.f);

        // 地图名右对齐（用 setOrigin 把锚点挪到右边缘）
        const sf::Texture& nameTex = mapNameTextures[i];
        if (nameTex.getSize().x > 0) {
            sprite.setTexture(nameTex, true);
            sprite.setOrigin(sf::Vector2f(static_cast<float>(nameTex.getSize().x),
                                          static_cast<float>(nameTex.getSize().y) / 2.f));
            sprite.setPosition(sf::Vector2f(r.left + r.width - 30.f, r.top + r.height / 2.f));
            window.draw(sprite);
        }
    }

    // —— 右侧：当前关所选地图的缩略图 ——
    thumbBg.setSize(sf::Vector2f(THUMB_W, THUMB_H));
    thumbBg.setPosition(THUMB_X, THUMB_Y);
    window.draw(thumbBg);

    const size_t mapIdx = static_cast<size_t>(chosen[static_cast<size_t>(cursor)]);
    if (mapIdx < mapThumbs.size() && mapThumbs[mapIdx].getSize().x > 0) {
        sprite.setTexture(mapThumbs[mapIdx], true);
        sprite.setOrigin(sf::Vector2f(0.f, 0.f));
        sprite.setPosition(sf::Vector2f(THUMB_X, THUMB_Y));
        window.draw(sprite);
    }

    thumbFrame.setSize(sf::Vector2f(THUMB_W, THUMB_H));
    thumbFrame.setPosition(THUMB_X, THUMB_Y);
    window.draw(thumbFrame);

    // 缩略图上方的标题：第 N 关 · 地图名（只在选中关卡变化时重建）
    if (renderedTitleLevel != cursor) {
        titleLevelTexture = makeTextTexture(
                "第 " + std::to_string(cursor + 1) + " 关   ·   " + mapNames[mapIdx],
                44, SELECT_COLOR);
        renderedTitleLevel = cursor;
    }
    drawText(window, titleLevelTexture, THUMB_X + THUMB_W / 2.f, THUMB_Y - 54.f);

    // —— 「选择地图」按钮（鼠标悬停变色）——
    const sf::Vector2f mouse = ViewUtil::mousePosition(window);
    const bool hot = selectMapButtonRect.contains(mouse.x, mouse.y);
    selectMapButtonBg.setFillColor(hot ? sf::Color(255, 236, 150) : sf::Color(255, 215, 90));
    window.draw(selectMapButtonBg);
    drawText(window, selectMapButtonTexture, selectMapButtonRect.left + selectMapButtonRect.width / 2.f,
             selectMapButtonRect.top + selectMapButtonRect.height / 2.f);

    // —— 地图选择层（整层盖在最上面，弹出提示还压在它上面）——
    if (mode == Mode::Picking) drawPicker(window);

    toast.draw(window);
}
