#include "MapEditor.h"

#include <algorithm>
#include <fstream>

#include "common/GameConfig.h"
#include "map/MapFile.h"
#include "ui/TextTexture.h"
#include "common/GamePaths.h"
#include "ui/ViewUtil.h"

namespace {

    // —— 侧边栏版面参数 ——
    constexpr float SIDEBAR_X = GameConfig::SIDEBAR_X;
    constexpr float SIDEBAR_CENTER_X = GameConfig::SIDEBAR_X + GameConfig::SIDEBAR_WIDTH / 2.f;
    constexpr float ROWS_TOP = 160.f;      // 元素列表第一行的上边缘
    constexpr float ROW_HEIGHT = 100.f;    // 元素行高
    constexpr float ROW_GAP = 6.f;         // 元素行间距
    constexpr float ICON_BOX = 76.f;       // 元素图标框边长
    constexpr float LABEL_FONT = 30.f;     // 元素名称字号（要在信息栏宽度内放得下）
    constexpr float HINT_FONT = 22.f;      // 侧边栏提示文字字号
    constexpr float BUTTON_HEIGHT = 80.f;
    constexpr float SAVE_BUTTON_Y = 930.f;
    constexpr float CLEAR_BUTTON_Y = 1020.f;
    constexpr float BACK_BUTTON_Y = 1110.f;
    constexpr float RULE_HINT_Y = 1215.f;  // 规则提示第一行 y

    const sf::Color UI_LABEL(200, 200, 200);
    const sf::Color UI_DIM(150, 150, 150);
    const sf::Color UI_SELECTED(255, 255, 160);

    // 图标素材与地图绘制用同一批图片（8×8 像素画，camp 为 16×16）
    bool loadIcon(sf::Texture& tex, const std::string& path) {
        auto readable = [](const std::string& p) {
            std::ifstream f(p, std::ios::binary);
            return f.good();
        };
        const std::string base = GamePaths::root();
        if (readable(base + path) && tex.loadFromFile(base + path)) return true;
        return readable(path) && tex.loadFromFile(path);
    }

} // namespace

MapEditor::MapEditor() {
    buildPalette();
    buildUi();
    canvas.clearAll(); // 新建地图：空白画布
}

void MapEditor::buildPalette() {
    struct Def {
        char code;
        const char* label;
        const char* iconPath; // nullptr = 橡皮（图标用 GDI+ 画个 "×"）
    };
    const Def defs[] = {
            {'W', "W - 砖墙",       "img/map/wall.png"},
            {'S', "S - 石头",       "img/map/stone.png"},
            {'G', "G - 草地",       "img/map/grass.png"},
            {'R', "R - 河流",       "img/map/river0.png"},
            {'I', "I - 冰面",       "img/map/ice.png"},
            {'C', "C - 基地老巢",   "img/map/camp.png"},
            {'.', "橡皮（擦除）",   nullptr},
    };

    palette.clear();
    for (const Def& def : defs) {
        PaletteEntry entry;
        entry.code = def.code;
        entry.label = def.label;
        if (def.iconPath) {
            loadIcon(entry.icon, def.iconPath);
        } else {
            entry.icon = makeTextTexture("×", 56, sf::Color(230, 230, 230));
        }
        // 图标统一缩放到图标框大小（保持比例）
        const sf::Vector2u size = entry.icon.getSize();
        const float longest = static_cast<float>(std::max(size.x, size.y));
        entry.iconScale = (longest > 0.f) ? (ICON_BOX - 14.f) / longest : 1.f;
        // 名称纹理一次生成好（选中态另一种颜色），避免每帧用 GDI+ 重画
        entry.labelTexture = makeTextTexture("  " + entry.label, static_cast<unsigned int>(LABEL_FONT), UI_LABEL);
        entry.labelSelectedTexture = makeTextTexture("  " + entry.label,
                                                     static_cast<unsigned int>(LABEL_FONT), UI_SELECTED);
        palette.push_back(std::move(entry));
    }
    selected = 0;
}

