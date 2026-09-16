#include "LoadGame.h"

#include <algorithm>

#include "audio/Audio.h"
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
    const sf::Color BUTTON_TEXT(20, 20, 20);    // 金色按钮上的深色字

} // namespace

sf::FloatRect LoadGame::rowRect(int visibleRow) {
    // 每行留 14px 间隙，视觉上把各条存档分开；实际内容高 = ITEM_H - 14
    return sf::FloatRect(LIST_X, LIST_TOP + static_cast<float>(visibleRow) * ITEM_H,
                         LIST_W, ITEM_H - 14.f);
}

int LoadGame::visibleCount() const {
    return std::min(MAX_VISIBLE, static_cast<int>(slots.size()));
}

sf::FloatRect LoadGame::loadButtonRect() {
    return sf::FloatRect(LOAD_BUTTON_X, BUTTON_Y, BUTTON_W, BUTTON_H);
}

sf::FloatRect LoadGame::deleteButtonRect() {
    return sf::FloatRect(DELETE_BUTTON_X, BUTTON_Y, BUTTON_W, BUTTON_H);
}

int LoadGame::rowAt(const sf::Vector2f& point) const {
    for (int vr = 0; vr < visibleCount(); ++vr) {
        if (rowRect(vr).contains(point.x, point.y)) {
            const int idx = scroll + vr;
            return (idx < static_cast<int>(slots.size())) ? idx : -1;
        }
    }
    return -1;
}

LoadGame::LoadGame() {
    titleTexture = makeTextTexture("加载游戏", 62, TITLE_COLOR);
    hintTexture = makeTextTexture("选一条存档，按回车或点「加载」从那一关继续打", 32, HINT_COLOR);
    footerTexture = makeTextTexture(
            "↑↓ / W S / 滚轮 选存档     回车 / 左键 加载     Delete 删除选中     Esc 返回主菜单",
            30, DIM_COLOR);
    emptyTexture = makeTextTexture(
            "还没有任何存档。游戏中按 Esc，选「保存并退出游戏」就能存一条", 38, sf::Color(255, 190, 120));
    confirmTexture = makeTextTexture(
            "再按一次 Delete（或再点「删除选中」）确认删除，3 秒内有效", 32, sf::Color(255, 120, 100));
    loadButtonTexture = makeTextTexture("加 载", 42, BUTTON_TEXT);
    deleteButtonTexture = makeTextTexture("删除选中", 42, sf::Color(235, 235, 235));

    // —— 7 关的设定（取每关用的地图名来渲染缩略图）——
    levels = Level::load();
    buildThumbnails();

    // —— 现有存档 ——
    reloadSlots();

    // —— 静态装饰 ——
    listBg.setFillColor(sf::Color(18, 18, 18, 235));
    listBg.setOutlineThickness(2.f);
    listBg.setOutlineColor(sf::Color(60, 60, 60));

    rowBg.setFillColor(sf::Color(26, 26, 26, 220));

    rowFrame.setFillColor(sf::Color::Transparent);
    rowFrame.setOutlineThickness(4.f);
    rowFrame.setOutlineColor(SELECT_COLOR);

    thumbBg.setFillColor(sf::Color::Black);

    thumbFrame.setFillColor(sf::Color::Transparent);
    thumbFrame.setOutlineThickness(3.f);
    thumbFrame.setOutlineColor(sf::Color(90, 90, 90));

    // —— 两个按钮的底：尺寸和位置是固定的，构造时设一次；draw 里只改颜色 ——
    //    注意必须在这里 setSize/setPosition：RectangleShape 默认尺寸是 0，
    //    只在 draw 里改颜色的话，按钮底根本画不出来（踩过）
    loadButtonBg.setSize(sf::Vector2f(BUTTON_W, BUTTON_H));
    loadButtonBg.setPosition(LOAD_BUTTON_X, BUTTON_Y);
    loadButtonBg.setFillColor(SELECT_COLOR);

    deleteButtonBg.setSize(sf::Vector2f(BUTTON_W, BUTTON_H));
    deleteButtonBg.setPosition(DELETE_BUTTON_X, BUTTON_Y);
    deleteButtonBg.setFillColor(sf::Color(130, 40, 34));

    scrollTrack.setFillColor(sf::Color(40, 40, 40));
    scrollThumb.setFillColor(sf::Color(120, 120, 120));
}

