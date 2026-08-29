cmake_minimum_required(VERSION 3.28) # 版本
project(Tank) #项目名

set(CMAKE_CXX_STANDARD 17) # 或你需要的 C++ 标准
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 设置 SFML_DIR 指向包含 SFMLConfig.cmake 的目录
set(SFML_DIR "D:/C++ Repository/SFML-2.6.1/lib/cmake/SFML")

# 查找 SFML
find_package(SFML REQUIRED COMPONENTS graphics window system)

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
        common/GameConfig.h
) # 将 main.cpp 替换为你的源文件

# 链接 SFML 库，例如 SFML::Graphics 会自动包含 window 和 system 库
target_link_libraries(${PROJECT_NAME} PRIVATE sfml-graphics sfml-window sfml-system)

# 把项目根目录加入头文件搜索路径，使各子目录里的 #include "common/xxx.h" 都能找到
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR})

# 复制 SFML 的 .dll 文件到可执行文件输出目录
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "D:/C++ Repository/SFML-2.6.1/bin"
        $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "Copying SFML DLLs to output directory"
)
