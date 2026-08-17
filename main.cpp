#include <iostream>
#include <SFML/Graphics.hpp>

#include "tank/Tank.h"

int main() {
    system("chcp 65001 > nul");
    sf::RenderWindow window(sf::VideoMode(2000, 1400), "Tank");
    Tank playerTank;
    sf::Vector2f moveDirection; //坦克的移动方向
    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) moveDirection = {0.f,-1.f}; //向上
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) moveDirection = {0.f,1.f}; //向下
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) moveDirection = {-1.f,0.f}; //向左
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) moveDirection = {1.f,0.f}; //向右
        }
        playerTank.update(moveDirection);
        window.clear();
        playerTank.draw(window);
        moveDirection = sf::Vector2f(0.f,0.f); //重置移动方向向量
        window.display();
    }
    return 0;
}
