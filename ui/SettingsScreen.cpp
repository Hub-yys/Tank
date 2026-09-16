#include "SettingsScreen.h"

#include <algorithm>
#include <cmath>
#include <SFML/Window.hpp> // sf::Mouse

#include "audio/Audio.h"
#include "common/GameConfig.h"
#include "ui/TextTexture.h"
#include "ui/Toast.h"
#include "ui/ViewUtil.h"

namespace {

    const sf::Color TITLE_COLOR(232, 60, 50);
    const sf::Color SUBTITLE_COLOR(180, 180, 180);
    const sf::Color LABEL_COLOR(215, 215, 215);
    const sf::Color LABEL_ACTIVE(255, 215, 90);   // 光标所在行 / 当前选中项的金色
    const sf::Color HINT_COLOR(200, 200, 200);
    const sf::Color DIM_COLOR(130, 130, 130);

    // 分段按钮的四种状态配色
    const sf::Color BUTTON_BG_IDLE(34, 34, 34);
    const sf::Color BUTTON_BG_HOVER(58, 58, 58);
    const sf::Color BUTTON_BG_ACTIVE(255, 215, 90);
    const sf::Color BUTTON_TEXT_IDLE(190, 190, 190);
    const sf::Color BUTTON_TEXT_ACTIVE(24, 24, 24);

    const sf::Color TRACK_BG_COLOR(58, 58, 58);
    const sf::Color TRACK_FILL_COLOR(255, 215, 90);
    const sf::Color HANDLE_COLOR(255, 236, 150);
    const sf::Color HANDLE_IDLE_COLOR(205, 205, 205);

    constexpr float TITLE_Y = 110.f;
    constexpr float SUBTITLE_Y = 178.f;
    constexpr float HINT_Y = 258.f;

    constexpr const char* WINDOW_TITLE = "Tank";

    constexpr float VOLUME_STEP = 5.f;      // ←→ 每次调整的音量步长
    constexpr float PREVIEW_INTERVAL = 0.07f; // 拖动时两次试听音的最小间隔（秒）

} // namespace

// —————————————————————————————— 静态布局 ——————————————————————————————

sf::FloatRect SettingsScreen::windowButtonRect() {
    return sf::FloatRect(CONTENT_X, BUTTON_Y, BUTTON_W, BUTTON_H);
}

sf::FloatRect SettingsScreen::fullscreenButtonRect() {
    return sf::FloatRect(CONTENT_X + BUTTON_W + BUTTON_GAP, BUTTON_Y, BUTTON_W, BUTTON_H);
}

// 手柄中心能到达的左右极限：保证手柄本身不越出内容区
float SettingsScreen::trackLeftX() { return CONTENT_X + HANDLE_W / 2.f; }

float SettingsScreen::trackRightX() { return CONTENT_RIGHT - HANDLE_W / 2.f; }

sf::FloatRect SettingsScreen::trackHitRect() {
    return sf::FloatRect(trackLeftX() - HANDLE_W, TRACK_Y - TRACK_HIT_PAD,
                         (trackRightX() - trackLeftX()) + 2.f * HANDLE_W,
                         TRACK_HIT_PAD * 2.f);
}

float SettingsScreen::volumeToX(float v) {
    const float t = std::clamp(v, 0.f, 100.f) / 100.f;
    return trackLeftX() + (trackRightX() - trackLeftX()) * t;
}

float SettingsScreen::xToVolume(float x) {
    const float span = trackRightX() - trackLeftX();
    if (span <= 0.f) return 0.f;
    return std::clamp((x - trackLeftX()) / span * 100.f, 0.f, 100.f);
}

// —————————————————————————————— 构造 ——————————————————————————————