void MapEditor::buildUi() {
    // —— 文字（字号要保证在信息栏 330px 宽度里放得下，否则会被裁掉）——
    titleTexture = makeTextTexture("地图元素", 44, sf::Color(235, 235, 235));
    operationHintTexture = makeTextTexture("点选元素后按住左键拖拽画图", static_cast<unsigned int>(HINT_FONT), UI_DIM);
    row0Texture = makeTextTexture("敌方坦克出生行（保存后自动清空）", 26, sf::Color(255, 190, 120));
    playerMarkTexture = makeTextTexture("P", 40, sf::Color(120, 200, 255));
    saveButtonTexture = makeTextTexture("保存", 44, sf::Color(235, 235, 235));
    clearButtonTexture = makeTextTexture("一键清除", 44, sf::Color(235, 235, 235));
    backButtonTexture = makeTextTexture("返回", 44, sf::Color(235, 235, 235));
    ruleHint1Texture = makeTextTexture("右键擦除格子", static_cast<unsigned int>(HINT_FONT), UI_DIM);
    ruleHint2Texture = makeTextTexture("最后一行必须放基地（C）", static_cast<unsigned int>(HINT_FONT), UI_DIM);
    ruleHint3Texture = makeTextTexture("玩家出生点 = 基地左侧 2 格", static_cast<unsigned int>(HINT_FONT), UI_DIM);
    backHintTexture = makeTextTexture("Esc 返回主菜单", static_cast<unsigned int>(HINT_FONT), UI_DIM);
    namingTitleTexture = makeTextTexture("请输入地图名（不能与已有地图重名）", 40, sf::Color(235, 235, 235));
    namingHintTexture = makeTextTexture("回车 保存            Esc 取消", 30, UI_DIM);
    emptyNameHintTexture = makeTextTexture("例如：my_map_01", 40, sf::Color(120, 120, 120));

    // —— 形状 ——
    sidebarBg.setSize(sf::Vector2f(GameConfig::SIDEBAR_WIDTH, GameConfig::WINDOW_HEIGHT));
    sidebarBg.setPosition(sf::Vector2f(SIDEBAR_X, 0.f));
    sidebarBg.setFillColor(sf::Color(16, 16, 16));

    paletteHighlight.setFillColor(sf::Color(70, 110, 170, 160));

    paletteIconBox.setSize(sf::Vector2f(ICON_BOX, ICON_BOX));
    paletteIconBox.setFillColor(sf::Color(30, 30, 30));
    paletteIconBox.setOutlineThickness(2.f);
    paletteIconBox.setOutlineColor(sf::Color(95, 95, 95));

    saveButton.setSize(sf::Vector2f(GameConfig::SIDEBAR_WIDTH - 80.f, BUTTON_HEIGHT));
    saveButton.setPosition(sf::Vector2f(SIDEBAR_X + 40.f, SAVE_BUTTON_Y));
    saveButton.setFillColor(sf::Color(40, 110, 60));

    clearButton.setSize(sf::Vector2f(GameConfig::SIDEBAR_WIDTH - 80.f, BUTTON_HEIGHT));
    clearButton.setPosition(sf::Vector2f(SIDEBAR_X + 40.f, CLEAR_BUTTON_Y));
    clearButton.setFillColor(sf::Color(140, 60, 50));

    backButton.setSize(sf::Vector2f(GameConfig::SIDEBAR_WIDTH - 80.f, BUTTON_HEIGHT));
    backButton.setPosition(sf::Vector2f(SIDEBAR_X + 40.f, BACK_BUTTON_Y));
    backButton.setFillColor(sf::Color(60, 60, 70));

    gridLineH.setSize(sf::Vector2f(static_cast<float>(Map::COLS) * Map::TILE_SIZE, 1.5f));
    gridLineH.setFillColor(sf::Color(70, 70, 70));
    gridLineV.setSize(sf::Vector2f(1.5f, static_cast<float>(Map::ROWS) * Map::TILE_SIZE));
    gridLineV.setFillColor(sf::Color(70, 70, 70));

    enemyRowHighlight.setSize(sf::Vector2f(static_cast<float>(Map::COLS) * Map::TILE_SIZE, Map::TILE_SIZE));
    enemyRowHighlight.setPosition(sf::Vector2f(GameConfig::BORDER_THICKNESS, GameConfig::BORDER_THICKNESS));
    enemyRowHighlight.setFillColor(sf::Color(60, 90, 150, 70));

    hoverHighlight.setSize(sf::Vector2f(Map::TILE_SIZE, Map::TILE_SIZE));
    hoverHighlight.setFillColor(sf::Color(255, 255, 255, 45));
    hoverHighlight.setOutlineThickness(3.f);
    hoverHighlight.setOutlineColor(sf::Color(255, 255, 120, 200));
    hoverHighlight.setFillColor(sf::Color(255, 255, 255, 40));

    playerCellMark.setSize(sf::Vector2f(Map::TILE_SIZE - 8.f, Map::TILE_SIZE - 8.f));
    playerCellMark.setFillColor(sf::Color::Transparent);
    playerCellMark.setOutlineThickness(5.f);
    playerCellMark.setOutlineColor(sf::Color(120, 200, 255, 220));

    namingOverlay.setSize(sf::Vector2f(GameConfig::WINDOW_WIDTH, GameConfig::WINDOW_HEIGHT));
    namingOverlay.setFillColor(sf::Color(0, 0, 0, 185));

    namingBox.setSize(sf::Vector2f(1180.f, 320.f));
    namingBox.setPosition(sf::Vector2f((GameConfig::WINDOW_WIDTH - 1180.f) / 2.f,
                                       (GameConfig::WINDOW_HEIGHT - 320.f) / 2.f));
    namingBox.setFillColor(sf::Color(26, 26, 26, 250));
    namingBox.setOutlineThickness(4.f);
    namingBox.setOutlineColor(sf::Color(200, 200, 200));

    namingInputLine.setSize(sf::Vector2f(1080.f, 90.f));
    namingInputLine.setPosition(sf::Vector2f((GameConfig::WINDOW_WIDTH - 1080.f) / 2.f,
                                             namingBox.getPosition().y + 150.f));
    namingInputLine.setFillColor(sf::Color(12, 12, 12));
    namingInputLine.setOutlineThickness(2.f);
    namingInputLine.setOutlineColor(sf::Color(110, 110, 110));

    // 场地黄色边框（与游戏里一致，方便对位）
    fieldBorder.setSize(sf::Vector2f(GameConfig::FIELD_WIDTH - 2.f * GameConfig::BORDER_THICKNESS,
                                     GameConfig::FIELD_HEIGHT - 2.f * GameConfig::BORDER_THICKNESS));
    fieldBorder.setPosition(sf::Vector2f(GameConfig::BORDER_THICKNESS, GameConfig::BORDER_THICKNESS));
    fieldBorder.setFillColor(sf::Color::Transparent);
    fieldBorder.setOutlineThickness(GameConfig::BORDER_THICKNESS);
    fieldBorder.setOutlineColor(sf::Color::Yellow);
}

