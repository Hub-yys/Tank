#ifndef BULLET_H
#define BULLET_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>
#include "common/GameConfig.h"
#include "common/GamePaths.h"


class Tank;

class Bullet {
private:
    float bulletSpeed = 1000.f; //子弹的移动速度
    std::string bulletPath = GamePaths::resolve("img/bullet/bullet.png"); //子弹图片路径
    sf::Sprite bulletSprite; //子弹精灵
    sf::Texture bulletTexture; //子弹纹理
    sf::Vector2f bulletPosition; //子弹的位置
    sf::Vector2f bulletDirection; //子弹的方向向量
    bool state = false; //子弹的状态 false:死亡 true:存活
    int damage = 1;      // 这一发的攻击力（受伤 = 攻击 - 目标防御，最低掉 1）
    float scale = 3.f * GameConfig::ART_SCALE; //放大倍数（随格子尺寸同步缩小）
    // sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸

public:
    /**
     *功能: 初始化子弹（加载贴图、设置缩放并置为存活状态）
     *参数: 无
     *返回: 无
     *作者: yys
    **/
    explicit Bullet();

    /**
     *功能: 拷贝构造（vector 扩容/复制时使用）。sf::Sprite 拷贝时只复制纹理指针，
     *      会指向源对象的纹理，这里重新绑定到自己的纹理副本，避免悬空指针
     *参数: other 被拷贝的子弹
     *返回: 无
     *作者: yys
    **/
    Bullet(const Bullet& other);

    /**
     *功能: 拷贝赋值（同拷贝构造，重新绑定精灵到自己的纹理）
     *参数: other 被拷贝的子弹
     *返回: Bullet& 自身引用
     *作者: yys
    **/
    Bullet& operator=(const Bullet& other);

    /**
     *功能: 移动构造（vector 扩容时使用）。纹理被移动后地址变化，精灵需重新绑定
     *参数: other 被移动的子弹
     *返回: 无
     *作者: yys
    **/
    Bullet(Bullet&& other) noexcept;

    /**
     *功能: 移动赋值（同移动构造，重新绑定精灵到自己的纹理）
     *参数: other 被移动的子弹
     *返回: Bullet& 自身引用
     *作者: yys
    **/
    Bullet& operator=(Bullet&& other) noexcept;

    /**
     *功能: 更新子弹位置：沿方向向量按速度移动，飞出窗口后销毁
     *参数: dateTime 帧间隔（秒）; window 窗口（用于判断是否出界）
     *返回: void
     *作者: yys
    **/
    void update(float dateTime,sf::RenderWindow &window);

    /**
     *功能: 设置子弹的飞行方向（与发射它的坦克朝向一致）
     *参数: tankDirection 方向向量
     *返回: void
     *作者: yys
    **/
    void setBulletDirectionn(sf::Vector2f tankDirection);

    /**
     *功能: 设置子弹的初始位置（与发射它的坦克位置一致）
     *参数: tankPosition 位置坐标
     *返回: void
     *作者: yys
    **/
    void setBulletPosition(sf::Vector2f tankPosition);

    /**
     *功能: 把子弹绘制到窗口（已销毁的不绘制）
     *参数: window 目标窗口
     *返回: void
     *作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     *功能: 判断子弹是否飞出窗口边框（场地边界），带 10px 容差
     *参数: window 窗口
     *返回: bool true:已出界 false:还在窗口内
     *作者: yys
    **/
    bool isOverOfBounds(sf::RenderWindow& window);

    /**
     *功能: 判断两个精灵是否碰撞（用包围盒相交检测，如子弹打中坦克）
     *参数: sprite1 第一个精灵; sprite2 第二个精灵
     *返回: bool true:包围盒相交（命中） false:未相交
     *作者: yys
    **/
    bool isAtackTarget(sf::Sprite sprite1,sf::Sprite sprite2);

    /**
     *功能: 获取子弹的精灵（碰撞检测时用其包围盒）
     *参数: 无
     *返回: sf::Sprite 子弹精灵的副本
     *作者: yys
    **/
    sf::Sprite getBulletSprite();

    /**
     *功能: 获取子弹的飞行方向（命中地图砖块时用来判断打掉哪半边）
     *参数: 无
     *返回: sf::Vector2f 方向向量（轴对齐：上下左右）
     *作者: yys
    **/
    sf::Vector2f getBulletDirection();

    /**
     *功能: 销毁子弹（状态置为死亡，死亡后不再更新/绘制）
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void destroy();

    /**
     *功能: 设置这一发的攻击力（开火方的攻击力）
     *参数: dmg 攻击力
     *返回: void
     *作者: yys
    **/
    void setDamage(int dmg);

    /**
     *功能: 获取这一发的攻击力
     *参数: 无
     *返回: int 攻击力
     *作者: yys
    **/
    int getDamage() const;

    /**
     *功能: 获取子弹的存活状态
     *参数: 无
     *返回: bool true:存活 false:死亡
     *作者: yys
    **/
    bool getBulletState();
};



#endif //BULLET_H
