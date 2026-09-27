#include "Map.h"

#include <cmath>   // std::fabs / std::floor
#include <cstdlib> // rand
#include <iostream>

#include "common/GameConfig.h"
#include "common/GamePaths.h"

Map::Map() {
    loadTextures();
    // 地图左上角固定在左边框内沿：窗口右侧多了信息栏，地图不再相对整个窗口居中
    originX = GameConfig::BORDER_THICKNESS;
    originY = GameConfig::BORDER_THICKNESS;
    parseLayout();
}

void Map::loadTextures() {
    const std::string base = GamePaths::resolve("img/map/");
    brickTex.loadFromFile(base + "wall.png");
    stoneTex.loadFromFile(base + "stone.png");
    waterTex0.loadFromFile(base + "river0.png");
    waterTex1.loadFromFile(base + "river1.png");
    grassTex.loadFromFile(base + "grass.png");
    iceTex.loadFromFile(base + "ice.png");
    campTex.loadFromFile(base + "camp.png");
    campBreakTex.loadFromFile(base + "camp_break.png"); // 基地爆毁后的废墟
}

char Map::tileToChar(Tile t) {
    switch (t) {
        case Tile::Brick: return 'W';
        case Tile::Stone: return 'S';
        case Tile::Water: return 'R';
        case Tile::Grass: return 'G';
        case Tile::Ice:   return 'I';
        case Tile::Camp:  return 'C';
        default:          return '.';
    }
}

Map::Tile Map::tileFromChar(char ch) {
    switch (ch) {
        case 'W': return Tile::Brick;
        case 'S': return Tile::Stone;
        case 'R': return Tile::Water;
        case 'G': return Tile::Grass;
        case 'I': return Tile::Ice;
        case 'C': return Tile::Camp;
        default:  return Tile::Empty; // '.' 以及 'P'/'E' 等标记都算空地
    }
}

void Map::parseRow(const std::string& row, int r) {
    if (r < 0 || r >= ROWS) return;
    for (int c = 0; c < COLS && c < static_cast<int>(row.size()); ++c) {
        const char ch = row[static_cast<size_t>(c)];
        if (ch == 'P') { // 玩家出生点：只记录坐标，格子本身留空（可通行）
            playerCol = c;
            playerRow = r;
            grid[static_cast<size_t>(r)][static_cast<size_t>(c)] = Tile::Empty;
            continue;
        }
        if (ch == 'E') { // 敌方出生点：只记录坐标，格子留空
            enemySpawnCells.emplace_back(c, r);
            grid[static_cast<size_t>(r)][static_cast<size_t>(c)] = Tile::Empty;
            continue;
        }
        grid[static_cast<size_t>(r)][static_cast<size_t>(c)] = tileFromChar(ch);
    }
}

void Map::rebuildEnemySpawnPoints() {
    // 编辑器保存的地图：第 0 行（敌方出生行）是空的，没有 'E' 标记。
    // 这时用经典的三点兜底：最左 / 中间 / 最右
    if (enemySpawnCells.empty()) {
        enemySpawnCells.emplace_back(0, 0);
        enemySpawnCells.emplace_back(COLS / 2, 0);
        enemySpawnCells.emplace_back(COLS - 1, 0);
    }
    enemySpawnPoints.clear();
    for (const auto& cell : enemySpawnCells) {
        enemySpawnPoints.push_back(cellCenter(cell.first, cell.second));
    }
}

void Map::parseLayout() {
    // 内置兜底地图：19 列 × 13 行（与 GameConfig::MAP_COLS/ROWS 一致）。
    // 只在"关卡指定的地图文件读不到"时才会用到。
    // 元素：W 砖墙  S 石头  R 水  G 草  I 冰  C 基地  P 玩家出生点  E 敌方出生点
    const std::vector<std::string> layout = {
            "E.....E.....E.....E", // r0  敌方出生点 ×4（最左 / 左中 / 右中 / 最右）
            "...................", // r1
            "...WW.....WW.......", // r2
            "...................", // r3
            "......GG.GG........", // r4
            "...................", // r5
            "...WW.........WW...", // r6
            "...................", // r7
            ".......WWW.........", // r8
            "..WW.......WW......", // r9
            "...................", // r10
            ".......WWW.........", // r11 基地上方护墙
            "......PWCW.........", // r12 基地(8,12) + 两侧护墙 + 玩家出生点(6,12)
    };
    playerCol = -1;
    playerRow = -1;
    enemySpawnCells.clear();
    campDestroyed = false;
    for (auto& row : stoneHp) row.fill(STONE_DURABILITY); // 石头一律从满耐久开始
    for (auto& row : stoneRect) row.fill(sf::IntRect(0, 0, STONE_TEX_SIZE, STONE_TEX_SIZE));
    for (int r = 0; r < ROWS; ++r) {
        if (r >= static_cast<int>(layout.size())) break;
        const std::string& row = layout[static_cast<size_t>(r)];
        if (static_cast<int>(row.size()) != COLS) {
            std::cerr << "地图第 " << r << " 行长度错误: " << row.size() << " != " << COLS << std::endl;
        }
        parseRow(row, r);
    }
    rebuildEnemySpawnPoints();
}

