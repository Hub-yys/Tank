#include "ViewUtil.h"

#include <algorithm>

#include "common/GameConfig.h"

namespace {

    // 缓存"上一次设置 view 时的窗口尺寸"。
    // 全屏切换和拖拽改窗口都会改变尺寸，尺寸没变就不必重设 view
    sf::Vector2u lastAppliedSize(0u, 0u);

    float logicalWidth() { return GameConfig::WINDOW_WIDTH; }

    float logicalHeight() { return GameConfig::WINDOW_HEIGHT; }

} // namespace

sf::View ViewUtil::gameView(const sf::Vector2u& windowSize) {
    const float lw = logicalWidth();
    const float lh = logicalHeight();

    sf::View view(sf::FloatRect(0.f, 0.f, lw, lh)); // 逻辑坐标系固定不变

    const float ww = static_cast<float>(windowSize.x);
    const float wh = static_cast<float>(windowSize.y);
    if (ww <= 0.f || wh <= 0.f) return view; // 窗口尺寸异常时用默认视口

    // 取较小的缩放比，保证整个逻辑画面都能装进窗口（另一方向留黑边）
    const float scale = std::min(ww / lw, wh / lh);
    const float vw = lw * scale;
    const float vh = lh * scale;

    view.setViewport(sf::FloatRect((ww - vw) * 0.5f / ww,  // 水平居中
                                   (wh - vh) * 0.5f / wh,  // 垂直居中
                                   vw / ww, vh / wh));
    return view;
}

void ViewUtil::apply(sf::RenderWindow& window) {
    const sf::Vector2u size = window.getSize();
    if (size == lastAppliedSize) return; // 尺寸没变，view 还是对的
    lastAppliedSize = size;
    window.setView(gameView(size));
}

void ViewUtil::reset() {
    lastAppliedSize = sf::Vector2u(0u, 0u); // 0×0 不可能是真实窗口，下一次 apply 必然重设
}

sf::Vector2f ViewUtil::mousePosition(const sf::RenderWindow& window) {
    const sf::Vector2i pixel = sf::Mouse::getPosition(window);
    return toLogical(window, pixel.x, pixel.y);
}

sf::Vector2f ViewUtil::toLogical(const sf::RenderWindow& window, int pixelX, int pixelY) {
    // mapPixelToCoords 会把像素坐标按 view 的缩放与偏移换算回逻辑坐标，
    // 全屏下的黑边偏移也一并处理掉了
    return window.mapPixelToCoords(sf::Vector2i(pixelX, pixelY), gameView(window.getSize()));
}
