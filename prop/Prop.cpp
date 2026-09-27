#include "prop/Prop.h"

#include <cstdlib>
#include <fstream>

#include "common/GameConfig.h"
#include "common/GamePaths.h"

namespace {

    // —— 道具效果数值（增益等级 → 实际数值）——
    // 射击间隔：每级 -0.05s，下限 0.08s（对应 4 → 5 → 6.7 → 10 → 12.5 发/秒）
    constexpr float FIRE_INTERVAL_BASE = 0.25f;
    constexpr float FIRE_INTERVAL_PER_LEVEL = 0.05f;
    constexpr float FIRE_INTERVAL_MIN = 0.08f;

    // 移动速度：每级 +50，上限 900（再快一帧位移就可能跨过一整格，碰撞会漏判）
    constexpr float MOVE_SPEED_BASE = 500.f;
    constexpr float MOVE_SPEED_PER_LEVEL = 50.f;
    constexpr float MOVE_SPEED_MAX = 900.f;

    // 道具贴图：素材 16×15，按一格（MAP_TILE_SIZE）缩放，随格子尺寸一起缩
    constexpr float PROP_SPRITE_SCALE = GameConfig::MAP_TILE_SIZE / 16.f;
    // 碰撞盒比一格略小（0.7 倍），避免擦边就算捡到
    constexpr float PICKUP_BOX_RATIO = 0.7f;

    // 道具贴图路径（按 PropKind 顺序：攻速 / 移速 / 攻击力 / 生命值）
    const char* const PROP_TEXTURE_PATHS[PropKind::Count] = {
            "img/prop/prop1.png",
            "img/prop/prop2.png",
            "img/prop/prop3.png",
            "img/prop/prop4.png",
    };

    // 素材是相对路径，CLion 默认工作目录是 cmake-build-debug，
    // 所以先探测相对路径，再回退到项目根目录（与 Sidebar / EnemyTank 的策略一致）
    bool loadTexture(sf::Texture& tex, const std::string& path) {
        auto readable = [](const std::string& p) {
            std::ifstream f(p, std::ios::binary);
            return f.good();
        };
        if (readable(path) && tex.loadFromFile(path)) return true;
        const std::string absPath = GamePaths::resolve(path);
        return readable(absPath) && tex.loadFromFile(absPath);
    }

} // namespace

// 静态成员定义（整局只加载一次）
std::array<sf::Texture, PropKind::Count> Prop::textures;
bool Prop::texturesLoaded = false;

const char* PropKind::name(Type t) {
    switch (t) {
        case FireRate:  return "攻速";
        case MoveSpeed: return "移速";
        case Damage:    return "攻击力";
        case Health:    return "生命值";
        default:        return "道具";
    }
}

float PlayerBuff::fireInterval() const {
    float v = FIRE_INTERVAL_BASE - FIRE_INTERVAL_PER_LEVEL * static_cast<float>(fireRateLevel);
    return v < FIRE_INTERVAL_MIN ? FIRE_INTERVAL_MIN : v;
}

float PlayerBuff::moveSpeed() const {
    float v = MOVE_SPEED_BASE + MOVE_SPEED_PER_LEVEL * static_cast<float>(moveSpeedLevel);
    return v > MOVE_SPEED_MAX ? MOVE_SPEED_MAX : v;
}

int PlayerBuff::bulletDamage() const {
    return 1 + damageLevel;
}

void Prop::ensureTextures() {
    if (texturesLoaded) return;
    for (int i = 0; i < PropKind::Count; ++i) {
        loadTexture(textures[static_cast<size_t>(i)], PROP_TEXTURE_PATHS[i]);
    }
    texturesLoaded = true;
}

void Prop::spawn(PropKind::Type type, const sf::Vector2f& center) {
    ensureTextures();
    type_ = type;
    center_ = center;
    life_ = GameConfig::PROP_LIFETIME;
    active_ = true;
}

void Prop::update(float dt) {
    if (!active_) return;
    life_ -= dt;
    if (life_ <= 0.f) {
        // 7 秒没被捡走 → 消失。注意这里**不碰配额**，
        // 配额只在 PropField::tryPickUp 里减，所以"没捡到"不算刷过
        active_ = false;
        life_ = 0.f;
    }
}