void Map::applyLayout(const std::vector<std::string>& rows) {
    clearAll();
    // clearAll() 会给"空白地图"预置 3 个兜底出生点（最左/中间/最右）。
    // 但这里是要按地图文件的内容重新解析：先把它们清掉，否则文件里的 'E'
    // 会和这 3 个兜底点**叠加**，出生点凭空变多、还会出现重复（同一格被记两次）。
    // 文件里一个 'E' 都没有时，末尾的 rebuildEnemySpawnPoints() 仍会兜底补上 3 个。
    enemySpawnCells.clear();
    for (int r = 0; r < ROWS && r < static_cast<int>(rows.size()); ++r) {
        parseRow(rows[static_cast<size_t>(r)], r);
    }
    rebuildEnemySpawnPoints();
}

void Map::clearAll() {
    for (auto& row : grid) row.fill(Tile::Empty);
    for (auto& row : brickParts) row.fill(BrickPart::Full);
    for (auto& row : stoneHp) row.fill(STONE_DURABILITY);
    for (auto& row : stoneRect) row.fill(sf::IntRect(0, 0, STONE_TEX_SIZE, STONE_TEX_SIZE));
    playerCol = -1;
    playerRow = -1;
    campDestroyed = false;
    enemySpawnCells.clear();
    rebuildEnemySpawnPoints(); // 空白地图也要有敌方出生点（兜底三点）
}

std::vector<std::string> Map::toLayout() const {
    std::vector<std::string> rows(static_cast<size_t>(ROWS),
                                  std::string(static_cast<size_t>(COLS), '.'));
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            rows[static_cast<size_t>(r)][static_cast<size_t>(c)] =
                    tileToChar(grid[static_cast<size_t>(r)][static_cast<size_t>(c)]);
        }
    }
    // 出生点标记写回（只在空格上写，避免盖掉地形）
    for (const auto& cell : enemySpawnCells) {
        if (tileAt(cell.first, cell.second) == Tile::Empty) {
            rows[static_cast<size_t>(cell.second)][static_cast<size_t>(cell.first)] = 'E';
        }
    }
    if (hasPlayerSpawn() && tileAt(playerCol, playerRow) == Tile::Empty) {
        rows[static_cast<size_t>(playerRow)][static_cast<size_t>(playerCol)] = 'P';
    }
    return rows;
}

void Map::setTile(int c, int r, Tile t) {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) return;
    grid[static_cast<size_t>(r)][static_cast<size_t>(c)] = t;
    brickParts[static_cast<size_t>(r)][static_cast<size_t>(c)] = BrickPart::Full; // 重画后恢复整块
    stoneHp[static_cast<size_t>(r)][static_cast<size_t>(c)] = STONE_DURABILITY;   // 石头恢复满耐久
    stoneRect[static_cast<size_t>(r)][static_cast<size_t>(c)] = sf::IntRect(0, 0, STONE_TEX_SIZE, STONE_TEX_SIZE);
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

Map::Tile Map::tileAtWorld(const sf::Vector2f& worldPos) const {
    // 用 floor 而不是强转：坐标为负时强转会朝 0 取整，负坐标会被算进第 0 格
    const int c = static_cast<int>(std::floor((worldPos.x - originX) / TILE_SIZE));
    const int r = static_cast<int>(std::floor((worldPos.y - originY) / TILE_SIZE));
    return tileAt(c, r);
}

bool Map::isIceAt(const sf::Vector2f& worldPos) const {
    return tileAtWorld(worldPos) == Tile::Ice;
}

