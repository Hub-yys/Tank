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

LevelDesign::LevelDesign() {
    titleTexture = makeTextTexture("关卡设计", 62, TITLE_COLOR);
    hintTexture = makeTextTexture("给每个关卡挑一张地图，选好后按回车保存", 32, HINT_COLOR);
    footerTexture = makeTextTexture(
            "↑↓ / W S 选关卡     ←→ / A D / 滚轮 换地图     回车 保存并返回     Esc 不保存返回",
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

    // —— 保存按钮 ——
    saveButtonTexture = makeTextTexture("保存并返回", 40, BUTTON_TEXT);
    saveButtonRect = sf::FloatRect(THUMB_X + THUMB_W / 2.f - 190.f,
                                   THUMB_Y + THUMB_H + 34.f, 380.f, 86.f);
    saveButtonBg.setSize(sf::Vector2f(saveButtonRect.width, saveButtonRect.height));
    saveButtonBg.setPosition(saveButtonRect.left, saveButtonRect.top);
    saveButtonBg.setFillColor(sf::Color(255, 215, 90));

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

    buildThumbnails();
}

void LevelDesign::buildThumbnails() {
    mapThumbs.clear();
    if (mapNames.empty()) return;
    mapThumbs.resize(mapNames.size());

    Map map; // 复用同一个 Map 实例渲染所有缩略图（内部纹理只加载一次）
    sf::RenderTexture full;
    const bool ok = full.create(static_cast<unsigned>(Map::COLS) * static_cast<unsigned>(Map::TILE_SIZE),
                                static_cast<unsigned>(Map::ROWS) * static_cast<unsigned>(Map::TILE_SIZE));
    if (!ok) return;

    sf::RenderTexture small;
    const bool okSmall = small.create(static_cast<unsigned>(THUMB_W), static_cast<unsigned>(THUMB_H));
    if (!okSmall) return;
    // 注：RenderTexture::getTexture() 在 SFML 2.6 返回的是 const 引用，改不了 smooth。
    //     纹理默认就是不平滑的，正好保留地图素材的像素风。

    for (size_t i = 0; i < mapNames.size(); ++i) {
        std::vector<std::string> rows;
        if (!MapFile::load(MapFile::directory() + mapNames[i] + ".txt", rows)) continue;

        map.applyLayout(rows);
        full.clear(sf::Color::Black);
        map.draw(full);
        full.display();

        // 交给 GPU 缩放（比逐像素 copyToImage 快得多），仍然关掉插值保持像素风
        sf::Sprite scaled(full.getTexture());
        scaled.setScale(THUMB_W / static_cast<float>(full.getSize().x),
                        THUMB_H / static_cast<float>(full.getSize().y));
        small.clear(sf::Color::Black);
        small.draw(scaled);
        small.display();

        mapThumbs[i] = small.getTexture();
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
                        if (saveToDisk()) return 0; // 保存失败时留在界面继续改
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
                const sf::Vector2f mouse(static_cast<float>(event.mouseMove.x),
                                         static_cast<float>(event.mouseMove.y));
                const int idx = itemAt(mouse);
                if (idx >= 0) cursor = idx;
            }

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f mouse = ViewUtil::mousePosition(window);
                if (saveButtonRect.contains(mouse.x, mouse.y)) {
                    if (saveToDisk()) return 0;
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

    // —— 保存按钮（鼠标悬停变色）——
    const sf::Vector2f mouse = ViewUtil::mousePosition(window);
    const bool hot = saveButtonRect.contains(mouse.x, mouse.y);
    saveButtonBg.setFillColor(hot ? sf::Color(255, 236, 150) : sf::Color(255, 215, 90));
    window.draw(saveButtonBg);
    drawText(window, saveButtonTexture,
             saveButtonRect.left + saveButtonRect.width / 2.f,
             saveButtonRect.top + saveButtonRect.height / 2.f);

    toast.draw(window);
}
