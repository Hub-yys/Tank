#ifndef TANK_GAMEOVER_H
#define TANK_GAMEOVER_H

#include <SFML/Graphics.hpp>
#include <string>

/**
 * 功能: 游戏结束界面：在冻结的游戏画面上盖一层暗色遮罩 + GAME OVER 图 + 提示文字，
 *       点击屏幕任意位置、按 Enter/Space 返回开始菜单，关闭窗口则退出程序
 * 作者: yys
 */
class GameOver {

public:
    // 返回值：RESTART=回到开始菜单；EXIT=退出程序
    enum Action { RESTART = 0, EXIT = -1 };

    /**
     * 功能: 初始化结束界面：加载 img/ui/gameoverBig.png 与中文提示文字
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    explicit GameOver();

    /**
     * 功能: 运行结束界面循环（阻塞），直到点击/回车或关闭窗口
     * 参数: window 目标窗口
     * 返回: Action RESTART=返回开始菜单；EXIT=退出程序
     * 作者: yys
    **/
    int run(sf::RenderWindow& window);

private:
    sf::Texture overTexture;   // GAME OVER 图（gameoverBig.png，124×80）
    sf::Sprite overSprite;     // 放大居中显示
    sf::Texture hintTexture;   // 底部中文提示（GDI+ 渲染，见 TextTexture.h）
    sf::Sprite hintSprite;
    sf::RectangleShape overlay; // 半透明遮罩（压暗下面冻结的游戏画面）

    /**
     * 功能: 绘制一帧结束界面
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);
};

#endif //TANK_GAMEOVER_H