float Map::upperHalfBottomY() const {
    // 13 行地图 → 上半区是 r0~r5，分界线落在第 6 行的上沿
    return originY + static_cast<float>(ROWS / 2) * TILE_SIZE;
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
        // 跳过最外圈格子：贴边格的中心离窗口边缘只有半格，
        // 坦克放上去会越过边框内沿，看起来"出界"
        if (c == 0 || c == COLS - 1 || r == 0 || r == ROWS - 1) continue;
        if (tileAt(c, r) != Tile::Empty) continue;          // 只出生在空地（避免草丛遮住/出生在实体里）
        const sf::Vector2f center = cellCenter(c, r);
        if (forbidden.contains(center.x, center.y)) continue; // 避开玩家出生区等禁区
        outC = c;
        outR = r;
        return true;
    }
    return false;
}

bool Map::findFreeUpperSpawnCell(int& outC, int& outR, int attempts) const {
    const int rowLimit = ROWS / 2; // 上半区行数（13 行 → 0~5 行）
    for (int i = 0; i < attempts; ++i) {
        const int c = 1 + rand() % (COLS - 2);   // 避开最左/最右两列（贴边会越过边框）
        const int r = 1 + rand() % (rowLimit - 1); // 同理避开最上行
        if (tileAt(c, r) != Tile::Empty) continue; // 只出生在空地
        outC = c;
        outR = r;
        return true;
    }
    return false;
}

bool Map::getPlayerSpawnCell(int& outC, int& outR) const {
    if (!hasPlayerSpawn()) return false;
    outC = playerCol;
    outR = playerRow;
    return true;
}

sf::Vector2f Map::getPlayerSpawnCenter() const {
    if (hasPlayerSpawn()) return cellCenter(playerCol, playerRow);
    // 兜底：地图中部偏下一格（没在布局里标 'P' 时）
    return cellCenter(COLS / 2, ROWS - 2);
}

sf::Vector2f Map::getCampCenter() const {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (grid[static_cast<size_t>(r)][static_cast<size_t>(c)] == Tile::Camp) {
                return cellCenter(c, r);
            }
        }
    }
    return cellCenter(COLS / 2, ROWS - 1); // 地图里没基地时的兜底
}

void Map::destroyCamp() {
    if (campDestroyed) return; // 已经爆了就不再重复触发（避免反复播爆炸）
    campDestroyed = true;
}

void Map::draw(sf::RenderTarget& target) {
    drawGround(target);
    drawGrass(target);
}

void Map::drawGround(sf::RenderTarget& target) {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            const Tile t = grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
            if (t == Tile::Empty) continue;
            if (t == Tile::Grass) continue; // 草地单独一层，由 drawGrass 画在最上面

            // 砖墙单独绘制：要按受损状态只画剩下的半边
            if (t == Tile::Brick) {
                drawBrick(target, c, r);
                continue;
            }

            const sf::Texture* tex = nullptr;
            float scale = TILE_SCALE; // 8×8 素材 → 一格（TILE_SIZE）
            sf::Color tint = sf::Color::White;
            switch (t) {
                case Tile::Stone:
                    // 石头和砖块同一套做法：沿受击方向把打掉的那几条裁掉，只画剩下的
                    drawStone(target, c, r);
                    continue;
                case Tile::Water: tex = waterFrame ? &waterTex1 : &waterTex0; break;
                case Tile::Ice:   tex = &iceTex; break;
                case Tile::Camp: {
                    // 基地被打爆后换成废墟图（camp_break.png 与 camp.png 同为 16×16）
                    const sf::Texture& campSprite = campDestroyed ? campBreakTex : campTex;
                    tex = &campSprite;
                    // 基地是 16×16，按格子大小缩放（TILE_SIZE/16），
                    // 保证和其它元素一样正好占 1 格
                    scale = TILE_SIZE / static_cast<float>(campSprite.getSize().x);
                    break;
                }
                default: break;
            }
            if (!tex) continue;
            drawTile(target, *tex, c, r, scale, tint);
        }
    }
}

void Map::drawGrass(sf::RenderTarget& target) {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (grid[static_cast<size_t>(r)][static_cast<size_t>(c)] != Tile::Grass) continue;
            drawTile(target, grassTex, c, r, TILE_SCALE);
        }
    }
}