void MapEditor::loadFrom(const std::vector<std::string>& rows, const std::string& mapName) {
    canvas.applyLayout(rows);
    // 直接沿用原名 —— 改完就能覆盖保存回这张图，不会平白多出一张"-副本"。
    // 想另存为别的名字，把输入框里的名字改掉即可（那时会走「不许撞名」的检查）。
    inputName = mapName;
    sourceName = mapName;
    renderedInputName.clear();
    mode = Mode::Message;
    reopenNaming = false;
    toast.show("打开成功：已载入「" + mapName + "」，保存将覆盖这张地图", true);
}

sf::FloatRect MapEditor::paletteRowRect(size_t i) const {
    const float top = ROWS_TOP + static_cast<float>(i) * (ROW_HEIGHT + ROW_GAP);
    return sf::FloatRect(SIDEBAR_X + 16.f, top, GameConfig::SIDEBAR_WIDTH - 32.f, ROW_HEIGHT);
}

bool MapEditor::cellFromMouse(const sf::Vector2f& mouse, int& outC, int& outR) const {
    const float originX = GameConfig::BORDER_THICKNESS;
    const float originY = GameConfig::BORDER_THICKNESS;
    if (mouse.x < originX || mouse.y < originY) return false;
    const int c = static_cast<int>((mouse.x - originX) / Map::TILE_SIZE);
    const int r = static_cast<int>((mouse.y - originY) / Map::TILE_SIZE);
    if (c < 0 || c >= Map::COLS || r < 0 || r >= Map::ROWS) return false;
    outC = c;
    outR = r;
    return true;
}

int MapEditor::campColumn() const {
    for (int c = 0; c < Map::COLS; ++c) {
        if (canvas.tileAt(c, Map::ROWS - 1) == Map::Tile::Camp) return c;
    }
    return -1;
}