void LoadGame::buildThumbnails() {
    levelThumbs.clear();
    levelThumbs.resize(levels.size()); // 7 张，渲染失败的那张尺寸为 0，绘制时会跳过
    if (levels.empty()) return;

    Map map; // 复用同一个 Map 实例渲染所有缩略图（内部纹理只加载一次）
    sf::RenderTexture full;
    const bool okFull = full.create(
            static_cast<unsigned>(Map::COLS) * static_cast<unsigned>(Map::TILE_SIZE),
            static_cast<unsigned>(Map::ROWS) * static_cast<unsigned>(Map::TILE_SIZE));
    if (!okFull) return;

    sf::RenderTexture small;
    const bool okSmall = small.create(static_cast<unsigned>(THUMB_W), static_cast<unsigned>(THUMB_H));
    if (!okSmall) return;

    const std::string dir = MapFile::directory();
    for (size_t i = 0; i < levels.size(); ++i) {
        std::vector<std::string> rows;
        if (!MapFile::load(dir + levels[i].mapName + ".txt", rows)) continue; // 地图被删了就留空

        map.applyLayout(rows);
        full.clear(sf::Color::Black);
        map.draw(full);
        full.display();

        // 交给 GPU 缩放（比逐像素 copyToImage 快得多），保持像素风不插值
        sf::Sprite scaled(full.getTexture());
        scaled.setScale(THUMB_W / static_cast<float>(full.getSize().x),
                        THUMB_H / static_cast<float>(full.getSize().y));
        small.clear(sf::Color::Black);
        small.draw(scaled);
        small.display();

        levelThumbs[i] = small.getTexture();
    }
}

void LoadGame::reloadSlots() {
    slots = SaveGame::list();

    // 每行的文字（关卡名 / 时间）随存档走，重新生成一遍
    rowLevelTexts.clear();
    rowTimeTexts.clear();
    rowLevelTexts.reserve(slots.size());
    rowTimeTexts.reserve(slots.size());
    for (const SaveGame::Slot& s : slots) {
        rowLevelTexts.push_back(makeTextTexture("关卡 " + std::to_string(s.levelIndex), 46, ITEM_COLOR));
        rowTimeTexts.push_back(makeTextTexture(s.timeText, 36, DIM_COLOR));
    }

    pendingDelete = -1;
    confirmTimer = 0.f;
    renderedPreviewKey.clear(); // 强制重建右侧预览标题

    if (slots.empty()) {
        cursor = 0;
        scroll = 0;
        return;
    }
    const int n = static_cast<int>(slots.size());
    cursor = std::clamp(cursor, 0, n - 1);
    scroll = std::clamp(scroll, 0, std::max(0, n - MAX_VISIBLE));
}

void LoadGame::moveCursor(int step) {
    if (slots.empty()) return;
    const int n = static_cast<int>(slots.size());
    cursor = ((cursor + step) % n + n) % n; // 循环
    if (cursor < scroll) scroll = cursor;
    if (cursor >= scroll + MAX_VISIBLE) scroll = cursor - MAX_VISIBLE + 1;
    scroll = std::clamp(scroll, 0, std::max(0, n - MAX_VISIBLE));
}

void LoadGame::requestDelete() {
    if (slots.empty()) return;

    // 第一次：只记下待删项，让玩家再确认一次（存档删了找不回来）
    if (pendingDelete != cursor) {
        pendingDelete = cursor;
        confirmTimer = CONFIRM_SECONDS;
        return;
    }

    // 第二次：真删
    const std::string what = "关卡 " + std::to_string(slots[cursor].levelIndex) +
                             "  ·  " + slots[cursor].timeText;
    if (!SaveGame::erase(slots[cursor])) {
        pendingDelete = -1;
        toast.show("删除失败：无法删除存档文件", false);
        return;
    }
    Audio::instance().play(Audio::Click);
    reloadSlots(); // 重新枚举 + 重建行文字（内部会清掉待删状态）
    toast.show("已删除存档：" + what, true);
}