SettingsScreen::SettingsScreen() {
    settings = Settings::load();
    currentFullscreen = settings.fullscreen;
    volume = settings.volume;

    titleTexture = makeTextTexture("设置", 62, TITLE_COLOR);
    subtitleTexture = makeTextTexture("SETTINGS", 32, SUBTITLE_COLOR);
    hintTexture = makeTextTexture("下面两项改动立即生效，返回主菜单时自动保存", 32, HINT_COLOR);
    footerTexture = makeTextTexture(
            "↑↓ / W S 选择    ← → / A D 调整    鼠标点击 / 拖动    回车 / Esc 保存并返回",
            30, DIM_COLOR);

    displayLabelTexture = makeTextTexture("显示模式", 46, sf::Color::White);
    volumeLabelTexture = makeTextTexture("游戏音量", 46, sf::Color::White);
    // 按钮文字做成白色，绘制时按状态染色（省一半纹理，也不用为每个状态各存一张）
    windowButtonTexture = makeTextTexture("窗口", 50, sf::Color::White);
    fullscreenButtonTexture = makeTextTexture("全屏", 50, sf::Color::White);
    scaleMinTexture = makeTextTexture("0 静音", 26, sf::Color::White);
    scaleMaxTexture = makeTextTexture("100 最大", 26, sf::Color::White);

    refreshVolumeTexture();

    // —— 绘制件（尺寸参数化的部分每帧在 draw 里再设）——
    rowMark.setFillColor(sf::Color::Transparent);
    buttonFrame.setFillColor(sf::Color::Transparent);
    buttonFrame.setOutlineThickness(3.f);
    buttonFrame.setOutlineColor(sf::Color(255, 215, 90, 170));
    handle.setOutlineThickness(2.f);
    handle.setOutlineColor(sf::Color(90, 70, 20));
}

// —————————————————————————————— 状态变更 ——————————————————————————————

void SettingsScreen::refreshVolumeTexture() {
    const std::string text = std::to_string(static_cast<int>(std::lround(volume))) + "%";
    if (text == renderedVolumeText) return; // 没变就不重建（GDI+ 渲染不便宜）
    volumeValueTexture = makeTextTexture(text, 50, sf::Color::White);
    renderedVolumeText = text;
}

void SettingsScreen::setVolume(float v, bool preview) {
    const float clamped = std::clamp(v, 0.f, 100.f);
    const bool changed = (static_cast<int>(std::lround(clamped)) !=
                          static_cast<int>(std::lround(volume)));
    volume = clamped;
    Audio::instance().setVolume(volume); // 立即生效
    refreshVolumeTexture();

    // 试听：拖动时"嘟嘟"地响，能直接听出当前音量大小。
    // 必须节流 —— 不节流的话拖一下会瞬间占满 16 个声池槽位，后面的音效全被丢掉
    if (preview && changed && previewClock.getElapsedTime().asSeconds() > PREVIEW_INTERVAL) {
        previewClock.restart();
        Audio::instance().play(Audio::Click);
    }
}

bool SettingsScreen::setFullscreen(sf::RenderWindow& window, bool fullscreen) {
    if (fullscreen == currentFullscreen) return true; // 已经是这个模式，不必重建窗口

    if (fullscreen) {
        window.create(sf::VideoMode::getDesktopMode(), WINDOW_TITLE, sf::Style::Fullscreen);
    } else {
        window.create(sf::VideoMode(static_cast<unsigned int>(GameConfig::WINDOW_WIDTH),
                                    static_cast<unsigned int>(GameConfig::WINDOW_HEIGHT)),
                      WINDOW_TITLE, sf::Style::Default);
    }

    if (!window.isOpen()) return false; // 建窗失败：调用方会发现窗口已关，直接退出

    currentFullscreen = fullscreen;
    // 窗口是销毁重建的，view 被重置成了默认值；必须让缓存失效再重新适配
    ViewUtil::reset();
    ViewUtil::apply(window);
    return true;
}

// —————————————————————————————— 主循环 ——————————————————————————————