void MapEditor::paint(int c, int r) {
    if (c < 0 || c >= Map::COLS || r < 0 || r >= Map::ROWS) return;
    const char code = palette[static_cast<size_t>(selected)].code;

    if (code == 'C') {
        // 基地老巢只能放在最后一行；画新的之前先清掉旧的，保证全图只有一个基地
        if (r != Map::ROWS - 1) {
            painting = false;
            mode = Mode::Message;
            toast.show("基地老巢只能放在最后一行（刚才画在第 " + std::to_string(r + 1) + " 行）", false);
            return;
        }
        for (int rr = 0; rr < Map::ROWS; ++rr) {
            for (int cc = 0; cc < Map::COLS; ++cc) {
                if (canvas.tileAt(cc, rr) == Map::Tile::Camp) {
                    canvas.setTile(cc, rr, Map::Tile::Empty);
                }
            }
        }
    }
    canvas.setTile(c, r, Map::tileFromChar(code));
}

void MapEditor::saveMap() {
    // 输入框里的名字和打开时那张图一致 → 覆盖它自己（正常「修改」）；
    // 否则（新建、另存为、改了名字）一律不许撞已有地图。
    const std::string name = MapFile::trimName(inputName);
    const bool overwrite = !sourceName.empty() && name == sourceName;
    const MapFile::SaveResult res = MapFile::save(canvas.toLayout(), inputName, overwrite);
    if (res.ok) {
        // 保存成功后画布同步成文件里的实际内容：第 1 行被清空，
        // 玩家出生点占据的那一格也被清掉（避免"界面和文件不一致"）
        canvas.applyLayout(MapFile::normalize(canvas.toLayout()));
        // 另存为别的名字之后，后续保存就认新名字
        sourceName = name;
        reopenNaming = false;
    } else {
        reopenNaming = true; // 失败后关掉提示会回到命名框，名字保留着继续改
    }
    mode = Mode::Message;
    toast.show(res.message, res.ok);
}

void MapEditor::handleNamingInput(sf::RenderWindow& window) {
    sf::Event event{};
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
            return;
        }
        if (event.type == sf::Event::TextEntered) {
            const sf::Uint32 u = event.text.unicode;
            if (u == 8) { // 退格：按 UTF-8 字符整体删（中文一个字 3 字节）
                if (!inputName.empty()) {
                    size_t cut = inputName.size() - 1;
                    while (cut > 0 && (static_cast<unsigned char>(inputName[cut]) & 0xC0) == 0x80) --cut;
                    inputName.erase(cut);
                }
            } else if (u >= 32 && u != 127) {
                // sf::String::toUtf8() 返回的是 Uint8 版本的字符串，转成普通 std::string 再拼
                const sf::String wide(u);
                const std::basic_string<sf::Uint8> utf8Bytes = wide.toUtf8();
                const std::string ch(utf8Bytes.begin(), utf8Bytes.end());
                // 文件名非法字符直接不接收
                if (ch.find_first_of("\\/:*?\"<>|") == std::string::npos && inputName.size() < 60) {
                    inputName += ch;
                }
            }
        }
        if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) {
                saveMap();
                return;
            }
            if (event.key.code == sf::Keyboard::Escape) {
                mode = Mode::Edit; // 取消命名
                return;
            }
        }
    }
}

