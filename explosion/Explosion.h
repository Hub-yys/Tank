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
    /**
     *功能: 初始化爆炸动画（加载所有爆炸帧贴图并设置缩放）
     *参数: 无
     *返回: 无
     *作者: yys
    **/
    Explosion();

    /**
     *功能: 设置爆炸动画的显示位置（精灵锚点在中心，传入即爆炸中心坐标）
     *参数: position 爆炸中心坐标
     *返回: void
     *作者: yys
    **/
    void setPosition(sf::Vector2f position);

    /**
     *功能: 推进爆炸动画：按帧时长切换贴图，全部播完后标记结束
     *参数: deltaTime 帧间隔（秒）
     *返回: bool 是否播放完毕
     *作者: yys
    **/
    bool playAnimation(float deltaTime);

    /**
     *功能: 把爆炸动画绘制到窗口（未开始或已结束的不绘制）
     *参数: window 目标窗口
     *返回: void
     *作者: yys
    **/
    void draw(sf::RenderWindow& window);

    /**
     *功能: 开始播放爆炸动画（重置到第 1 帧并置为播放中状态）
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void startPlayAnimation();

    /**
     *功能: 把精灵锚点设到中心（与坦克一致，保证位置对齐）
     *参数: 无
     *返回: void
     *作者: yys
    **/
    void updateSpriteOrigin();
};



#endif //EXPLOSION_H
