#include <iostream>
#include <SFML/Graphics.hpp>

#include "tank/Tank.h"

int main() {
    system("chcp 65001 > nul");
    sf::RenderWindow window(sf::VideoMode(2000, 1400), "Tank");
    Tank playerTank;
    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
        }
        playerTank.update(window);
        window.clear();
        playerTank.draw(window);
        window.display();
    }
    return 0;
}