void MapEditor::run(sf::RenderWindow& window) {
    sf::Clock clock;
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;
        canvas.update(dt); // 水纹动画
        toast.update(dt);
        if (mode == Mode::Message && !toast.visible()) {
            mode = reopenNaming ? Mode::Naming : Mode::Edit; // 提示自动消失后回到编辑
        }

        if (mode == Mode::Naming) {
            handleNamingInput(window);
            if (!window.isOpen()) return;
        } else {
            sf::Event event{};
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                    return;
                }

                // —— 弹出提示：回车/空格/Esc/点击 关闭 ——
                if (mode == Mode::Message) {
                    const bool close = (event.type == sf::Event::KeyPressed &&
                                        (event.key.code == sf::Keyboard::Enter ||
                                         event.key.code == sf::Keyboard::Space ||
                                         event.key.code == sf::Keyboard::Escape)) ||
                                       (event.type == sf::Event::MouseButtonPressed);
                    if (close) {
                        toast.dismiss();
                        mode = reopenNaming ? Mode::Naming : Mode::Edit;
                    }
                    continue;
                }

                // —— 正常编辑 ——
                if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
                    return; // 返回上一级
                }
                if (event.type == sf::Event::MouseButtonPressed) {
                    const sf::Vector2f mouse = ViewUtil::mousePosition(window);

                    bool onSidebar = false;
                    for (size_t i = 0; i < palette.size(); ++i) {
                        if (paletteRowRect(i).contains(mouse)) {
                            selected = static_cast<int>(i);
                            onSidebar = true;
                            break;
                        }
                    }
                    if (!onSidebar && saveButton.getGlobalBounds().contains(mouse)) {
                        mode = Mode::Naming; // 保存：先命名
                        renderedInputName.clear();
                        onSidebar = true;
                    }
                    if (!onSidebar && clearButton.getGlobalBounds().contains(mouse)) {
                        canvas.clearAll();
                        mode = Mode::Message;
                        toast.show("已清除地图上的全部元素", true);
                        onSidebar = true;
                    }
                    if (!onSidebar && backButton.getGlobalBounds().contains(mouse)) {
                        return; // 返回上一级
                    }
                    if (onSidebar) continue;

                    int c = 0;
                    int r = 0;
                    if (cellFromMouse(mouse, c, r)) {
                        if (event.mouseButton.button == sf::Mouse::Left) {
                            paint(c, r);
                            painting = true;
                            lastPaintCol = c;
                            lastPaintRow = r;
                        } else if (event.mouseButton.button == sf::Mouse::Right) {
                            canvas.setTile(c, r, Map::Tile::Empty); // 右键擦除
                        }
                    }
                } else if (event.type == sf::Event::MouseButtonReleased) {
                    painting = false;
                } else if (event.type == sf::Event::MouseMoved) {
                    const sf::Vector2f mouse = ViewUtil::toLogical(window, event.mouseMove.x, event.mouseMove.y);
                    int c = 0;
                    int r = 0;
                    const bool inGrid = cellFromMouse(mouse, c, r);
                    hoverCell = inGrid ? sf::Vector2i(c, r) : sf::Vector2i(-1, -1);

                    // 按住左键拖拽 → 连续画图（经过新格子才画）
                    if (painting && inGrid && (c != lastPaintCol || r != lastPaintRow)) {
                        paint(c, r);
                        lastPaintCol = c;
                        lastPaintRow = r;
                    }
                }
            }
        }

        ViewUtil::apply(window); // 逻辑坐标适配
        window.clear(sf::Color::Black);
        draw(window);
        window.display();
    }
}

void MapEditor::drawText(sf::RenderWindow& window, const sf::Texture& tex, float centerX, float y,
                         bool topAnchored) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                  topAnchored ? 0.f : static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(centerX, y));
    window.draw(sprite);
}

