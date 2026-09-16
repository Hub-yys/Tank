#ifndef TANK_SAVEGAME_H
#define TANK_SAVEGAME_H

#include <string>
#include <vector>

/**
 * 功能: 存档系统：把"当前关卡 + 存档时刻"写成一条存档，供「加载游戏」读取。
 *
 *       按需求，一条存档只记两样东西：
 *         1) 当前打到第几关（level）
 *         2) 存档的时刻（time）—— 因为每次保存都会新建一条，
 *            同一关可能有好几条存档，要靠时间区分
 *
 *       存档文件放在项目根下的 saves/ 目录（注意是复数 —— 复数那个放存档，
 *       save/ 是放 SaveGame.cpp 的源码目录，两者分开免得混在一起），
 *       **每次保存新建一个文件、不覆盖旧的**，文件名里带时间戳，
 *       所以按文件名排序就是按时间排序：
 *         saves/save_20260916_173245_lv3.txt
 *       文件内容（key=value，方便手改也方便以后加字段）：
 *         # 坦克大战存档
 *         level=3
 *         time=2026-09-16 17:32
 *
 *       任何一条存档读坏（关卡号越界、文件损坏）都会被 list() 跳过，
 *       不会让「加载游戏」界面崩掉。
 * 作者: yys
 */
namespace SaveGame {

    // 一条存档
    struct Slot {
        int levelIndex = 1;    // 存档时所在的关卡（1 ~ Level::COUNT）
        std::string timeText;  // 存档时刻，形如 "2026-09-16 17:32"
        std::string path;      // 存档文件完整路径（删除 / 定位用）
    };

    /**
     * 功能: 存档目录（项目根下的 save/，以 '/' 结尾）
     * 参数: 无
     * 返回: std::string 目录路径
     * 作者: yys
    **/
    std::string directory();

    /**
     * 功能: 新建一条存档：把当前关卡与当前时刻写成一个新文件。
     *       同一秒内连存两次时自动加序号后缀，不会覆盖
     * 参数: levelIndex 当前关卡序号（1 ~ Level::COUNT）
     * 返回: bool true=写入成功
     * 作者: yys
    **/
    bool save(int levelIndex);

    /**
     * 功能: 列出全部存档，按时间从新到旧排序。
     *       目录不存在 / 空 / 个别文件坏掉都只是少几条，不报错
     * 参数: 无
     * 返回: std::vector<Slot> 存档列表（可能为空）
     * 作者: yys
    **/
    std::vector<Slot> list();

    /**
     * 功能: 删除一条存档
     * 参数: slot 要删除的存档
     * 返回: bool true=删除成功
     * 作者: yys
    **/
    bool erase(const Slot& slot);

} // namespace SaveGame

#endif //TANK_SAVEGAME_H
