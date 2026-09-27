#include "MapSelect.h"

#include <algorithm>

#include "common/GameConfig.h"
#include "map/MapFile.h"
#include "ui/TextTexture.h"
#include "ui/ViewUtil.h"

namespace {

    constexpr float CARD_W = 480.f;
    constexpr float CARD_H = 420.f;
    constexpr float THUMB_W = 480.f;
    constexpr float THUMB_H = 320.f;   // ≈3:2 卡片版面（地图本身 19×13 ≈ 1.46:1，拉伸形变 <3%）
    constexpr float CARD_GAP_X = 40.f;
    constexpr float CARD_GAP_Y = 60.f;
    constexpr float CARDS_TOP = 250.f;
    constexpr float CARDS_LEFT = 120.f;
    constexpr float DOUBLE_CLICK_SECONDS = 0.45f;

} // namespace

sf::FloatRect MapSelect::cardRect(int slot) {
    const int col = slot % COLS_PER_PAGE;
    const int row = slot / COLS_PER_PAGE;
    return sf::FloatRect(CARDS_LEFT + static_cast<float>(col) * (CARD_W + CARD_GAP_X),
                         CARDS_TOP + static_cast<float>(row) * (CARD_H + CARD_GAP_Y),
                         CARD_W, CARD_H);
}

MapSelect::MapSelect() {
    titleTexture = makeTextTexture("修改地图", 64, sf::Color(232, 60, 50));
    hintTexture = makeTextTexture("双击缩略图即可进入编辑；← → / 滚轮 翻页；Esc 返回", 34,
                                  sf::Color(200, 200, 200));
    emptyTexture = makeTextTexture("地图目录里还没有地图文件，请先回主菜单用「新建地图」创建一张", 40,
                                   sf::Color(255, 190, 120));
    footerTexture = makeTextTexture("缩略图按地图文件真实布局渲染", 26, sf::Color(130, 130, 130));
    badFileTexture = makeTextTexture("文件读取失败", 34, sf::Color(255, 120, 110));

    cardBg.setFillColor(sf::Color(22, 22, 22, 240));
    cardBg.setOutlineThickness(3.f);
    cardFrame.setFillColor(sf::Color::Transparent);
    cardFrame.setOutlineThickness(5.f);
    cardFrame.setOutlineColor(sf::Color(255, 215, 90));
    fieldBg.setFillColor(sf::Color::Black);
    scrollBar.setFillColor(sf::Color(200, 200, 200));

    // —— 枚举地图文件并按真实布局渲染缩略图 ——
    Map map; // 复用同一个 Map 实例渲染所有缩略图（内部纹理只加载一次）
    sf::RenderTexture rt;
    const bool rtOk = rt.create(static_cast<unsigned>(Map::COLS) * static_cast<unsigned>(Map::TILE_SIZE),
                                static_cast<unsigned>(Map::ROWS) * static_cast<unsigned>(Map::TILE_SIZE));

    const auto files = MapFile::list();
    for (const auto& file : files) {
        Entry entry;
        entry.name = file.first;
        entry.path = file.second;

        std::vector<std::string> rows;
        if (!MapFile::load(file.second, rows)) {
            entry.readable = false;
            entry.nameTexture = makeTextTexture(entry.name + "（读取失败）", 40, sf::Color(255, 120, 110));
            entries.push_back(std::move(entry));
            continue;
        }
        if (rtOk) {
            map.applyLayout(rows);
            rt.clear(sf::Color::Black);
            map.draw(rt);
            rt.display();

            // 整幅图缩到缩略图尺寸（等比例，取最近邻采样）
            const sf::Image full = rt.getTexture().copyToImage();
            sf::Image small;
            small.create(static_cast<unsigned>(THUMB_W), static_cast<unsigned>(THUMB_H), sf::Color::Black);
            const unsigned srcW = full.getSize().x;
            const unsigned srcH = full.getSize().y;
            for (unsigned y = 0; y < static_cast<unsigned>(THUMB_H); ++y) {
                const unsigned sy = static_cast<unsigned>(static_cast<float>(y) * static_cast<float>(srcH) /
                                                           THUMB_H);
                for (unsigned x = 0; x < static_cast<unsigned>(THUMB_W); ++x) {
                    const unsigned sx = static_cast<unsigned>(static_cast<float>(x) * static_cast<float>(srcW) /
                                                               THUMB_W);
                    small.setPixel(x, y, full.getPixel(sx, sy));
                }
            }
            entry.thumb.loadFromImage(small);
        }
        entry.nameTexture = makeTextTexture(entry.name, 40, sf::Color(235, 235, 235));
        entries.push_back(std::move(entry));
    }
}

