#include "Audio.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

    constexpr unsigned SAMPLE_RATE = 44100;      // 采样率
    constexpr float PI2 = 6.28318530718f;        // 2π
    constexpr float SAMPLE_DT = 1.f / SAMPLE_RATE;

    /**
     * 功能: 固定种子的白噪声源。用固定种子是为了每次启动音色完全一致，
     *       调音效时听到的和上一次一样，便于对比。
     * 作者: yys
    **/
    class Noise {
    public:
        float next() {
            seed = seed * 1664525u + 1013904223u; // 线性同余
            return static_cast<float>((seed >> 9) & 0x7FFFu) / 16384.f - 1.f; // [-1, 1)
        }

    private:
        unsigned seed = 0x9E3779B9u;
    };

    // 浮点样本 → 16 位整数（带限幅，避免溢出爆音）
    sf::Int16 toSample(float v) {
        if (v > 1.f) v = 1.f;
        else if (v < -1.f) v = -1.f;
        return static_cast<sf::Int16>(v * 32000.f);
    }

    /**
     * 功能: 音量包络：attack 秒内线性升到 1（避免起音瞬间的直流冲击声），
     *       之后按 exp(-decay·t) 指数衰减
     * 参数: t 当前时间（秒）; attack 起音时长（秒）; decay 衰减系数
     * 返回: float 0~1 的包络值
     * 作者: yys
    **/
    float envelope(float t, float attack, float decay) {
        const float rise = (attack > 0.f && t < attack) ? (t / attack) : 1.f;
        return rise * std::exp(-decay * t);
    }

    /**
     * 功能: 频率扫描振荡器（相位累加式）
     * 参数: phase 相位累加器（引用，逐样本推进）; freq 当前频率;
     *       wave 波形（0=正弦 1=锯齿 2=方波）; dt 采样间隔
     * 返回: float -1~1 的波形值
     * 作者: yys
    **/
    float osc(float& phase, float freq, int wave, float dt) {
        phase += PI2 * freq * dt;
        if (phase > PI2) phase -= PI2;
        const float u = phase / PI2; // 归一化到 0~1
        switch (wave) {
            case 1: return 2.f * u - 1.f;             // 锯齿波
            case 2: return u < 0.5f ? 1.f : -1.f;     // 方波
            default: return std::sin(phase);          // 正弦波
        }
    }

    /**
     * 功能: 合成"开炮"类音效：频率从 startFreq 指数扫到 endFreq，
     *       再叠一点白噪声做发射瞬间的"啪"声
     * 参数: startFreq/endFreq 起止频率; seconds 时长;
     *       decay 衰减系数; noiseAmount 噪声混入量; gain 总体增益; wave 波形
     * 返回: std::vector<sf::Int16> 单声道样本
     * 作者: yys
    **/
    std::vector<sf::Int16> makeLaser(float startFreq, float endFreq, float seconds,
                                     float decay, float noiseAmount, float gain, int wave) {
        const size_t count = static_cast<size_t>(seconds * static_cast<float>(SAMPLE_RATE));
        std::vector<sf::Int16> out(count);
        Noise noise;
        float phase = 0.f;
        for (size_t i = 0; i < count; ++i) {
            const float t = static_cast<float>(i) * SAMPLE_DT;
            const float p = t / seconds;
            // 频率按指数下滑：听感上比线性下滑更自然（像真实的泄气/火花声）
            const float freq = startFreq * std::pow(endFreq / startFreq, p);
            float s = osc(phase, freq, wave, SAMPLE_DT);
            if (noiseAmount > 0.f) s += noiseAmount * noise.next();
            out[i] = toSample(s * gain * envelope(t, 0.0015f, decay));
        }
        return out;
    }

    /**
     * 功能: 合成白噪声爆音：噪声经一阶低通滤波（cutoff 越小越闷），
     *       适合做"命中""爆炸"这类没有明确音高的声音
     * 参数: seconds 时长; decay 衰减系数; cutoff 低通截止频率;
     *       noiseAmount 噪声量; gain 总体增益
     * 返回: std::vector<sf::Int16> 单声道样本
     * 作者: yys
    **/
    std::vector<sf::Int16> makeNoiseBurst(float seconds, float decay, float cutoff,
                                          float noiseAmount, float gain) {
        const size_t count = static_cast<size_t>(seconds * static_cast<float>(SAMPLE_RATE));
        std::vector<sf::Int16> out(count);
        Noise noise;
        float lp = 0.f;
        const float alpha = std::min(1.f, PI2 * cutoff * SAMPLE_DT);
        for (size_t i = 0; i < count; ++i) {
            const float t = static_cast<float>(i) * SAMPLE_DT;
            lp += alpha * (noise.next() - lp); // 一阶低通
            out[i] = toSample(lp * noiseAmount * gain * envelope(t, 0.002f, decay));
        }
        return out;
    }

    /**
     * 功能: 合成爆炸声 = 低通噪声（"碎裂"）+ 频率下坠的低频正弦（"轰"）。
     *       两者叠加比单纯噪声更像坦克被炸毁
     * 参数: 无
     * 返回: std::vector<sf::Int16> 单声道样本
     * 作者: yys
    **/
    std::vector<sf::Int16> makeExplosion() {
        constexpr float SECONDS = 0.55f;
        const size_t count = static_cast<size_t>(SECONDS * static_cast<float>(SAMPLE_RATE));
        std::vector<sf::Int16> out(count);
        Noise noise;
        float lp = 0.f;
        float phase = 0.f;
        const float alpha = std::min(1.f, PI2 * 900.f * SAMPLE_DT); // 低通到约 900Hz
        for (size_t i = 0; i < count; ++i) {
            const float t = static_cast<float>(i) * SAMPLE_DT;
            lp += alpha * (noise.next() - lp);

            // 低频冲击：频率从 90Hz 下坠到 30Hz，衰减比噪声慢一点（尾声有"余韵"）
            const float boomFreq = 30.f + 60.f * std::exp(-4.f * t);
            const float boom = osc(phase, boomFreq, 0, SAMPLE_DT) * std::exp(-8.f * t) * 0.55f;

            const float body = lp * 1.7f * std::exp(-5.5f * t); // 1.7 补偿低通造成的幅度损失
            const float rise = (t < 0.004f) ? (t / 0.004f) : 1.f; // 起音渐入，避免"咔"的一声
            out[i] = toSample((body * 0.8f + boom) * rise);
        }
        return out;
    }

} // namespace

