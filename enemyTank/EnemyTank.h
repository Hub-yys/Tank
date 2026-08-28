#ifndef TANK_ENEMY_H
#define TANK_ENEMY_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

class EnemyTank {

private:
    sf::Sprite enemyTankSprite; //敌方坦克精灵
    sf::Texture enemyTankTexture; //坦克纹理
    const float enemyTankSpeed = 500.f; //坦克移动速度
    sf::Vector2f enemyTankPosition = {500.f,700.f}; //坦克的初始位置
    sf::Vector2f enemyTankDirection; //坦克的方向向量
    bool state = false; //敌方坦克的状态 false:死亡 true:存活
    const float scale = 10.f; //放大倍数
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸
    float moveTimer = 0.f;    //换方向计时器（随机游走 AI）
    float shootTimer = 2.f;   //攻击频率
    int health = 3; //生命值


public:
    explicit EnemyTank(); //初始化坦克
    void update(sf::RenderWindow& window,float dateTime); //更新坦克的位置
    bool shouldShoot(float dateTime); //随机发射子弹
    void draw(sf::RenderWindow& window); //绘制坦克
    void preOverBorder(sf::RenderWindow& window);
    sf::Vector2f getTankDirection();
    sf::Vector2f getTankPositon();
    sf::Sprite getEnemyTankSprite();
    void destroy();
    bool getEnemyTankState();
    void setRandomDirection(); //随机选一个方向并旋转坦克朝向
    int getHealth();
    void setHealth(int reduce);
};


#endif //TANK_ENEMY_H
