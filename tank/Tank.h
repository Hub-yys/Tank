#ifndef TANK_PLAYER_H
#define TANK_PLAYER_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

class Tank {

private:
    sf::Sprite tankSprite; //坦克精灵
    sf::Texture tankTexture; //坦克纹理
    std::string tankPath = "D:/CLionProject/Tank/img/player/p1/p1_0_0.png"; //坦克图片的绝对路径
    const float moveSpeed = 500.f; //坦克移动速度
    sf::Vector2f position = {200.f,200.f}; //坦克的初始位置
    sf::Vector2f direction; //坦克的方向向量
    const float scale = 10.f; //放大倍数
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸
    int health = 3; //生命值（初始 3，被敌方子弹命中一次扣 1）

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
     *参数: moveDirection 按键给出的移动方向向量; window 窗口（用于钳制边界）; dateTime 帧间隔（秒）
     *返回: void
     *作者: yys
    **/
    void update(sf::Vector2f moveDirection,sf::RenderWindow& window,float dateTime);

    /**
     *功能: 把坦克绘制到窗口
     *参数: window 目标窗口
     *返回: void
     *作者: yys
    **/
    void draw(sf::RenderWindow& window);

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
     *功能: 扣除生命值（被敌方子弹命中一次扣 1 点，最低扣到 0）
     *参数: reduce 本次扣除的生命值
     *返回: void
     *作者: yys
    **/
    void setHealth(int reduce);

    /**
     *功能: 玩家坦克是否还存活（生命值 > 0）
     *参数: 无
     *返回: bool true=存活
     *作者: yys
    **/
    bool isAlive();
};


#endif //TANK_PLAYER_H