int LoadGame::run(sf::RenderWindow& window, int& outLevelIndex) {
    sf::Clock clock;
    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        toast.update(dt);
        if (confirmTimer > 0.f) {
            confirmTimer -= dt;
            if (confirmTimer <= 0.f) pendingDelete = -1; // 超时自动取消待删
        }

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return -2;
            }

            // 提示框显示期间：任意键 / 点击先关掉提示
            if (toast.visible()) {
                if (event.type == sf::Event::KeyPressed || event.type == sf::Event::MouseButtonPressed) {
                    toast.dismiss();
                }
                continue;
            }

            // 一条存档都没有：任意键 / 点击都回主菜单（没有可加载的内容）
            if (slots.empty()) {
                if (event.type == sf::Event::KeyPressed || event.type == sf::Event::MouseButtonPressed) {
                    return -1;
                }
                continue;
            }

            if (event.type == sf::Event::KeyPressed) {
                switch (event.key.code) {
                    case sf::Keyboard::Escape:
                        return -1;
                    case sf::Keyboard::Up:
                    case sf::Keyboard::W:
                        pendingDelete = -1;
                        moveCursor(-1);
                        break;
                    case sf::Keyboard::Down:
                    case sf::Keyboard::S:
                        pendingDelete = -1;
                        moveCursor(+1);
                        break;
                    case sf::Keyboard::Delete:
                        requestDelete();
                        break;
                    case sf::Keyboard::Enter:
                    case sf::Keyboard::Space:
                        Audio::instance().play(Audio::Click);
                        pendingDelete = -1;
                        outLevelIndex = slots[static_cast<size_t>(cursor)].levelIndex;
                        return 0;
                    default:
                        break;
                }
            }

            // 滚轮：上下换存档（列表会跟着滚）
            if (event.type == sf::Event::MouseWheelScrolled && event.mouseWheelScroll.delta != 0.f) {
                pendingDelete = -1;
                moveCursor(event.mouseWheelScroll.delta > 0.f ? -1 : +1);
            }

            if (event.type == sf::Event::MouseMoved) {
                const sf::Vector2f m = ViewUtil::toLogical(window, event.mouseMove.x, event.mouseMove.y);
                const int idx = rowAt(m);
                if (idx >= 0) cursor = idx;
            }

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f m = ViewUtil::mousePosition(window);

                if (loadButtonRect().contains(m.x, m.y)) {
                    Audio::instance().play(Audio::Click);
                    pendingDelete = -1;
                    outLevelIndex = slots[static_cast<size_t>(cursor)].levelIndex;
                    return 0;
                }
                if (deleteButtonRect().contains(m.x, m.y)) {
                    requestDelete();
                    continue;
                }
                const int idx = rowAt(m);
                if (idx >= 0) {
                    cursor = idx;     // 点某一行只是选中；加载走回车 /「加载」按钮
                    pendingDelete = -1;
                }
            }
        }

        ViewUtil::apply(window); // 逻辑坐标适配（窗口 / 全屏切换后自动跟上）
        window.clear(sf::Color(10, 10, 10));
        draw(window);
        window.display();
    }
    return -2; // 窗口被关闭
}

void LoadGame::drawText(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true); // resetRect=true：换纹理时必须重置，否则沿用上一张的宽高
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(cx, cy));
    window.draw(sprite);
}

void LoadGame::drawTextLeft(sf::RenderWindow& window, const sf::Texture& tex, float leftX, float cy) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(leftX, cy));
    window.draw(sprite);
}

