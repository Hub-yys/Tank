//
// Created by 86176 on 2026/8/28.
//

#include <iostream>
#include "NormalTank.h"


NormalTank::NormalTank(Skin skin, sf::Vector2f position) {
    // 三种外观各自对应的贴图，属性完全一致，只有图片不同
    static const std::string skinPaths[] = {
            "img/enemy/e1_0_0.png",
            "img/enemy/e2_0_0.png",
            "img/enemy/e3_0_0.png"
    };
    int index = static_cast<int>(skin);
    initTank(skinPaths[index], position); //复用基类的初始化流程（贴图 + 位置 + 缩放 + 朝向）
}
