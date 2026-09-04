#ifndef TANK_TEXTTEXTURE_H
#define TANK_TEXTTEXTURE_H

#include <SFML/Graphics.hpp>
#include <string>

/**
 * 功能: 用 Windows GDI+ 把字符串（UTF-8）渲染成一张 sf::Texture。
 *       说明: 当前使用的 SFML 2.6.1 构建渲染 CJK 字形存在缺陷（中文显示为
 *       方块/竖线），GDI+ 是 Windows 原生文本渲染器，中文可靠且带抗锯齿，
 *       因此菜单文字统一走这里生成纹理，再用精灵绘制。
 * 参数: utf8Text 文本内容(UTF-8); fontSize 字号(像素); color 文字颜色
 * 返回: sf::Texture 文字纹理（生成失败时返回空纹理，isEmpty()==true）
 * 作者: yys
**/
sf::Texture makeTextTexture(const std::string& utf8Text, unsigned int fontSize, const sf::Color& color);

#endif //TANK_TEXTTEXTURE_H