int SettingsScreen::run(sf::RenderWindow& window) {
    Audio::instance().setVolume(volume); // 把当前音量同步给音频系统

    Toast toast;
    sf::Clock clock;

    // 返回前统一写盘。写失败就留在界面上让玩家看到原因，而不是假装成功
    auto tryLeave = [&]() -> bool {
        Settings out;
        out.fullscreen = currentFullscreen;
        out.volume = volume;
        if (Settings::save(out)) return true;
        toast.show("保存失败：无法写入 " + Settings::file(), false);
        return false;
    };

    while (window.isOpen()) {
        ViewUtil::apply(window); // 全屏切换 / 拖拽窗口后重新适配逻辑坐标
        toast.update(clock.restart().asSeconds());

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                tryLeave(); // 关窗口也顺手存一下，别把玩家刚调的设置丢了
                window.close();
                return -1;
            }

            // 提示框显示期间：任意键 / 点击先关掉提示
            if (toast.visible()) {
                if (event.type == sf::Event::KeyPressed || event.type == sf::Event::MouseButtonPressed) {
                    toast.dismiss();
                }
                continue;
            }

            if (event.type == sf::Event::KeyPressed) {
                switch (event.key.code) {
                    case sf::Keyboard::Escape:
                    case sf::Keyboard::Enter:
                    case sf::Keyboard::Space:
                        if (tryLeave()) return 0;
                        break;

                    case sf::Keyboard::Up:
                    case sf::Keyboard::W:
                        cursor = ROW_DISPLAY;
                        break;
                    case sf::Keyboard::Down:
                    case sf::Keyboard::S:
                        cursor = ROW_VOLUME;
                        break;

                    case sf::Keyboard::Left:
                    case sf::Keyboard::A:
                        if (cursor == ROW_DISPLAY) {
                            if (!setFullscreen(window, false) && !window.isOpen()) return -1;
                        } else {
                            setVolume(volume - VOLUME_STEP, true);
                        }
                        break;
                    case sf::Keyboard::Right:
                    case sf::Keyboard::D:
                        if (cursor == ROW_DISPLAY) {
                            if (!setFullscreen(window, true) && !window.isOpen()) return -1;
                        } else {
                            setVolume(volume + VOLUME_STEP, true);
                        }
                        break;

                    default:
                        break;
                }
            }

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f m = ViewUtil::mousePosition(window);

                if (windowButtonRect().contains(m.x, m.y)) {
                    cursor = ROW_DISPLAY;
                    Audio::instance().play(Audio::Click);
                    if (!setFullscreen(window, false) && !window.isOpen()) return -1;
                } else if (fullscreenButtonRect().contains(m.x, m.y)) {
                    cursor = ROW_DISPLAY;
                    Audio::instance().play(Audio::Click);
                    if (!setFullscreen(window, true) && !window.isOpen()) return -1;
                } else if (trackHitRect().contains(m.x, m.y)) {
                    cursor = ROW_VOLUME;
                    dragging = true; // 按下即开始拖动，松手才停
                    setVolume(xToVolume(m.x), true);
                }
            }

            if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
                dragging = false;
            }
        }

        // 拖动跟随放在事件循环外：鼠标移动很快时会丢 MouseMoved 事件，
        // 每帧直接读按键状态才不会"手感发涩"
        if (dragging) {
            if (sf::Mouse::isButtonPressed(sf::Mouse::Left)) {
                setVolume(xToVolume(ViewUtil::mousePosition(window).x), true);
            } else {
                dragging = false;
            }
        }

        window.clear(sf::Color(10, 10, 10));
        draw(window);
        toast.draw(window);
        window.display();
    }
    return -1; // 窗口被关闭
}

// —————————————————————————————— 绘制 ——————————————————————————————

void SettingsScreen::drawText(sf::RenderWindow& window, const sf::Texture& tex,
                              float cx, float cy, const sf::Color& color) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true); // resetRect=true：换纹理必须重置，否则沿用上一张的宽高
    sprite.setColor(color);
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x) / 2.f,
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(cx, cy));
    window.draw(sprite);
}

void SettingsScreen::drawTextLeft(sf::RenderWindow& window, const sf::Texture& tex,
                                  float leftX, float cy, const sf::Color& color) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setColor(color);
    sprite.setOrigin(sf::Vector2f(0.f, static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(leftX, cy));
    window.draw(sprite);
}

void SettingsScreen::drawTextRight(sf::RenderWindow& window, const sf::Texture& tex,
                                   float rightX, float cy, const sf::Color& color) {
    if (tex.getSize().x == 0 || tex.getSize().y == 0) return;
    sprite.setTexture(tex, true);
    sprite.setColor(color);
    sprite.setOrigin(sf::Vector2f(static_cast<float>(tex.getSize().x),
                                  static_cast<float>(tex.getSize().y) / 2.f));
    sprite.setPosition(sf::Vector2f(rightX, cy));
    window.draw(sprite);
}