void Prop::draw(sf::RenderWindow& window) const {
    if (!active_) return;
    ensureTextures();

    // 剩余时间不多时闪烁提醒（每 0.15 秒切换一次显示/隐藏）
    if (life_ <= GameConfig::PROP_BLINK_AT) {
        const int phase = static_cast<int>(life_ / 0.15f);
        if (phase % 2 == 0) return;
    }

    const sf::Texture& tex = textures[static_cast<size_t>(type_)];
    if (tex.getSize().x == 0) return; // 贴图没加载到就不画

    sf::Sprite sprite(tex);
    sprite.setOrigin(sf::Vector2f(tex.getSize().x / 2.f, tex.getSize().y / 2.f));
    sprite.setScale(sf::Vector2f(PROP_SPRITE_SCALE, PROP_SPRITE_SCALE));
    sprite.setPosition(center_);
    window.draw(sprite);
}

sf::FloatRect Prop::bounds() const {
    const float half = GameConfig::MAP_TILE_SIZE * PICKUP_BOX_RATIO / 2.f;
    return sf::FloatRect(center_.x - half, center_.y - half, half * 2.f, half * 2.f);
}

void PropField::resetForLevel(int quota) {
    prop_.clear();
    timer_ = 0.f;
    remaining_ = quota;
}

float PropField::secondsToNextSpawn() const {
    const float left = GameConfig::PROP_SPAWN_INTERVAL - timer_;
    return left > 0.f ? left : 0.f;
}

bool PropField::pickSpawnCell(const Map& map, const std::vector<sf::FloatRect>& avoid,
                              sf::Vector2f& outCenter) {
    // 先收集所有符合条件的空格，再等概率挑一个（先收集后随机，
    // 否则"随机试几格就放弃"会让边角格永远刷不到）
    std::vector<sf::Vector2f> candidates;
    int playerC = -1, playerR = -1;
    if (map.hasPlayerSpawn()) map.getPlayerSpawnCell(playerC, playerR);

    for (int r = 0; r < GameConfig::MAP_ROWS; ++r) {
        for (int c = 0; c < GameConfig::MAP_COLS; ++c) {
            if (map.tileAt(c, r) != Map::Tile::Empty) continue;  // 只落在空地上
            if (c == playerC && r == playerR) continue;          // 不刷在玩家出生格上
            const sf::FloatRect cell = map.cellRect(c, r);
            bool blocked = false;
            for (const sf::FloatRect& a : avoid) {
                if (cell.intersects(a)) { blocked = true; break; }
            }
            if (blocked) continue;
            candidates.push_back(map.cellCenter(c, r));
        }
    }
    if (candidates.empty()) return false;
    outCenter = candidates[static_cast<size_t>(std::rand()) % candidates.size()];
    return true;
}

void PropField::update(float dt, const Map& map, const std::vector<sf::FloatRect>& avoid) {
    // 场上已有道具：只推进它的存在时间，刷新计时暂停
    // （同一时刻场上只会有 1 个道具，需求里就是"刷一个、7 秒、再刷下一个"）
    if (prop_.isActive()) {
        prop_.update(dt);
        return;
    }
    if (remaining_ <= 0) return; // 本关配额用完，不再刷新

    timer_ += dt;
    if (timer_ < GameConfig::PROP_SPAWN_INTERVAL) return;

    sf::Vector2f center;
    if (!pickSpawnCell(map, avoid, center)) return; // 挑不到空格就等下一轮再试

    const int kind = std::rand() % PropKind::Count;  // 每次只随机刷**一种**
    prop_.spawn(static_cast<PropKind::Type>(kind), center);
    timer_ = 0.f;
}

int PropField::tryPickUp(const sf::FloatRect& playerBounds) {
    if (!prop_.isActive()) return -1;
    if (!prop_.bounds().intersects(playerBounds)) return -1;

    const int kind = prop_.kind();
    prop_.clear();
    // 只有真的被捡到才扣配额："7 秒没捡到就消失"不消耗次数
    if (remaining_ > 0) --remaining_;
    return kind;
}
