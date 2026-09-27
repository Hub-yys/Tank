#ifndef TANK_GAMEPATHS_H
#define TANK_GAMEPATHS_H

#include <string>

/**
 * 功能: 运行期资源根目录的解析 —— 让同一份代码在"开发态"和"安装态"都能找到资源。
 *
 *       开发时 exe 在 <项目>/cmake-build-debug/bin/，资源在 <项目>/；
 *       打包安装后，exe 与资源（img/ audio/ map/ level/）在同一个目录里。
 *       以前代码里写死了 "D:/CLionProject/Tank/…"，换台机器就全线加载失败，
 *       这里改成"哪个目录下有 img/ 就用哪个"，并把工作目录一并切过去。
 *
 *       探测顺序（第一个含 img/ 的目录胜出）：
 *         ① exe 所在目录              → 安装版 / 绿色解压版
 *         ② exe 的上一级              → exe 单独放在 bin/ 子目录里的布局
 *         ③ 再上一级                  → CLion 开发态 <项目>/cmake-build-debug/bin/
 * 作者: yys
 **/
namespace GamePaths {

    /**
     * 功能: 资源根目录（带结尾 '/'）。三个候选都不含 img/ 时退回 exe 所在目录
     * 参数: 无
     * 返回: std::string 形如 "C:/Program Files/Tank/"
     * 作者: yys
    **/
    const std::string& root();

    /**
     * 功能: 把资源相对路径补成绝对路径（本来就是绝对路径的原样返回）
     * 参数: relativePath 形如 "img/enemy/e1_0_0.png"
     * 返回: std::string 可直接交给 SFML / ifstream
     * 作者: yys
    **/
    std::string resolve(const std::string& relativePath);

    /**
     * 功能: 把当前工作目录切到资源根目录 —— 代码里的相对路径（"map/"、"saves/"）随之落在根目录
     * 参数: 无
     * 返回: void
     * 作者: yys
    **/
    void setWorkingDirectory();

}

#endif //TANK_GAMEPATHS_H