bool MapSelect::run(sf::RenderWindow& window, std::string& outName, std::vector<std::string>& outRows) {
    sf::Clock clock;
    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        clockSeconds += dt;
        toast.update(dt);

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                return false;
            }

            // 弹出提示时：任意键/点击关闭
            if (toast.visible()) {
                if (event.type == sf::Event::KeyPressed || event.type == sf::Event::MouseButtonPressed) {
                    toast.dismiss();
                }
                continue;
            }

            if (event.type == sf::Event::KeyPressed) {
                const int pages = std::max(1, (static_cast<int>(entries.size()) + PER_PAGE - 1) / PER_PAGE);
                switch (event.key.code) {
                    case sf::Keyboard::Escape:
                        return false; // 回上一级
                    case sf::Keyboard::Left:
                    case sf::Keyboard::A:
                        page = (page - 1 + pages) % pages;
                        selected = page * PER_PAGE;
                        break;
                    case sf::Keyboard::Right:
                    case sf::Keyboard::D:
                        page = (page + 1) % pages;
                        selected = page * PER_PAGE;
                        break;
                    case sf::Keyboard::Up:
                    case sf::Keyboard::W:
                        selected = (selected - 1 + static_cast<int>(entries.size())) %
                                   static_cast<int>(entries.size());
                        page = selected / PER_PAGE;
                        break;
                    case sf::Keyboard::Down:
                    case sf::Keyboard::S:
                        selected = (selected + 1) % static_cast<int>(entries.size());
                        page = selected / PER_PAGE;
                        break;
                    case sf::Keyboard::Enter:
                    case sf::Keyboard::Space: {
                        // 回车 = 打开当前光标所在的卡片
                        if (!entries.empty()) {
                            Entry& e = entries[static_cast<size_t>(selected)];
                            if (!e.readable || !MapFile::load(e.path, outRows)) {
                                toast.show("打开失败：地图「" + e.name + "」读取失败", false);
                                break;
                            }
                            outName = e.name;
                            return true;
                        }
                        break;
                    }
                    default:
                        break;
                }
            }

            if (event.type == sf::Event::MouseWheelScrolled) {
                const int pages = std::max(1, (static_cast<int>(entries.size()) + PER_PAGE - 1) / PER_PAGE);
                if (pages > 1) {
                    if (event.mouseWheelScroll.delta > 0.f) page = (page - 1 + pages) % pages;
                    else if (event.mouseWheelScroll.delta < 0.f) page = (page + 1) % pages;
                    selected = page * PER_PAGE; // 光标跳到新页第一张
                }
            }

            if (event.type == sf::Event::MouseMoved) {
                // 悬停选中
                const sf::Vector2f mouse = ViewUtil::toLogical(window, event.mouseMove.x, event.mouseMove.y);
                for (int slot = 0; slot < PER_PAGE; ++slot) {
                    const int index = page * PER_PAGE + slot;
                    if (index >= static_cast<int>(entries.size())) break;
                    if (cardRect(slot).contains(mouse)) {
                        selected = index;
                        break;
                    }
                }
            }

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f mouse = ViewUtil::mousePosition(window);
                for (int slot = 0; slot < PER_PAGE; ++slot) {
                    const int index = page * PER_PAGE + slot;
                    if (index >= static_cast<int>(entries.size())) break;
                    if (!cardRect(slot).contains(mouse)) continue;
                    selected = index;

                    // 双击判定：同一张卡片 0.45 秒内点第二次即进入修改
                    const bool doubleClick = (index == lastClickIndex) &&
                                             (clockSeconds - lastClickTime <= DOUBLE_CLICK_SECONDS);
                    lastClickIndex = index;
                    lastClickTime = clockSeconds;
                    if (!doubleClick) break;

                    Entry& e = entries[static_cast<size_t>(index)];
                    if (!e.readable || !MapFile::load(e.path, outRows)) {
                        toast.show("打开失败：地图「" + e.name + "」读取失败", false);
                        break;
                    }
                    outName = e.name;
                    return true;
                }
            }
        }

        ViewUtil::apply(window); // 逻辑坐标适配
        window.clear(sf::Color(10, 10, 10));
        draw(window);
        window.display();
    }
    return false;
}

