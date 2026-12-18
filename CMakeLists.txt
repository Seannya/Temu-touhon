cmake_minimum_required(VERSION 3.14)
project(temu-touhon LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# raylib 5.0 的 CMakeLists 声明 cmake_minimum_required(VERSION 3.0)，
# 而 CMake 4.0+ 移除了对 3.5 以下版本兼容声明的支持；
# 这里只为子工程放宽策略版本下限，保证新版 CMake 也能正常配置。
if(CMAKE_VERSION VERSION_GREATER_EQUAL "4.0")
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
endif()

# 无 root 环境下，可能把 X11/GL 开发文件解压在 ~/.local/usr（见 README）；
# 若存在则自动加入搜索路径，避免每次配置都要手动传 CMAKE_PREFIX_PATH 等参数。
if(UNIX AND NOT APPLE AND EXISTS "$ENV{HOME}/.local/usr/include/X11/Xlib.h")
    list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local/usr")
    list(APPEND CMAKE_INCLUDE_PATH "$ENV{HOME}/.local/usr/include")
    list(APPEND CMAKE_LIBRARY_PATH "$ENV{HOME}/.local/usr/lib/x86_64-linux-gnu")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -I$ENV{HOME}/.local/usr/include")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -I$ENV{HOME}/.local/usr/include")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -L$ENV{HOME}/.local/usr/lib/x86_64-linux-gnu")
endif()

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        5.0
    GIT_SHALLOW    TRUE
)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(PLATFORM Desktop CACHE STRING "" FORCE)

FetchContent_MakeAvailable(raylib)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/game.cpp
    src/scene.cpp
    src/sceneMain.cpp
    src/sceneResult.cpp
    src/difficultyConfig.cpp
    src/play_scene.cpp
    src/player.cpp
    src/enemy.cpp
    src/boss.cpp
    src/bullet_pool.cpp
    src/hud.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE include)

target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

# 把资源复制到可执行文件旁边，保证从构建目录运行也能找到 res/
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/res"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/res"
    COMMENT "Copying resources to build directory"
)

if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE m pthread dl rt X11)
endif()