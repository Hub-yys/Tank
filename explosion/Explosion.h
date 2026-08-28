#ifndef EXPLOSION_H
#define EXPLOSION_H
#include <SFML/Graphics.hpp>


class Explosion {
private:
    sf::Sprite sprite;
    std::vector<sf::Texture> frames;  // 所有帧
    int currentFrame = 0;
    float frameTimer = 0.f;
    float frameDuration = 0.15f;    // 每帧显示时间（秒）：原 1.f 太慢，2 帧爆炸要 2 秒
    bool isFinished = true; //是否播放完毕
    bool isStartPlay = false; //是否开始播放
    const float scale = 5.f; //放大倍数
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸

public:
    Explosion();
    void setPosition(sf::Vector2f position);
    bool playAnimation(float deltaTime);
    void draw(sf::RenderWindow& window);
    void startPlayAnimation();
    void updateSpriteOrigin(); //把精灵锚点设到中心（与坦克一致，保证位置对齐）
};



#endif //EXPLOSION_H
