#ifndef TANK_PLAYER_H
#define TANK_PLAYER_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

class Tank {

private:
    sf::Sprite tankSprite; //坦克精灵
    sf::Texture tankTexture; //坦克纹理
    const float moveSpeed = 2000.f; //坦克移动速度
    sf::Vector2f position = {100.f,100.f}; //坦克的初始位置
    sf::Vector2f direction; //坦克的方向向量
    const float dateTime = 0.033f; //设置帧率 120帧

public:
    explicit Tank(); //初始化坦克
    void update(sf::Vector2f moveDirection); //更新坦克的位置
    void draw(sf::RenderWindow& window); //绘制坦克
    void move(sf::Vector2f moveDirection);
};


#endif //TANK_PLAYER_H