Audio& Audio::instance() {
    static Audio inst; // C++11 起局部 static 初始化是线程安全的
    return inst;
}

Audio::Audio() {
    buildEffects();
}

void Audio::buildEffects() {
    // —— 五种音效的波形参数 ——
    // 设计意图：玩家开炮音高、音色明亮（锯齿）；敌方开炮低一档（正弦+噪声），
    //           两者同时响起时能分清是谁在打；命中短促；爆炸最长、最闷
    const std::vector<sf::Int16> samples[SFX_COUNT] = {
            makeLaser(900.f, 170.f, 0.13f, 26.f, 0.22f, 0.55f, 1),   // Shoot     玩家开炮
            makeLaser(420.f, 95.f, 0.15f, 20.f, 0.26f, 0.42f, 1),   // EnemyShoot 敌方开炮
            makeNoiseBurst(0.07f, 55.f, 2600.f, 1.f, 0.40f),        // HitWall   打中地形
            makeExplosion(),                                       // Explode   坦克爆炸
            makeLaser(1500.f, 900.f, 0.05f, 90.f, 0.f, 0.35f, 2),   // Click     菜单点击
    };

    bool ok = true;
    for (int i = 0; i < SFX_COUNT; ++i) {
        const std::vector<sf::Int16>& s = samples[i];
        if (s.empty() ||
            !buffers[i].loadFromSamples(s.data(), static_cast<sf::Uint64>(s.size()), 1, SAMPLE_RATE)) {
            ok = false;
            break;
        }
    }

    // 合成/加载失败（例如没有可用音频设备）→ 整体静音降级，游戏照常跑
    deviceOk = ok;
    if (!deviceOk) return;

    pool.reserve(POOL_SIZE);
    for (size_t i = 0; i < POOL_SIZE; ++i) {
        pool.emplace_back(std::make_unique<sf::Sound>());
    }
    setVolume(currentVolume);
}

void Audio::setVolume(float volume) {
    currentVolume = std::clamp(volume, 0.f, 100.f);
    if (deviceOk) {
        sf::Listener::setGlobalVolume(currentVolume);
    }
}

void Audio::play(Sfx sfx) {
    if (!deviceOk) return;                                 // 没有音频设备
    if (sfx < 0 || sfx >= SFX_COUNT) return;
    if (currentVolume <= 0.f) return;                      // 静音时省下混音开销

    // 从声池里挑一个已经播完的来用（同一个音效可以叠加，比如两辆坦克同时开炮）
    for (auto& sound : pool) {
        if (sound->getStatus() == sf::Sound::Stopped) {
            sound->setBuffer(buffers[sfx]);
            sound->play();
            return;
        }
    }
    // 16 个槽位都在响：说明这一瞬间音效太密集，放弃本次播放。
    // （强行复用会掐断已有声音，听感上比"少响一个"更糟）
}
