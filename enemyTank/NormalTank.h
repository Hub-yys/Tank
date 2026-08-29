//
// Created by 86176 on 2026/8/28.
//

#ifndef NORMALTANK_H
#define NORMALTANK_H
#include "EnemyTank.h"


// 普通坦克：三种外观（e1/e2/e3），属性完全一致（速度、血量与基类相同）
// 注意是 public 继承 —— class 默认 private 继承，那样基类成员对外全部不可见
class NormalTank : public EnemyTank {

public:
    enum class Skin { E1, E2, E3 }; //三种外观，仅贴图不同

    /**
     *功能: 初始化普通坦克
     *参数: skin 外观类型 E1/E2/E3; position 初始坐标
     *返回: 无
     *作者: yys
    **/
    explicit NormalTank(Skin skin = Skin::E1,
                        sf::Vector2f position = sf::Vector2f(500.f, 700.f)); //初始化坦克


};



#endif //NORMALTANK_H
