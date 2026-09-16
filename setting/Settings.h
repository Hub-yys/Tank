#ifndef TANK_SETTINGS_H
#define TANK_SETTINGS_H

#include <string>

/**
 * 功能: 游戏设置（显示模式 + 音量），持久化到项目根目录的 settings.cfg。
 *       文件不存在 / 内容损坏 / 数值越界时一律回退到内置默认值，
 *       不会因为设置文件出问题导致游戏起不来。
 *
 *       文件格式是简单的 key=value 纯文本，方便手改也方便以后加项：
 *         fullscreen=0      显示模式（0=窗口 1=全屏）
 *         volume=70         音量 0~100
 * 作者: yys
 */
struct Settings {

    bool fullscreen = false; // true=全屏，false=窗口
    float volume = 70.f;     // 音量 0~100

    /**
     * 功能: 读取设置（文件缺失或读不出来时返回默认值）
     * 参数: 无
     * 返回: Settings 设置内容
     * 作者: yys
    **/
    static Settings load();

    /**
     * 功能: 写设置到 settings.cfg
     * 参数: s 要保存的设置
     * 返回: bool true=写入成功
     * 作者: yys
    **/
    static bool save(const Settings& s);

    /**
     * 功能: 设置文件完整路径。项目根目录存在时用绝对路径
     *       （CLion 运行时的工作目录是构建目录，用相对路径会写错地方）
     * 参数: 无
     * 返回: std::string 以 '/' 结尾的目录 + "settings.cfg"
     * 作者: yys
    **/
    static std::string file();
};

#endif //TANK_SETTINGS_H
