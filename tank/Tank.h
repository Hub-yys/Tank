#ifndef TANK_PLAYER_H
#define TANK_PLAYER_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

class Tank {

private:
    sf::Sprite tankSprite; //坦克精灵
    sf::Texture tankTexture; //坦克纹理
    std::string tankPath = "D:/CLionProject/Tank/img/player/p1/p1_0_0.png"; //坦克图片的绝对路径
    const float moveSpeed = 40000.f; //坦克移动速度
    sf::Vector2f position = {200.f,200.f}; //坦克的初始位置
    sf::Vector2f direction; //坦克的方向向量
    const float scale = 10.f; //放大倍数
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸

public:
    explicit Tank(); //初始化坦克
    void update(sf::Vector2f moveDirection,sf::RenderWindow& window,float dateTime); //更新坦克的位置
    void draw(sf::RenderWindow& window); //绘制坦克
    void preOverBorder(sf::RenderWindow& window);
    sf::Vector2f getTankDirection();
    sf::Vector2f getTankPositon();
};


#endif //TANK_PLAYER_H