void SettingsScreen::draw(sf::RenderWindow& window) {
    const float cx = GameConfig::WINDOW_WIDTH / 2.f;
    const sf::Vector2f mouse = ViewUtil::mousePosition(window);

    drawText(window, titleTexture, cx, TITLE_Y);
    drawText(window, subtitleTexture, cx, SUBTITLE_Y);
    drawText(window, hintTexture, cx, HINT_Y);

    // ———————— 第一行：显示模式 ————————
    const bool onDisplayRow = (cursor == ROW_DISPLAY);
    rowMark.setSize(sf::Vector2f(9.f, 56.f));
    rowMark.setPosition(CONTENT_X - 40.f, DISPLAY_LABEL_Y - 28.f);
    rowMark.setFillColor(onDisplayRow ? LABEL_ACTIVE : sf::Color::Transparent);
    window.draw(rowMark);
    drawTextLeft(window, displayLabelTexture, CONTENT_X, DISPLAY_LABEL_Y,
                 onDisplayRow ? LABEL_ACTIVE : LABEL_COLOR);

    // 分段控件：当前生效的那一段是金色实心 —— 一眼就能看出现在处于哪个模式
    const auto drawSegment = [&](const sf::FloatRect& r, const sf::Texture& tex, bool active) {
        const bool hover = r.contains(mouse.x, mouse.y);
        buttonBg.setSize(sf::Vector2f(r.width, r.height));
        buttonBg.setPosition(r.left, r.top);
        buttonBg.setFillColor(active ? BUTTON_BG_ACTIVE : (hover ? BUTTON_BG_HOVER : BUTTON_BG_IDLE));
        window.draw(buttonBg);

        if (hover && !active) { // 未选中项悬停时描个金边，提示"这里可以点"
            buttonFrame.setSize(sf::Vector2f(r.width, r.height));
            buttonFrame.setPosition(r.left, r.top);
            window.draw(buttonFrame);
        }
        drawText(window, tex, r.left + r.width / 2.f, r.top + r.height / 2.f,
                 active ? BUTTON_TEXT_ACTIVE : BUTTON_TEXT_IDLE);
    };
    drawSegment(windowButtonRect(), windowButtonTexture, !currentFullscreen);
    drawSegment(fullscreenButtonRect(), fullscreenButtonTexture, currentFullscreen);

    // ———————— 第二行：游戏音量 ————————
    const bool onVolumeRow = (cursor == ROW_VOLUME);
    rowMark.setPosition(CONTENT_X - 40.f, VOLUME_LABEL_Y - 28.f);
    rowMark.setFillColor(onVolumeRow ? LABEL_ACTIVE : sf::Color::Transparent);
    window.draw(rowMark);
    drawTextLeft(window, volumeLabelTexture, CONTENT_X, VOLUME_LABEL_Y,
                 onVolumeRow ? LABEL_ACTIVE : LABEL_COLOR);
    drawTextRight(window, volumeValueTexture, CONTENT_RIGHT, VOLUME_LABEL_Y, LABEL_ACTIVE);

    const float left = trackLeftX();
    const float right = trackRightX();
    const float handleX = volumeToX(volume);

    trackBg.setSize(sf::Vector2f(right - left, TRACK_H));
    trackBg.setPosition(left, TRACK_Y - TRACK_H / 2.f);
    trackBg.setFillColor(TRACK_BG_COLOR);
    window.draw(trackBg);

    // 已选中部分（左段）画成金色，和右侧灰色轨道形成对比
    trackFill.setSize(sf::Vector2f(std::max(0.f, handleX - left), TRACK_H));
    trackFill.setPosition(left, TRACK_Y - TRACK_H / 2.f);
    trackFill.setFillColor(TRACK_FILL_COLOR);
    window.draw(trackFill);

    handle.setSize(sf::Vector2f(HANDLE_W, HANDLE_H));
    handle.setPosition(handleX - HANDLE_W / 2.f, TRACK_Y - HANDLE_H / 2.f);
    handle.setFillColor((onVolumeRow || dragging) ? HANDLE_COLOR : HANDLE_IDLE_COLOR);
    window.draw(handle);

    drawTextLeft(window, scaleMinTexture, left, TRACK_Y + 52.f, DIM_COLOR);
    drawTextRight(window, scaleMaxTexture, right, TRACK_Y + 52.f, DIM_COLOR);

    drawText(window, footerTexture, cx, GameConfig::WINDOW_HEIGHT - 46.f);
}