void Map::drawTile(sf::RenderTarget& target, const sf::Texture& tex, int c, int r,
                   float scale, const sf::Color& tint) {
    // 注意：setTexture 的第二个参数 resetRect 默认是 false，
    // 不传 true 的话精灵会沿用上一次的纹理矩形——8×8 瓦片之后画 16×16 的
    // 基地时只会取左上角 8×8，鹰徽显示不完整。必须重置。
    sprite.setTexture(tex, true);
    sprite.setColor(tint);
    sprite.setScale(scale, scale);
    const sf::FloatRect rect = cellRect(c, r);
    sprite.setPosition(rect.left, rect.top);
    target.draw(sprite);
}

void Map::drawBrick(sf::RenderTarget& target, int c, int r) {
    // 砖块用 wall.png（8×8）绘制；受损后只画剩下的那半边，
    // 通过裁剪纹理矩形实现（8×8 纹理里，4 个单位 = 半格 65px）
    const BrickPart part = brickParts[static_cast<size_t>(r)][static_cast<size_t>(c)];
    sf::IntRect piece(0, 0, 8, 8);       // 纹理矩形（整块）
    sf::Vector2f offset(0.f, 0.f);       // 在格子内的偏移

    switch (part) {
        case BrickPart::Left:   piece = sf::IntRect(0, 0, 4, 8); break;                 // 剩左半边
        case BrickPart::Right:  piece = sf::IntRect(4, 0, 4, 8);                        // 剩右半边
                                offset.x = 4.f * TILE_SCALE; break;
        case BrickPart::Top:    piece = sf::IntRect(0, 0, 8, 4); break;                 // 剩上半边
        case BrickPart::Bottom: piece = sf::IntRect(0, 4, 8, 4);                        // 剩下半边
                                offset.y = 4.f * TILE_SCALE; break;
        case BrickPart::Gone:   return;                                                 // 已消失，不画
        default: break;                                                                 // Full 整块
    }

    sprite.setTexture(brickTex, true); // 先重置纹理矩形
    sprite.setTextureRect(piece);      // 再按受损状态裁剪
    sprite.setColor(sf::Color::White);
    sprite.setScale(TILE_SCALE, TILE_SCALE);
    const sf::FloatRect cell = cellRect(c, r);
    sprite.setPosition(cell.left + offset.x, cell.top + offset.y);
    target.draw(sprite);
}

void Map::drawStone(sf::RenderTarget& target, int c, int r) {
    // 石头用 stone.png（8x8）绘制。每挨一发就沿子弹来向剥掉一条，
    // 剥三条（4px + 2px + 2px）正好打光整格 —— 挨了几发、从哪边挨的都看得出来。
    sf::IntRect piece = stoneRect[static_cast<size_t>(r)][static_cast<size_t>(c)];
    if (piece.width <= 0 || piece.height <= 0) {
        // 兜底：万一某条路径没初始化过剩余矩形，按满块画（剥光时格子已变空地，不会走到这）
        piece = sf::IntRect(0, 0, STONE_TEX_SIZE, STONE_TEX_SIZE);
    }
    sprite.setTexture(stoneTex, true); // 先重置纹理矩形
    sprite.setTextureRect(piece);      // 再按剩余部分裁剪
    sprite.setColor(sf::Color::White);
    sprite.setScale(TILE_SCALE, TILE_SCALE);
    const sf::FloatRect cell = cellRect(c, r);
    // 剩余部分在素材里的偏移要换算成格子内的偏移，否则会整块贴到格子左上角
    sprite.setPosition(cell.left + piece.left * TILE_SCALE,
                       cell.top + piece.top * TILE_SCALE);
    target.draw(sprite);
}

void Map::damageBrick(int c, int r, sf::Vector2f dir, int damage) {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) return; // 地图外（越界格）不处理
    if (grid[static_cast<size_t>(r)][static_cast<size_t>(c)] != Tile::Brick) return;

    BrickPart& part = brickParts[static_cast<size_t>(r)][static_cast<size_t>(c)];
    // 攻击力道具：伤害 >= 2 时一发就能把整块砖打没（不需要先经过「半边」这一档）
    if (damage >= 2) {
        part = BrickPart::Gone;
        grid[static_cast<size_t>(r)][static_cast<size_t>(c)] = Tile::Empty;
        return;
    }
    if (part != BrickPart::Full) {
        // 已经是半块 → 这一发把剩下的半边也打掉，整块消失，格子变成可通行
        part = BrickPart::Gone;
        grid[static_cast<size_t>(r)][static_cast<size_t>(c)] = Tile::Empty;
        return;
    }
    // 整块 → 打掉"受击的那半边"（子弹来向的那一侧），保留另一侧
    if (std::fabs(dir.x) >= std::fabs(dir.y)) {
        // 横向飞行的子弹：从左来打掉左半（剩右半），从右来打掉右半（剩左半）
        part = (dir.x > 0.f) ? BrickPart::Right : BrickPart::Left;
    } else {
        // 纵向飞行：从上来打掉上半（剩下半），从下来打掉下半（剩上半）
        part = (dir.y > 0.f) ? BrickPart::Bottom : BrickPart::Top;
    }
}