void LoadGame::draw(sf::RenderWindow& window) {
    const float winW = GameConfig::WINDOW_WIDTH;
    const float winH = GameConfig::WINDOW_HEIGHT;

    drawText(window, titleTexture, winW / 2.f, 76.f);
    drawText(window, hintTexture, winW / 2.f, 150.f);
    drawText(window, footerTexture, winW / 2.f, winH - 46.f);

    // —— 一条存档都没有：只显示提示 ——
    if (slots.empty()) {
        drawText(window, emptyTexture, winW / 2.f, winH / 2.f - 40.f);
        toast.draw(window);
        return;
    }

    // —— 左侧：存档列表 ——
    listBg.setSize(sf::Vector2f(LIST_W + 24.f, static_cast<float>(MAX_VISIBLE) * ITEM_H + 10.f));
    listBg.setPosition(LIST_X - 12.f, LIST_TOP - 12.f);
    window.draw(listBg);

    const int visible = visibleCount();
    for (int vr = 0; vr < visible; ++vr) {
        const int idx = scroll + vr;
        if (idx >= static_cast<int>(slots.size())) break;

        const sf::FloatRect r = rowRect(vr);
        const bool active = (idx == cursor);
        const int levelIndex = slots[static_cast<size_t>(idx)].levelIndex;

        rowBg.setSize(sf::Vector2f(r.width, r.height));
        rowBg.setPosition(r.left, r.top);
        rowBg.setFillColor(active ? sf::Color(48, 34, 18, 240) : sf::Color(26, 26, 26, 220));
        window.draw(rowBg);

        if (active) {
            rowFrame.setSize(sf::Vector2f(r.width, r.height));
            rowFrame.setPosition(r.left, r.top);
            window.draw(rowFrame);
        }

        // 行内小缩略图：直接拿这一关的大缩略图缩小画，不必另存一份纹理
        const size_t ti = static_cast<size_t>(levelIndex - 1);
        if (ti < levelThumbs.size() && levelThumbs[ti].getSize().x > 0) {
            thumbSprite.setTexture(levelThumbs[ti], true);
            thumbSprite.setOrigin(sf::Vector2f(0.f, 0.f));
            thumbSprite.setScale(ROW_THUMB_W / THUMB_W, ROW_THUMB_H / THUMB_H);
            thumbSprite.setPosition(sf::Vector2f(r.left + 22.f, r.top + (r.height - ROW_THUMB_H) / 2.f));
            window.draw(thumbSprite);
        }

        // 关卡名 + 存档时间
        const float textX = r.left + 22.f + ROW_THUMB_W + 40.f;
        drawTextLeft(window, rowLevelTexts[static_cast<size_t>(idx)], textX, r.top + 46.f);
        drawTextLeft(window, rowTimeTexts[static_cast<size_t>(idx)], textX, r.top + 102.f);
    }

    // —— 滚动条（存档不超过 5 条时不显示）——
    if (static_cast<int>(slots.size()) > MAX_VISIBLE) {
        const float trackH = static_cast<float>(MAX_VISIBLE) * ITEM_H;
        const float total = static_cast<float>(slots.size());
        const float thumbH = std::max(40.f, trackH * static_cast<float>(MAX_VISIBLE) / total);
        const float maxScroll = total - static_cast<float>(MAX_VISIBLE);
        const float offset = (maxScroll > 0.f) ? static_cast<float>(scroll) / maxScroll : 0.f;

        scrollTrack.setSize(sf::Vector2f(10.f, trackH));
        scrollTrack.setPosition(LIST_X + LIST_W + 18.f, LIST_TOP);
        window.draw(scrollTrack);

        scrollThumb.setSize(sf::Vector2f(10.f, thumbH));
        scrollThumb.setPosition(LIST_X + LIST_W + 18.f, LIST_TOP + (trackH - thumbH) * offset);
        window.draw(scrollThumb);
    }

    // —— 右侧：选中存档的所在关卡缩略图预览 ——
    const int curLevel = slots[static_cast<size_t>(cursor)].levelIndex;
    const size_t curThumb = static_cast<size_t>(curLevel - 1);

    thumbBg.setSize(sf::Vector2f(THUMB_W, THUMB_H));
    thumbBg.setPosition(THUMB_X, THUMB_Y);
    window.draw(thumbBg);

    if (curThumb < levelThumbs.size() && levelThumbs[curThumb].getSize().x > 0) {
        thumbSprite.setTexture(levelThumbs[curThumb], true);
        thumbSprite.setOrigin(sf::Vector2f(0.f, 0.f));
        thumbSprite.setScale(1.f, 1.f);
        thumbSprite.setPosition(sf::Vector2f(THUMB_X, THUMB_Y));
        window.draw(thumbSprite);
    }

    thumbFrame.setSize(sf::Vector2f(THUMB_W, THUMB_H));
    thumbFrame.setPosition(THUMB_X, THUMB_Y);
    window.draw(thumbFrame);

    // 缩略图上方的标题：关卡 N · 时间（只在选中项变化时重建）
    const std::string key = std::to_string(curLevel) + "|" + slots[static_cast<size_t>(cursor)].timeText;
    if (renderedPreviewKey != key) {
        previewTitleTexture = makeTextTexture(
                "关卡 " + std::to_string(curLevel) + "   ·   " + slots[static_cast<size_t>(cursor)].timeText,
                46, SELECT_COLOR);
        renderedPreviewKey = key;
    }
    drawText(window, previewTitleTexture, THUMB_X + THUMB_W / 2.f, THUMB_Y - 56.f);

    // —— 两个按钮（鼠标悬停变色）——
    const sf::Vector2f mouse = ViewUtil::mousePosition(window);

    const bool loadHot = loadButtonRect().contains(mouse.x, mouse.y);
    loadButtonBg.setFillColor(loadHot ? sf::Color(255, 236, 150) : sf::Color(255, 215, 90));
    window.draw(loadButtonBg);
    drawText(window, loadButtonTexture, LOAD_BUTTON_X + BUTTON_W / 2.f, BUTTON_Y + BUTTON_H / 2.f);

    const bool deleteHot = deleteButtonRect().contains(mouse.x, mouse.y);
    deleteButtonBg.setFillColor(deleteHot ? sf::Color(180, 60, 50) : sf::Color(130, 40, 34));
    window.draw(deleteButtonBg);
    drawText(window, deleteButtonTexture, DELETE_BUTTON_X + BUTTON_W / 2.f, BUTTON_Y + BUTTON_H / 2.f);

    // —— 删除确认提示（等第二次 Delete）——
    if (pendingDelete >= 0) {
        const size_t pi = static_cast<size_t>(pendingDelete);
        if (pi < slots.size() && slots[pi].levelIndex == curLevel) {
            drawText(window, confirmTexture, winW / 2.f, BUTTON_Y + BUTTON_H + 52.f);
        }
    }

    toast.draw(window);
}
