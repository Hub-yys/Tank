cmake_minimum_required(VERSION 3.28) # 版本
project(Tank) #项目名

set(CMAKE_CXX_STANDARD 17) # 或你需要的 C++ 标准
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 设置 SFML_DIR 指向包含 SFMLConfig.cmake 的目录
set(SFML_DIR "D:/C++ Repository/SFML-2.6.1/lib/cmake/SFML")

# 查找 SFML
find_package(SFML REQUIRED COMPONENTS graphics window system audio)

# 添加你的可执行文件
add_executable(${PROJECT_NAME} main.cpp
        tank/Tank.cpp
        tank/Tank.h
        bullet/Bullet.cpp
        bullet/Bullet.h
        enemyTank/EnemyTank.h
        enemyTank/EnemyTank.cpp
        explosion/Explosion.cpp
        explosion/Explosion.h
        enemyTank/NormalTank.cpp
        enemyTank/NormalTank.h
        enemyTank/EliteTank.cpp
        enemyTank/SuperTank.cpp
        enemyTank/EliteTank.h
        common/GameConfig.h
        common/GamePaths.cpp
        common/GamePaths.h
        map/Map.cpp
        map/Map.h
        map/MapFile.cpp
        prop/Prop.cpp
        map/MapFile.h
        ui/Menu.cpp
        ui/Menu.h
        ui/GameOver.cpp
        ui/GameOver.h
        ui/Sidebar.cpp
        ui/Sidebar.h
        ui/Toast.cpp
        ui/Toast.h
        ui/MapEditor.cpp
        ui/MapEditor.h
        ui/MapSelect.cpp
        ui/MapSelect.h
        ui/TextTexture.cpp
        ui/TextTexture.h
        ui/Victory.cpp
        ui/Victory.h
        ui/LevelDesign.cpp
        ui/LevelDesign.h
        ui/SettingsScreen.cpp
        ui/SettingsScreen.h
        ui/HelpScreen.cpp
        ui/HelpScreen.h
        ui/Shop.cpp
        ui/Shop.h
        ui/ViewUtil.cpp
        ui/ViewUtil.h
        level/Level.cpp
        level/Level.h
        setting/Settings.cpp
        setting/Settings.h
        audio/Audio.cpp
        audio/Audio.h
        save/SaveGame.cpp
        save/SaveGame.h
        ui/LoadGame.cpp
        ui/LoadGame.h
) # 将 main.cpp 替换为你的源文件

# 链接 SFML 库，例如 SFML::Graphics 会自动包含 window 和 system 库
# gdiplus：菜单中文文字用 Windows GDI+ 渲染（SFML 渲染中文字形有缺陷，
# 无论 2.6 还是 3.1 在本机都显示方块，GDI+ 是可靠方案）
target_link_libraries(${PROJECT_NAME} PRIVATE sfml-graphics sfml-window sfml-system sfml-audio gdiplus)

# 把项目根目录加入头文件搜索路径，使各子目录里的 #include "common/xxx.h" 都能找到
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR})

# 复制 SFML 的 .dll 文件到可执行文件输出目录
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "D:/C++ Repository/SFML-2.6.1/bin"
        $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "Copying SFML DLLs to output directory"
)

# 复制 GCC 运行时 DLL（SFML 2.6.1 是 GCC 13.1 构建的，需要配套的
# libstdc++ 导出符号；CLion 2026.2.1 自带 GCC 15.2 运行时满足要求）
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "D:/CLion 2026.2.1/bin/mingw/bin/libstdc++-6.dll"
        "D:/CLion 2026.2.1/bin/mingw/bin/libgcc_s_seh-1.dll"
        "D:/CLion 2026.2.1/bin/mingw/bin/libwinpthread-1.dll"
        $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "Copying GCC runtime DLLs to output directory"
)
