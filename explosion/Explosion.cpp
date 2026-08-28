#include "Explosion.h"

#include <iostream>

Explosion::Explosion() {
    std::string boomPath1 = "D:/CLionProject/Tank/img/effect/boom/boom2/boom2_0.png";
    std::string boomPath2 = "D:/CLionProject/Tank/img/effect/boom/boom2/boom2_1.png";
    std::vector<std::string> filePaths = {
        boomPath1,
        boomPath2
    };
    // 存储所有纹理
    for (const auto &path: filePaths) {
        sf::Texture texture;
        if (!texture.loadFromFile(path)) {
            std::cout << "图片加载失败." << path << std::endl;
            continue; // 加载失败的帧跳过，不影响其他帧
        }
        frames.push_back(std::move(texture)); // 需要存储纹理，否则会被销毁
    }
    sprite.setScale(scale, scale);
}

bool Explosion::playAnimation(float deltaTime) {
    if (!isStartPlay) return isFinished;
    frameTimer += deltaTime;
    if (frameTimer >= frameDuration) {
        frameTimer = 0.f;
        currentFrame++;
        if (currentFrame >= static_cast<int>(frames.size())) {
            isFinished = true;        // 所有帧播放完毕
            isStartPlay = false;
            return isFinished;
        }
        sprite.setTexture(frames[currentFrame]);
        updateSpriteOrigin();   // 各帧尺寸可能不同，换帧后重新对齐中心
    }
    return isFinished;
}

void Explosion::draw(sf::RenderWindow &window) {
    if (!isFinished) {
        window.draw(sprite);
    }
}

void Explosion::updateSpriteOrigin() {
    // 锚点设为精灵中心：setPosition 传入的坐标即爆炸中心（与坦克中心一致）
    sf::FloatRect l = sprite.getLocalBounds();
    sprite.setOrigin(l.width / 2.f, l.height / 2.f);
}

void Explosion::setPosition(sf::Vector2f position) {
    sprite.setPosition(position);
}

void Explosion::startPlayAnimation() {
    isStartPlay = true;
    isFinished = false;
    currentFrame = 0;      // 总是从第 1 帧开始（原代码 ++ 会导致跳帧/多次调用越界）
    frameTimer = 0.f;
    if (!frames.empty()) {
        sprite.setTexture(frames[0]);
        updateSpriteOrigin();
    }
}
