//
// Created by 86176 on 2026/8/12.
//

#ifndef TANK_PLAYER_H
#define TANK_PLAYER_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>

class Tank {

private:
    sf::Sprite tankSprite; //坦克精灵
    sf::Texture tankTexture; //坦克纹理
    float moveSpeed = 20.f; //坦克移动速度
    sf::Vector2f position = {100.f,100.f}; //坦克的初始位置
    sf::Vector2f direction = {0.f,1.f}; //坦克的方向向量

public:
    explicit Tank(); //初始化坦克
    void update(sf::RenderWindow& window); //更新坦克的位置
    void draw(sf::RenderWindow& window); //绘制坦克
    void move();
};


#endif //TANK_PLAYER_H