void Map::damageStone(int c, int r, sf::Vector2f dir, int damage) {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) return; // 地图外（越界格）不处理
    if (grid[static_cast<size_t>(r)][static_cast<size_t>(c)] != Tile::Stone) return;

    // —— 石头硬度 3：攻击力不足 3 打不动（子弹照样被挡下，但不掉耐久）——
    //    这是需求点：以前攻击力 1 也能慢慢把石头磨掉
    if (damage < GameConfig::STONE_HARDNESS) return;

    int& hp = stoneHp[static_cast<size_t>(r)][static_cast<size_t>(c)];
    if (hp <= 0) hp = STONE_DURABILITY; // 兜底：历史数据没初始化过耐久时按满耐久算

    // 这一发剥掉几条像素：第 1 发 4px（掉受击半边，和砖块一样），后两发各 2px。
    // 攻击力道具让 damage > 1：一次扣掉多点耐久，对应地一次剥掉多条。
    int idx = STONE_DURABILITY - hp;                                        // 0 / 1 / 2
    if (idx < 0) idx = 0;
    if (idx >= STONE_DURABILITY) idx = STONE_DURABILITY - 1;
    const int peel = STONE_PEEL[static_cast<size_t>(idx)];

    sf::IntRect& remain = stoneRect[static_cast<size_t>(r)][static_cast<size_t>(c)];
    // 沿子弹来向剥：子弹往右飞 = 从左边打来 = 剥掉左侧一条（与 damageBrick 判定一致）
    if (std::fabs(dir.x) >= std::fabs(dir.y)) {
        if (dir.x > 0.f) { remain.left += peel; remain.width -= peel; }
        else             { remain.width -= peel; }
    } else {
        if (dir.y > 0.f) { remain.top += peel; remain.height -= peel; }
        else             { remain.height -= peel; }
    }
    if (remain.width < 0) remain.width = 0;
    if (remain.height < 0) remain.height = 0;

    // 扣掉的耐久 = 攻击力 - 硬度 + 1：攻击 3 扣 1（3 发碎）、4 扣 2（2 发）、5 扣 3（1 发）
    const int hit = damage - GameConfig::STONE_HARDNESS + 1;
    hp -= (hit > 0 ? hit : 1);
    if (hp <= 0) {
        // 打够了：石头整块碎裂，格子变成可通行的空地
        grid[static_cast<size_t>(r)][static_cast<size_t>(c)] = Tile::Empty;
        hp = 0;
    }
}

bool Map::bulletHit(const sf::FloatRect& rect, sf::Vector2f dir, bool fromPlayer, int damage) {
    const int c0 = static_cast<int>((rect.left - originX) / TILE_SIZE);
    const int c1 = static_cast<int>((rect.left + rect.width - originX) / TILE_SIZE);
    const int r0 = static_cast<int>((rect.top - originY) / TILE_SIZE);
    const int r1 = static_cast<int>((rect.top + rect.height - originY) / TILE_SIZE);

    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            switch (tileAt(c, r)) {
                case Tile::Brick:
                    damageBrick(c, r, dir, damage); // 打掉受击半边（第二发整块消失）
                    return true;
                case Tile::Stone:
                    damageStone(c, r, dir, damage); // 沿子弹来向剥掉一条，累计耐久打光才碎
                    return true;
                case Tile::Camp:
                    // 基地：谁打中都爆 —— 敌方子弹打爆、玩家自己误击也一样，
                    // 爆了就是本局失败，由 main.cpp 结算
                    destroyCamp();
                    return true;
                default:
                    break; // 水/草/冰不挡子弹
            }
        }
    }
    return false; // 没打到任何实体
}

Map::BrickPart Map::brickPartAt(int c, int r) const {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) return BrickPart::Full;
    return brickParts[static_cast<size_t>(r)][static_cast<size_t>(c)];
}

int Map::stoneHpAt(int c, int r) const {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) return 0;
    return stoneHp[static_cast<size_t>(r)][static_cast<size_t>(c)];
}
