#ifndef TANK_LEVEL_H
#define TANK_LEVEL_H

#include <string>
#include <vector>

/**
 * 功能: 关卡系统：把"一局游戏"拆成 7 个前后衔接的关卡。
 *
 *       每一关由两部分信息决定：
 *         1) 用哪张地图 —— 玩家在「关卡设计」界面里挑，存到 map/levels.cfg
 *         2) 难度参数   —— 内置在本文件（defaults()），按关卡序号递增
 *
 *       levels.cfg 每行一个地图名（不含 .txt），共 COUNT 行。
 *       文件缺失 / 行数不足 / 指定的地图文件不存在时，逐项回退到内置默认值，
 *       所以删掉这个文件游戏也能照常跑。
 * 作者: yys
 */
namespace Level {

    // 关卡总数（需求：一共 7 关）
    static constexpr int COUNT = 7;

    // 一关的全部设定
    struct Params {
        int index = 1;               // 关卡序号（1 ~ COUNT）
        std::string mapName;         // 使用的地图名（对应 map/<mapName>.txt）

        int enemyTotal = 6;          // 本关敌方坦克总数（打光即过关）
        int enemyMaxAlive = 2;       // 场上同时存在的数量上限
        int enemyInitial = 2;        // 开局就出生的数量
        int enemyHealth = 1;         // 敌方坦克生命值（玩家每发子弹扣 1）
        float enemySpeed = 300.f;    // 敌方坦克移动速度（像素/秒）
        float enemyShootMin = 2.8f;  // 敌方射击间隔下限（秒）
        float enemyShootMax = 4.8f;  // 敌方射击间隔上限（秒）
        float spawnSlow = 6.f;       // 场上敌人够多时的补兵间隔（秒）
        float spawnFast = 3.5f;      // 场上敌人偏少时的补兵间隔（秒）
    };

    /**
     * 功能: 7 关的内置默认设定（含默认地图名 level1 ~ level7，难度逐关递增）
     * 参数: 无
     * 返回: std::vector<Params> 长度恒为 COUNT
     * 作者: yys
    **/
    std::vector<Params> defaults();

    /**
     * 功能: 读取关卡配置：以 defaults() 为底，用 map/levels.cfg 里的地图名覆盖。
     *       某行缺失、地图文件不存在时该关保留默认地图。返回结果里每关的
     *       mapName 一定对应一张真实存在的地图（除非 map/ 里一张都没有）
     * 参数: 无
     * 返回: std::vector<Params> 长度恒为 COUNT
     * 作者: yys
    **/
    std::vector<Params> load();

    /**
     * 功能: 保存关卡配置：把每关的地图名按行写进 map/levels.cfg
     * 参数: levels 关卡设定（只取 mapName 写盘）
     * 返回: bool true=写盘成功
     * 作者: yys
    **/
    bool save(const std::vector<Params>& levels);

    /**
     * 功能: 可用地图名列表（map/ 目录下所有 .txt，按名字排序）
     * 参数: 无
     * 返回: std::vector<std::string> 地图名（不含扩展名）
     * 作者: yys
    **/
    std::vector<std::string> availableMaps();

    /**
     * 功能: 地图文件是否存在（map/<name>.txt）
     * 参数: name 地图名
     * 返回: bool true=存在
     * 作者: yys
    **/
    bool mapExists(const std::string& name);

} // namespace Level

#endif //TANK_LEVEL_H
