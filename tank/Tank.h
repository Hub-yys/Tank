#ifndef TANK_PLAYER_H
#define TANK_PLAYER_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

#include <deque>
#include <utility>

#include "common/GameConfig.h"
#include "common/GamePaths.h"
#include "common/PlayerBuild.h"

class Tank {

private:
    sf::Sprite tankSprite; //坦克精灵
    sf::Texture tankTexture; //坦克纹理
    std::string tankPath = GamePaths::resolve("img/player/p1/p1_0_0.png"); //坦克图片路径
    // 坦克移动速度。**不再是 const**：移速道具会改它（见 PropKind::MoveSpeed）
    float moveSpeed = GameConfig::PLAYER_MOVE_SPEED;
    sf::Vector2f position = {200.f,200.f}; //坦克的初始位置
    sf::Vector2f direction; //坦克的方向向量
    const float scale = 10.f * GameConfig::ART_SCALE; //放大倍数（随格子尺寸同步缩小）
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸
    int health = GameConfig::PLAYER_BASE_HEALTH; //生命值（被打中一次扣 1；商店买的额外生命在每关开局由 runGame 叠加）
    int defense = GameConfig::PLAYER_BASE_DEFENSE; // 防御力：受伤 = 攻击 - 防御（最低掉 1）
    int attack = GameConfig::PLAYER_BASE_ATTACK;   // 攻击力（子弹伤害 = 攻击 - 目标防御）
    sf::Vector2f velocity = {0.f, 0.f}; //当前速度向量。在冰面上它是"惯性"而不是瞬时值：
                                        //松开按键后会慢慢衰减，坦克因此会继续往前滑

    // —— 机型Ⅴ的移动拖影：残影精灵 + 剩余寿命（秒）——
    std::deque<std::pair<sf::Sprite, float>> trail;
    float trailTimer = 0.f;
    bool trailOn = false;               // 只有最后一档机型（Ⅴ）才开
    static constexpr float TRAIL_LIFE = 0.24f; // 单个残影的寿命
    static constexpr float TRAIL_STEP = 0.045f; // 每隔多久留一个影

public:
    /**
     *功能: 初始化玩家坦克（加载贴图、设置缩放/原点/初始位置与初始朝向）
     *参数: 无
     *返回: 无
     *作者: yys
    **/
    explicit Tank();

    /**
     *功能: 根据按键方向更新坦克：方向变化时旋转朝向，否则按速度移动，并限制在窗口边框内
     *参数: moveDirection 按键给出的移动方向向量; window 窗口（用于钳制边界）;
     *      dateTime 帧间隔（秒）; onIce 坦克当前是否站在冰面上
     *      （在冰上时速度带惯性：松手会继续滑、转弯会漂移，见 GameConfig::ICE_RESPONSE）
     *返回: void
     *作者: yys
    **/
    void update(sf::Vector2f moveDirection,sf::RenderWindow& window,float dateTime,bool onIce = false);

    /**
     *功能: 把坦克绘制到窗口
     *参数: window 目标窗口
     *返回: void
     *作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     *功能: 更新移动拖影（每帧调用）：淘汰过期残影，并按间隔在移动时补一个新残影
     *参数: dateTime 帧间隔（秒）
     *返回: void
     *作者: yys
    **/
    void updateTrail(float dateTime);

    /**
     *功能: 防止坦克越过窗口边框（场地边界），越界时钳制回边框内沿
     *参数: window 窗口
     *返回: void
     *作者: yys
    **/
    void preOverBorder(sf::RenderWindow& window);

    /**
     *功能: 获取坦克当前的方向向量
     *参数: 无
     *返回: sf::Vector2f 方向向量
     *作者: yys
    **/
    sf::Vector2f getTankDirection();

    /**
     *功能: 获取坦克当前的位置坐标
     *参数: 无
     *返回: sf::Vector2f 位置坐标
     *作者: yys
    **/
    sf::Vector2f getTankPositon();

    /**
     *功能: 获取坦克的包围盒（碰撞检测用，随旋转/缩放实时计算）
     *参数: 无
     *返回: sf::FloatRect 坦克的全局包围盒
     *作者: yys
    **/
    sf::FloatRect getTankBounds() const;

    /**
     *功能: 设置坦克的位置（碰撞回退时恢复到移动前的位置）
     *参数: newPos 新的位置坐标
     *返回: void
     *作者: yys
    **/
    void setTankPosition(sf::Vector2f newPos);

    /**
     *功能: 获取玩家坦克当前生命值
     *参数: 无
     *返回: int 剩余生命值
     *作者: yys
    **/
    int getHealth();

    /**
     *功能: 获取防御力（受伤 = 攻击 - 防御）
     *参数: 无
     *返回: int 防御力
     *作者: yys
    **/
    int getDefense() const;

    /**
     *功能: 设置防御力
     *参数: def 防御力
     *返回: void
     *作者: yys
    **/
    void setDefense(int def);

    /**
     *功能: 获取攻击力（子弹伤害 = 攻击 - 目标防御）
     *参数: 无
     *返回: int 攻击力
     *作者: yys
    **/
    int getAttack() const;

    /**
     *功能: 设置攻击力
     *参数: atk 攻击力
     *返回: void
     *作者: yys
    **/
    void setAttack(int atk);

    /**
     *功能: 按「攻击 - 防御」算出这一击实际该扣多少血（最低 1）
     *参数: atk 来袭方的攻击力
     *返回: int 实际伤害
     *作者: yys
    **/
    int damageFrom(int atk) const;

    /**
     *功能: 扣除生命值（被敌方子弹命中一次扣 1 点，最低扣到 0）
     *参数: reduce 本次扣除的生命值
     *返回: void
     *作者: yys
    **/
    void setHealth(int reduce);

    /**
     *功能: 获取当前移动速度（像素/秒）
     *参数: 无
     *返回: float 移动速度
     *作者: yys
    **/
    float getMoveSpeed() const;

    /**
     *功能: 设置移动速度（移速道具生效时调用）
     *参数: speed 新的移动速度（像素/秒）
     *返回: void
     *作者: yys
    **/
    void setMoveSpeed(float speed);

    /**
     *功能: 增加生命值（生命值道具生效时调用，与 setHealth 的扣血相对）
     *参数: add 本次增加的生命值
     *返回: void
     *作者: yys
    **/
    void addHealth(int add);

    /**
     *功能: 换一台机型（积分商店买来的，纯外观）：重新加载贴图并刷新原点与尺寸，位置和朝向保持不变
     *参数: index 机型档位（0 ~ PlayerBuildInfo::MODEL_COUNT-1，越界按 0 处理）
     *返回: void
     *作者: yys
    **/
    void setModel(int index);

    /**
     *功能: 玩家坦克是否还存活（生命值 > 0）
     *参数: 无
     *返回: bool true=存活
     *作者: yys
    **/
    bool isAlive();
};


#endif //TANK_PLAYER_H
