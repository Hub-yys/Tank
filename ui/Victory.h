#ifndef TANK_VICTORY_H
#define TANK_VICTORY_H

#include <SFML/Graphics.hpp>

/**
 * 功能: 通关界面：7 关全部打完（或者用 F1 后门全部跳过）之后显示。
 *       在冻结的最后一帧画面上盖一层暗色遮罩 + "全部通关" 大字 +
 *       全程总积分，点屏幕任意位置 / 按回车返回主菜单，关闭窗口退出程序。
 *
 *       如果本局用过 F1 跳关，底部会额外提示用过几次 —— 后门要留痕。
 * 作者: yys
 */
class Victory {

public:
    // 返回值：RESTART=回到开始菜单；EXIT=退出程序
    enum Action { RESTART = 0, EXIT = -1 };

    /**
     * 功能: 初始化界面（文字纹理构造时生成一次）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    Victory();

    /**
     * 功能: 运行通关界面循环（阻塞），直到点击/回车或关闭窗口
     * 参数: window 目标窗口; totalScore 全程累计积分; f1Used 本局用了几次 F1 跳关
     * 返回: Action RESTART=返回开始菜单；EXIT=退出程序
     * 作者: yys
    **/
    int run(sf::RenderWindow& window, int totalScore, int f1Used);

private:
    sf::Texture titleTexture;    // "全部通关"
    sf::Texture subtitleTexture; // "ALL LEVELS CLEARED"
    sf::Texture scoreTexture;    // "总积分 N"
    sf::Texture f1Texture;       // "本局使用了 N 次 F1 跳关"（f1Used>0 才显示）
    sf::Texture hintTexture;     // 底部提示
    sf::Sprite sprite;
    sf::RectangleShape overlay;  // 半透明遮罩（压暗下面冻结的游戏画面）

    /**
     * 功能: 绘制一帧
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);
};

#endif //TANK_VICTORY_H
