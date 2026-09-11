#ifndef TANK_TOAST_H
#define TANK_TOAST_H

#include <SFML/Graphics.hpp>
#include <string>

/**
 * 功能: 屏幕中央的弹出提示框（保存 / 修改 的成功、失败提示都用它）。
 *       半透明遮罩 + 居中信息框：成功绿框、失败红框；
 *       回车 / 空格 / Esc / 左键点击均可关闭，3.5 秒后也会自动消失。
 * 作者: yys
 */
class Toast {

public:
    /**
     * 功能: 初始化提示框（不显示）
     * 参数: 无
     * 返回: 无
     * 作者: yys
    **/
    Toast();

    /**
     * 功能: 弹出提示（文字用 GDI+ 现场渲染成纹理）
     * 参数: text 提示内容; success true=成功（绿框）false=失败（红框）
     * 返回: void
     * 作者: yys
    **/
    void show(const std::string& text, bool success);

    /**
     * 功能: 关闭提示
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void dismiss();

    /**
     * 功能: 提示是否正在显示
     * 参数: 无
     * 返回: bool true=正在显示
     * 作者: yys
    **/
    bool visible() const { return timer > 0.f; }

    /**
     * 功能: 推进倒计时（到时自动关闭）
     * 参数: dt 帧间隔（秒）
     * 返回: void
     * 作者: yys
    **/
    void update(float dt);

    /**
     * 功能: 绘制提示（遮罩 + 信息框 + 文字 + 关闭提示）
     * 参数: window 目标窗口
     * 返回: void
     * 作者: yys
    **/
    void draw(sf::RenderWindow& window);

private:
    static constexpr float AUTO_HIDE_SECONDS = 3.5f; // 自动关闭时间（秒）

    sf::Texture textTexture;   // 提示文字
    sf::Texture hintTexture;   // "回车 / 点击 关闭"
    sf::RectangleShape overlay; // 全屏半透明遮罩
    sf::RectangleShape box;     // 信息框底
    sf::RectangleShape border;  // 信息框边框（成功绿 / 失败红）
    sf::Sprite sprite;          // 复用精灵
    float timer = 0.f;          // 剩余显示时间
    bool success = true;        // 本次提示是成功还是失败
};

#endif //TANK_TOAST_H