void MapEditor::draw(sf::RenderWindow& window) {
    // —— 地图（与游戏同一套瓦片绘制）——
    canvas.draw(window);

    // —— 网格线 ——
    for (int c = 0; c <= Map::COLS; ++c) {
        gridLineV.setPosition(sf::Vector2f(GameConfig::BORDER_THICKNESS + static_cast<float>(c) * Map::TILE_SIZE,
                                           GameConfig::BORDER_THICKNESS));
        window.draw(gridLineV);
    }
    for (int r = 0; r <= Map::ROWS; ++r) {
        gridLineH.setPosition(sf::Vector2f(GameConfig::BORDER_THICKNESS,
                                           GameConfig::BORDER_THICKNESS + static_cast<float>(r) * Map::TILE_SIZE));
        window.draw(gridLineH);
    }

    // —— 第 1 行（敌方出生行）：底色 + 说明文字 ——
    window.draw(enemyRowHighlight);
    sprite.setTexture(row0Texture, true);
    sprite.setOrigin(sf::Vector2f(0.f, 0.f));
    sprite.setPosition(sf::Vector2f(GameConfig::BORDER_THICKNESS + 16.f, GameConfig::BORDER_THICKNESS + 6.f));
    window.draw(sprite);

    // —— 玩家出生点标记（基地左侧 2 格）——
    const int campCol = campColumn();
    if (campCol >= 2) {
        const sf::FloatRect cell = canvas.cellRect(campCol - 2, Map::ROWS - 1);
        playerCellMark.setPosition(sf::Vector2f(cell.left + 4.f, cell.top + 4.f));
        window.draw(playerCellMark);
        drawText(window, playerMarkTexture, cell.left + Map::TILE_SIZE / 2.f,
                 cell.top + Map::TILE_SIZE / 2.f, false);
    }

    // —— 悬停格高亮 ——
    if (hoverCell.x >= 0 && mode == Mode::Edit) {
        const sf::FloatRect cell = canvas.cellRect(hoverCell.x, hoverCell.y);
        hoverHighlight.setPosition(sf::Vector2f(cell.left, cell.top));
        window.draw(hoverHighlight);
    }

    // —— 场地黄色边框 ——
    window.draw(fieldBorder);

    // —— 侧边栏 ——
    window.draw(sidebarBg);
    drawText(window, titleTexture, SIDEBAR_CENTER_X, 52.f, false);
    drawText(window, operationHintTexture, SIDEBAR_CENTER_X, 92.f, true);
    drawText(window, ruleHint1Texture, SIDEBAR_CENTER_X, 120.f, true);

    for (size_t i = 0; i < palette.size(); ++i) {
        const sf::FloatRect row = paletteRowRect(i);
        const bool sel = (static_cast<int>(i) == selected);
        if (sel) {
            paletteHighlight.setPosition(sf::Vector2f(row.left, row.top));
            paletteHighlight.setSize(sf::Vector2f(row.width, row.height));
            window.draw(paletteHighlight);
        }

        paletteIconBox.setPosition(sf::Vector2f(row.left + 12.f, row.top + (ROW_HEIGHT - ICON_BOX) / 2.f));
        window.draw(paletteIconBox);

        const PaletteEntry& entry = palette[i];
        const sf::Vector2u iconSize = entry.icon.getSize();
        if (iconSize.x > 0 && iconSize.y > 0) {
            sprite.setTexture(entry.icon, true);
            sprite.setOrigin(sf::Vector2f(static_cast<float>(iconSize.x) / 2.f,
                                          static_cast<float>(iconSize.y) / 2.f));
            sprite.setScale(sf::Vector2f(entry.iconScale, entry.iconScale));
            sprite.setPosition(sf::Vector2f(row.left + 12.f + ICON_BOX / 2.f, row.top + ROW_HEIGHT / 2.f));
            window.draw(sprite);
            sprite.setScale(sf::Vector2f(1.f, 1.f));
        }

        const sf::Texture& labelTex = sel ? entry.labelSelectedTexture : entry.labelTexture;
        sprite.setTexture(labelTex, true);
        sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(labelTex.getSize().y) / 2.f));
        sprite.setPosition(sf::Vector2f(row.left + 12.f + ICON_BOX + 16.f, row.top + ROW_HEIGHT / 2.f));
        window.draw(sprite);
    }

    // —— 按钮 ——
    auto drawButton = [&](sf::RectangleShape& button, const sf::Texture& text) {
        window.draw(button);
        drawText(window, text, button.getPosition().x + button.getSize().x / 2.f,
                 button.getPosition().y + button.getSize().y / 2.f, false);
    };
    drawButton(saveButton, saveButtonTexture);
    drawButton(clearButton, clearButtonTexture);
    drawButton(backButton, backButtonTexture);

    // —— 规则提示（底部三行）——
    drawText(window, ruleHint2Texture, SIDEBAR_CENTER_X, RULE_HINT_Y, true);
    drawText(window, ruleHint3Texture, SIDEBAR_CENTER_X, RULE_HINT_Y + 30.f, true);
    drawText(window, backHintTexture, SIDEBAR_CENTER_X, RULE_HINT_Y + 60.f, true);

    // —— 命名输入框 ——
    if (mode == Mode::Naming) {
        window.draw(namingOverlay);
        window.draw(namingBox);
        drawText(window, namingTitleTexture,
                 GameConfig::WINDOW_WIDTH / 2.f, namingBox.getPosition().y + 50.f, false);

        window.draw(namingInputLine);
        const float inputCenterX = GameConfig::WINDOW_WIDTH / 2.f;
        const float inputCenterY = namingInputLine.getPosition().y + namingInputLine.getSize().y / 2.f;
        if (inputName.empty()) {
            drawText(window, emptyNameHintTexture, inputCenterX, inputCenterY, false);
        } else {
            if (inputName != renderedInputName) { // 内容变了才重建纹理（GDI+ 开销大）
                inputTexture = makeTextTexture(inputName, 44, sf::Color(255, 255, 255));
                renderedInputName = inputName;
            }
            drawText(window, inputTexture, inputCenterX, inputCenterY, false);
        }
        drawText(window, namingHintTexture, inputCenterX,
                 namingInputLine.getPosition().y + namingInputLine.getSize().y + 40.f, false);
    }

    // —— 弹出提示 ——
    toast.draw(window);
}
