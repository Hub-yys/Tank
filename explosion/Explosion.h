#ifndef EXPLOSION_H
#define EXPLOSION_H
#include <SFML/Graphics.hpp>
#include <vector>

#include "common/GameConfig.h"


class Explosion {
private:
    sf::Sprite sprite;
    // 帧纹理用**进程级共享缓存**（static）：爆炸会有很多个同时播，
    // 每个实例都自己 loadFromFile 会反复读盘 + 反复上传显存（原来就是这么写的，
    // 而且因为只有一个实例，多辆敌人同帧被击毁时只能看到最后一个爆炸）
    const std::vector<sf::Texture>* frames = nullptr;
    int currentFrame = 0;
    float frameTimer = 0.f;
    float frameDuration = 0.15f;    // 每帧显示时间（秒）：原 1.f 太慢，2 帧爆炸要 2 秒
    bool isFinished = true; //是否播放完毕
    bool isStartPlay = false; //是否开始播放
    float scale = 5.f * GameConfig::ART_SCALE; //放大倍数（不能是 const：Explosion 要能放进 vector 里移动）
    sf::Vector2f scaledSize;  //缓存缩放后的实际尺寸

    /**
     *功能: 取共享的爆炸帧纹理（第一次调用时加载，之后复用）
     *参数: 无
     *返回: const std::vector<sf::Texture>&
     *作者: yys
    **/
    static const std::vector<sf::Texture>& sharedFrames();

public:
    /**
     *功能: 初始化爆炸动画（引用共享帧纹理并设置缩放，不读盘）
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
     *功能: 查询是否已播放完毕（容器里用它决定什么时候回收这个实例）
     *参数: 无
     *返回: bool true=播完了 / 没在播
     *作者: yys
    **/
    bool finished() const { return isFinished; }

    /**
     *功能: 把爆炸动画绘制到窗口（未开始或已结束的不绘制）
    参数: window 目标窗口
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
    参数: 无
     *返回: void
     *作者: yys
    **/
    void updateSpriteOrigin();
};



#endif //EXPLOSION_H
