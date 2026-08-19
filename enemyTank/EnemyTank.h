#ifndef TANK_ENEMY_H
#define TANK_ENEMY_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

class EnemyTank {

private:
    sf::Sprite enemyTankSprite; //敌方坦克精灵
    sf::Texture enemyTankTexture; //坦克纹理
    std::string enemyTankPath = "D:/CLionProject/Tank/img/enemy/e1_0_0.png"; //坦克图片的绝对路径
    const float enemyTankSpeed = 2000.f; //坦克移动速度
    sf::Vector2f enemyTankPosition = {500.f,700.f}; //坦克的初始位置
    sf::Vector2f enemyTankDirection; //坦克的方向向量
    const float scale = 10.f; //放大倍数
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸
    bool isAlive = true;

public:
    explicit EnemyTank(); //初始化坦克
    void update(sf::Vector2f moveDirection,sf::RenderWindow& window,float dateTime); //更新坦克的位置
    void draw(sf::RenderWindow& window); //绘制坦克
    void preOverBorder(sf::RenderWindow& window);
    sf::Vector2f getTankDirection();
    sf::Vector2f getTankPositon();
    sf::Sprite getEnemyTankSprite();
    void destroy();
    bool getEnemyTankAlive();
    void setEnemyTankAlive(bool b);
};


#endif //TANK_ENEMY_H
