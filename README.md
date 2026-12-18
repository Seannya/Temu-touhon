# Temu-touhon

东方 Project 风格的弹幕射击游戏（C++17 + raylib 5.0），《程序设计综合实践》课程项目。

## 当前进度

- **基础任务 6/6 完成**：窗口与图片加载、方向键移动、空格/Z 射击、敌人定时弹幕、双向碰撞判定、胜负条件与结算界面。
- **进阶任务**：普通战斗（小怪 4 种独立攻击 + 贝塞尔曲线路径）→ 3 波 Nemuno → BOSS 战流程已打通；
  BOSS 现有 2 种弹幕（自机狙扇形 / 旋转环形），后续计划扩展为 3 套复杂弹幕 + 分阶段。
- **已完成体验项**：暂停菜单、4 档难度解锁（不同难度下小怪数量/开火间隔、Nemuno 数量/间隔、BOSS 血量/弹幕间隔均不同）、
  HUD 实时计分 / HiScore / 擦弹（Graze）/ 道具数、技能（X）、Power 五档弹型、F11 全屏、帧率显示。
- 尚未完成：BOSS 3 套复杂弹幕与分阶段、对象池与 1000+ 弹压力测试（120 FPS 验证）、音效、模块拆分等，
  详见 `docs/TODO.md`。

## 构建

依赖：CMake ≥ 3.14、支持 C++17 的编译器。raylib 5.0 由 CMake 的 `FetchContent` 在首次配置时自动下载（需联网）。

### Linux / WSL2

需要 X11/OpenGL 开发文件（raylib 桌面后端使用 GLFW）：

```bash
sudo apt install libx11-dev libxcursor-dev libxrandr-dev libxinerama-dev \
                 libxi-dev libxext-dev libxrender-dev libxfixes-dev libgl1-mesa-dev
```

没有 sudo 权限时，可以把上述包的 `.deb` 用 `apt-get download` 下载后 `dpkg -x` 解压到 `~/.local/usr`；
`CMakeLists.txt` 会自动探测该目录并加入搜索路径。

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/temu-touhon
```

> CMake 4.x 下已内置对 raylib 5.0 旧版 `cmake_minimum_required` 的兼容处理，无需额外参数。

### Windows（MSYS2 MinGW64）

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake
cmake -G "MinGW Makefiles" -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/temu-touhon.exe
```

## 操作

| 按键 | 功能 |
|---|---|
| 方向键 / WASD | 移动（斜向已归一化） |
| 空格 / Z | 射击（按住连射） |
| X | 技能：15 秒内射速 +50%，发动回复 1 命，冷却 60 秒 |
| Esc | 暂停菜单（Resume / Restart / Back to Difficulty / Quit Game） |
| 方向键 + Enter / Space / Z | 菜单选择与确认 |
| F11 | 全屏切换 |

## 玩法说明

- **难度**：Easy / Normal / Hard / Lunatic 四档。难度影响每波小怪数量与开火间隔、每波 Nemuno 数量与
  扇形弹间隔、BOSS 血量与弹幕间隔。
- **敌人**：
  - eternity 小怪：两波，沿贝塞尔曲线路径飞过；每只按生成顺序分配一种独立攻击（单发自机狙 /
    三路扇形 / 6 发环形 / 2 发随机弹），进入弹幕区后按自身冷却开火。
  - Nemuno：三波，从左上方随机位置飞入并落位，定时发射 5 发扇形减速弹；被击破后其弹幕残留 1.5 秒消失。
  - BOSS：所有小怪与 Nemuno 清空后入场，左右摆动并交替释放 5 向自机狙扇形弹与 18 向旋转环形弹。
- **道具与强化**：击破敌人概率掉落 P 点（小怪 40%、Nemuno 60%），拾取 +5 Power（上限 100）；
  每 10 点 Power 切换一档弹型（1~5 发散射）；受击 -20 Power。
- **计分**：击破小怪 +500、Nemuno +2000、BOSS +10000，拾取道具 +100，擦弹 +10（每发敌弹只计一次）；
  HiScore 记录本次运行内最高分。
- **胜负**：3 条命，被敌弹命中扣 1 命并获得 1.5 秒无敌闪烁；生命耗尽 → GAME OVER；
  击破 BOSS → GAME CLEAR，均进入结算界面（显示难度、用时、生命、Power、击破数）。

## 目录结构

```
Temu-touhon/
├── CMakeLists.txt              # 构建脚本（FetchContent 拉取 raylib 5.0）
├── include/                    # 头文件：场景基类、Game、各场景、玩法模块与难度配置
├── src/                        # 实现
│   ├── 场景层：main / game / sceneMain / sceneResult / difficultyConfig
│   └── 玩法模块：play_scene（编排）/ player / enemy / boss / bullet_pool / hud
├── res/                        # 纹理、字体与菜单参考图
└── docs/                       # 指导书、架构说明（ARCHITECTURE.md）、待办清单（TODO.md）
```

## 文档

- `docs/ARCHITECTURE.md`：模块划分、数据结构与算法、关键常量（报告素材）。
- `docs/TODO.md`：对照指导书的逐条完成情况与后续计划。