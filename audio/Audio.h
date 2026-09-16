#ifndef TANK_AUDIO_H
#define TANK_AUDIO_H

#include <SFML/Audio.hpp>
#include <memory>
#include <vector>

/**
 * 功能: 游戏音效播放器。所有音效都是启动时**用代码合成波形**得到的，
 *       仓库里不需要放任何 .wav / .ogg 素材文件，也不依赖外部下载。
 *
 *       音量语义是"全局总音量"：setVolume() 改的是 SFML 的全局音量
 *       （sf::Listener::setGlobalVolume），每个音效自身音量在设计时就定好，
 *       实际响度 = 全局音量 × 该音效音量。所以音量滑块拉到底就是全静音。
 *
 *       没有可用音频设备时（合成/加载失败）整体降级为静音，
 *       play() 直接返回，绝对不会影响游戏本身运行。
 * 作者: yys
 */
class Audio {

public:
    // 音效种类
    enum Sfx {
        Shoot = 0,   // 玩家开炮
        EnemyShoot,  // 敌方开炮（音调更低，和玩家能听出区别）
        HitWall,     // 子弹命中（打中地形，或打中坦克但没打死）
        Explode,     // 坦克被击毁 / 玩家阵亡
        Click,       // 菜单项、按钮点击
        SFX_COUNT
    };

    /**
     * 功能: 取全局唯一实例（首次调用时合成全部音效）
     * 参数: 无
     * 返回: Audio& 单例引用
     * 作者: yys
    **/
    static Audio& instance();

    /**
     * 功能: 设置全局音量
     * 参数: volume 0~100（超出范围自动夹紧）
     * 返回: void
     * 作者: yys
    **/
    void setVolume(float volume);

    /**
     * 功能: 当前全局音量
     * 参数: 无
     * 返回: float 0~100
     * 作者: yys
    **/
    float volume() const { return currentVolume; }

    /**
     * 功能: 播放一个音效（同一个音效可叠加发声；音频不可用时静默忽略）
     * 参数: sfx 音效种类
     * 返回: void
     * 作者: yys
    **/
    void play(Sfx sfx);

    /**
     * 功能: 音频设备是否可用（合成失败时为 false，此时 play 全部无效）
     * 参数: 无
     * 返回: bool true=可发声
     * 作者: yys
    **/
    bool available() const { return deviceOk; }

private:
    Audio();
    ~Audio() = default;
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // 声池大小 = 同一瞬间最多能叠加几个音效。
    // 战场上一帧可能同时有开炮 + 命中 + 爆炸，16 个足够且不会互相打断
    static constexpr size_t POOL_SIZE = 16;

    sf::SoundBuffer buffers[SFX_COUNT];            // 五种音效的波形缓冲
    std::vector<std::unique_ptr<sf::Sound>> pool;  // 声池（复用以避免频繁构造）
    float currentVolume = 70.f;                    // 全局音量
    bool deviceOk = false;                         // 音频设备是否可用

    /**
     * 功能: 合成全部音效波形并建立声池（构造函数里调用一次）
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void buildEffects();
};

#endif //TANK_AUDIO_H
