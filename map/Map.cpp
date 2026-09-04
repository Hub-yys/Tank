#include "Map.h"

#include <cstdlib> // rand
#include <iostream>

#include "common/GameConfig.h"

Map::Map() {
    loadTextures();
    parseLayout();
    // 地图整体居中放在窗口内（四周留出均匀边距）
    originX = (GameConfig::WINDOW_WIDTH - static_cast<float>(COLS) * TILE_SIZE) / 2.f;
    originY = (GameConfig::WINDOW_HEIGHT - static_cast<float>(ROWS) * TILE_SIZE) / 2.f;
}

void Map::loadTextures() {
    const std::string base = "D:/CLionProject/Tank/img/map/";
    brickTex.loadFromFile(base + "wall.png");
    stoneTex.loadFromFile(base + "stone.png");
    waterTex0.loadFromFile(base + "river0.png");
    waterTex1.loadFromFile(base + "river1.png");
    grassTex.loadFromFile(base + "grass.png");
    iceTex.loadFromFile(base + "ice.png");
    campTex.loadFromFile(base + "camp.png");
}

void Map::parseLayout() {
    // 默认地图：15 列 × 10 行，'.' 空地，'C' 为基地左上角（自动展开成 2×2）
    // 元素：W 砖墙  S 石头  R 水  G 草  I 冰
    const std::vector<std::string> layout = {
            "W.W.W.....W.W.W", // r0 顶部砖柱
            ".....GG.GG.....", // r1 草地
            "W....W...W....W", // r2
            "S....W...W....S", // r3 两侧石头
            "RRRRR.....RRRRR", // r4 河流（中间留缺口通行）
            ".....W...W.....", // r5
            ".W...G...G...W.", // r6 草地
            "G....W....W...G",// r7
            "....W...C...W..", // r8 基地(7,8)
            "....W.......W..", // r9
    };
    for (int r = 0; r < ROWS; ++r) {
        if (r >= static_cast<int>(layout.size())) break;
        const std::string& row = layout[static_cast<size_t>(r)];
        if (static_cast<int>(row.size()) != COLS) {
            std::cerr << "地图第 " << r << " 行长度错误: " << row.size() << " != " << COLS << std::endl;
        }
        for (int c = 0; c < COLS && c < static_cast<int>(row.size()); ++c) {
            Tile t = Tile::Empty;
            switch (row[static_cast<size_t>(c)]) {
                case 'W': t = Tile::Brick; break;
                case 'S': t = Tile::Stone; break;
                case 'R': t = Tile::Water; break;
                case 'G': t = Tile::Grass; break;
                case 'I': t = Tile::Ice;   break;
                case 'C': campCol = c; campRow = r; break; // 基地左上角
                default:  t = Tile::Empty; break;
            }
            grid[static_cast<size_t>(r)][static_cast<size_t>(c)] = t;
        }
    }
    if (campCol >= 0 && campRow >= 0) setCamp(campCol, campRow);
}

void Map::setCamp(int c, int r) {
    // 基地占 2×2：把 (c,r) 及其右下三格都标记为基地
    for (int dr = 0; dr < 2 && r + dr < ROWS; ++dr) {
        for (int dc = 0; dc < 2 && c + dc < COLS; ++dc) {
            grid[static_cast<size_t>(r + dr)][static_cast<size_t>(c + dc)] = Tile::Camp;
        }
    }
}

void Map::update(float dateTime) {
    waterTimer += dateTime;
    if (waterTimer >= 0.3f) {
        waterTimer = 0.f;
        waterFrame = !waterFrame; // 水纹两帧交替
    }
}

Map::Tile Map::tileAt(int c, int r) const {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) return Tile::Brick; // 越界视为砖墙
    return grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
}

bool Map::blocksTank(int c, int r) const {
    switch (tileAt(c, r)) {
        case Tile::Brick:
        case Tile::Stone:
        case Tile::Water:
        case Tile::Camp:
            return true;
        default:
            return false;
    }
}

bool Map::blocksBullet(int c, int r) const {
    switch (tileAt(c, r)) {
        case Tile::Brick:
        case Tile::Stone:
        case Tile::Camp:
            return true;
        default:
            return false; // 水/草/冰不挡子弹
    }
}

bool Map::rectBlocksTank(const sf::FloatRect& rect) const {
    const int c0 = static_cast<int>((rect.left - originX) / TILE_SIZE);
    const int c1 = static_cast<int>((rect.left + rect.width - originX) / TILE_SIZE);
    const int r0 = static_cast<int>((rect.top - originY) / TILE_SIZE);
    const int r1 = static_cast<int>((rect.top + rect.height - originY) / TILE_SIZE);
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            if (blocksTank(c, r)) return true;
        }
    }
    return false;
}

bool Map::rectBlocksBullet(const sf::FloatRect& rect) const {
    const int c0 = static_cast<int>((rect.left - originX) / TILE_SIZE);
    const int c1 = static_cast<int>((rect.left + rect.width - originX) / TILE_SIZE);
    const int r0 = static_cast<int>((rect.top - originY) / TILE_SIZE);
    const int r1 = static_cast<int>((rect.top + rect.height - originY) / TILE_SIZE);
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            if (blocksBullet(c, r)) return true;
        }
    }
    return false;
}

sf::FloatRect Map::cellRect(int c, int r) const {
    return sf::FloatRect(originX + static_cast<float>(c) * TILE_SIZE,
                         originY + static_cast<float>(r) * TILE_SIZE,
                         TILE_SIZE, TILE_SIZE);
}

sf::Vector2f Map::cellCenter(int c, int r) const {
    return sf::Vector2f(originX + (static_cast<float>(c) + 0.5f) * TILE_SIZE,
                        originY + (static_cast<float>(r) + 0.5f) * TILE_SIZE);
}

bool Map::findFreeSpawnCell(int& outC, int& outR, const sf::FloatRect& forbidden, int attempts) const {
    for (int i = 0; i < attempts; ++i) {
        const int c = rand() % COLS;
        const int r = rand() % ROWS;
        if (tileAt(c, r) != Tile::Empty) continue;          // 只出生在空地（避免草丛遮住/出生在实体里）
        const sf::Vector2f center = cellCenter(c, r);
        if (forbidden.contains(center.x, center.y)) continue; // 避开玩家出生区等禁区
        outC = c;
        outR = r;
        return true;
    }
    return false;
}

void Map::draw(sf::RenderTarget& target) {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            const Tile t = grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
            if (t == Tile::Empty) continue;
            // 基地只画左上角那一格（16×16 放大后正好覆盖 2×2）
            if (t == Tile::Camp && !(c == campCol && r == campRow)) continue;

            const sf::Texture* tex = nullptr;
            switch (t) {
                case Tile::Brick: tex = &brickTex; break;
                case Tile::Stone: tex = &stoneTex; break;
                case Tile::Water: tex = waterFrame ? &waterTex1 : &waterTex0; break;
                case Tile::Grass: tex = &grassTex; break;
                case Tile::Ice:   tex = &iceTex; break;
                case Tile::Camp:  tex = &campTex; break;
                default: break;
            }
            if (!tex) continue;
            drawTile(target, *tex, c, r, TILE_SCALE);
        }
    }
}

void Map::drawTile(sf::RenderTarget& target, const sf::Texture& tex, int c, int r, float scale) {
    sprite.setTexture(tex);
    sprite.setScale(scale, scale);
    const sf::FloatRect rect = cellRect(c, r);
    sprite.setPosition(rect.left, rect.top);
    target.draw(sprite);
}
