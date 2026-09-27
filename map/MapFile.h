#ifndef TANK_MAPFILE_H
#define TANK_MAPFILE_H

#include <string>
#include <utility>
#include <vector>

/**
 * 功能: 地图文件的读写与校验（地图编辑功能用）。
 *
 *       文件格式：纯文本，13 行 × 19 列（= GameConfig::MAP_ROWS × MAP_COLS），
 *       每行 19 个字符（多余的字符忽略）：
 *         '.' 空地    'W' 砖墙    'S' 石头    'G' 草地
 *         'R' 河流    'I' 冰面    'C' 基地老巢
 *         'P' 玩家出生点（固定写在基地左侧 2 格，保存时自动生成）
 *         'E' 敌方出生点（第 0 行整行是敌方出生行，保存时自动清空）
 *
 *       保存规则（对应需求）：
 *         1) 必须命名，且不能与已有地图重名（不做覆盖）
 *         2) 第 0 行是敌方坦克出生行 —— 画了东西也会被清空
 *         3) 最后一行是玩家出生地和基地老巢 —— 基地必须存在且只能有一个，
 *            玩家出生点固定落在基地左侧 2 格，该格画了东西也会被清掉
 * 作者: yys
 */
namespace MapFile {

    // 保存结果：ok=是否成功；message=提示文字；path=成功时写出的文件路径
    struct SaveResult {
        bool ok = false;
        std::string message;
        std::string path;
    };

    /**
     * 功能: 地图目录。项目根目录下的 map/ 存在时优先用它（CLion 运行时
     *       工作目录是构建目录，用相对路径会存到别处），否则退回 "map/"
     * 参数: 无
     * 返回: std::string 以 '/' 结尾的目录路径
     * 作者: yys
    **/
    std::string directory();

    /**
     * 功能: 生成一张空白地图（ROWS 行 × COLS 列，当前 13 × 19，全部为 '.'）
     * 参数: 无
     * 返回: std::vector<std::string> 地图文本行
     * 作者: yys
    **/
    std::vector<std::string> emptyLayout();

    /**
     * 功能: 规范化地图：第 0 行清空；最后一行按基地位置写入玩家出生点 'P'。
     *       （基地不存在时也能安全调用，只是不写 'P'）
     * 参数: rows 地图文本行
     * 返回: std::vector<std::string> 规范化后的地图文本行
     * 作者: yys
    **/
    std::vector<std::string> normalize(const std::vector<std::string>& rows);

    /**
     * 功能: 校验地图能否保存（不写文件）：地图名非空/不含非法字符/不重名，
     *       基地存在、只有一个、位于最后一行，且左侧留得下 2 格给玩家
     * 参数: rows 地图文本行; name 地图名
     * 返回: SaveResult ok=false 时 message 是失败原因
     * 作者: yys
    **/
    SaveResult validate(const std::vector<std::string>& rows, const std::string& name,
                        bool allowOverwrite = false);

    /**
     * 功能: 保存地图：先 validate，再 normalize，最后写到 map/<name>.txt
     * 参数: rows 地图文本行; name 地图名
     * 返回: SaveResult ok=true 时 message 为成功提示、path 为文件路径
     * 作者: yys
    **/
    SaveResult save(const std::vector<std::string>& rows, const std::string& name,
                    bool allowOverwrite = false);

    /**
     * 功能: 把地图名规范化（去掉首尾空白），供调用方比较「改的是不是同一张图」
     * 参数: raw 原始输入
     * 返回: std::string 去掉首尾空白后的名字
     * 作者: yys
    **/
    std::string trimName(const std::string& raw);

    /**
     * 功能: 列出地图目录下所有 .txt（按地图名排序）
     * 参数: 无
     * 返回: std::vector<std::pair<std::string,std::string>> 每项为 (地图名, 完整路径)
     * 作者: yys
    **/
    std::vector<std::pair<std::string, std::string>> list();

    /**
     * 功能: 读取地图文件
     * 参数: path 文件路径; outRows 输出地图文本行（补齐到 10×15）
     * 返回: bool true=读取成功；false=打不开或内容非法（行数太少）
     * 作者: yys
    **/
    bool load(const std::string& path, std::vector<std::string>& outRows);

    /**
     * 功能: 地图名是否已存在（map/<name>.txt）
     * 参数: name 地图名
     * 返回: bool true=已存在（新建时不能再用这个名字；修改自己的图时允许覆盖）
     * 作者: yys
    **/
    bool exists(const std::string& name);

}

#endif //TANK_MAPFILE_H