void MapSelect::drawText(sf::RenderWindow& window, const sf::Texture& tex, float cx, float cy) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(cx, cy));
    window.draw(sprite);
}

void MapSelect::draw(sf::RenderWindow& window) {
    const float winW = GameConfig::WINDOW_WIDTH;

    drawText(window, titleTexture, winW / 2.f, 80.f);
    drawText(window, hintTexture, winW / 2.f, 160.f);
    drawText(window, footerTexture, winW / 2.f, GameConfig::WINDOW_HEIGHT - 40.f);

    if (entries.empty()) {
        drawText(window, emptyTexture, winW / 2.f, GameConfig::WINDOW_HEIGHT / 2.f);
        toast.draw(window); // 提示依然要画在最上层
        return;
    }

    const int pages = std::max(1, (static_cast<int>(entries.size()) + PER_PAGE - 1) / PER_PAGE);

    for (int slot = 0; slot < PER_PAGE; ++slot) {
        const int index = page * PER_PAGE + slot;
        if (index >= static_cast<int>(entries.size())) break;

        const sf::FloatRect card = cardRect(slot);
        const Entry& entry = entries[static_cast<size_t>(index)];

        cardBg.setSize(sf::Vector2f(card.width, card.height));
        cardBg.setOutlineColor(index == selected ? sf::Color(255, 215, 90) : sf::Color(70, 70, 70));
        cardBg.setPosition(sf::Vector2f(card.left, card.top));
        window.draw(cardBg);

        // 缩略图（黑底 + 图片）
        fieldBg.setSize(sf::Vector2f(THUMB_W, THUMB_H));
        fieldBg.setPosition(sf::Vector2f(card.left, card.top));
        window.draw(fieldBg);
        if (entry.thumb.getSize().x > 0) {
            sprite.setTexture(entry.thumb, true);
            sprite.setOrigin(sf::Vector2f(0.f, 0.f));
            sprite.setPosition(sf::Vector2f(card.left, card.top));
            window.draw(sprite);
        } else {
            drawText(window, badFileTexture, card.left + THUMB_W / 2.f, card.top + THUMB_H / 2.f);
        }

        // 地图名（读取失败的用红字，纹理在构造时已生成好）
        if (entry.nameTexture.getSize().x > 0) {
            sprite.setTexture(entry.nameTexture, true);
            sprite.setOrigin(sf::Vector2f(static_cast<float>(entry.nameTexture.getSize().x) / 2.f,
                                          static_cast<float>(entry.nameTexture.getSize().y) / 2.f));
            sprite.setPosition(sf::Vector2f(card.left + CARD_W / 2.f, card.top + THUMB_H + 50.f));
            window.draw(sprite);
        }

        // 选中卡片加一圈高亮框
        if (index == selected) {
            cardFrame.setSize(sf::Vector2f(card.width, card.height));
            cardFrame.setPosition(sf::Vector2f(card.left, card.top));
            window.draw(cardFrame);
        }
    }

    // 页码 / 翻页指示（页码变化时才重建文字纹理）
    if (pages > 1) {
        if (page != renderedPage) {
            pageTexture = makeTextTexture("第 " + std::to_string(page + 1) + " / " + std::to_string(pages) +
                                          " 页（← → 翻页）", 34, sf::Color(220, 220, 220));
            renderedPage = page;
        }
        drawText(window, pageTexture, winW / 2.f, GameConfig::WINDOW_HEIGHT - 100.f);
    }

    toast.draw(window);
}
