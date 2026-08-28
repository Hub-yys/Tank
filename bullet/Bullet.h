#ifndef BULLET_H
#define BULLET_H
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics.hpp>


class Tank;

class Bullet {
private:
    float bulletSpeed = 1000.f; //子弹的移动速度
    std::string bulletPath = "D:/CLionProject/Tank/img/bullet/bullet.png"; //子弹图片的绝对路径
    sf::Sprite bulletSprite; //子弹精灵
    sf::Texture bulletTexture; //子弹纹理
    sf::Vector2f bulletPosition; //子弹的位置
    sf::Vector2f bulletDirection; //子弹的方向向量
    bool state = false; //子弹的状态 false:死亡 true:存活
    float scale = 3.f; //放大倍数
    // sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸

public:
    explicit Bullet(); //初始化子弹
    void update(float dateTime,sf::RenderWindow &window); //更新子弹的位置
    void setBulletDirectionn(sf::Vector2f tankPosition);
    void setBulletPosition(sf::Vector2f tankPosition);
    void draw(sf::RenderWindow& window); //绘制子弹
    bool isOverOfBounds(sf::RenderWindow& window);
    bool isAtackTarget(sf::Sprite sprite1,sf::Sprite sprite2);
    sf::Sprite getBulletSprite();
    void destroy();
    bool getBulletState();
};



#endif //BULLET_H
