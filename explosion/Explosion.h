#ifndef EXPLOSION_H
#define EXPLOSION_H
#include <SFML/Graphics.hpp>


class Explosion {
private:
    sf::Sprite sprite;
    std::vector<sf::Texture> frames;  // 所有帧
    int currentFrame = 0;
    float frameTimer = 0.f;
    float frameDuration = 0.05f;      // 每帧显示时间（秒）
    bool isActive = true;
    const float scale = 10.f; //放大倍数
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸

public:
    Explosion();
    void setPosition(sf::Vector2f position);
    void playAnimation(float deltaTime);
    void draw(sf::RenderWindow& window);
};



#endif //EXPLOSION_H
