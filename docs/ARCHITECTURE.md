# Temu-touhon 代码结构说明

> 对应提交 `c921849` 及后续本地改动（2026-12-16，已完成 scenePlay 模块拆分）。
> 按"启动层 → 场景层 → 玩法层 → 数据层 → 资源层"组织，便于对照指导书第 5 节写报告。

## 一、目录结构

```
Temu-touhon/
├── CMakeLists.txt              # 构建入口：FetchContent 拉取 raylib 5.0；构建后复制 res/
├── .gitignore                  # 忽略 build/ cmake-build/ *.o *.a
├── README.md                   # 构建 / 操作 / 玩法 / 进度说明
├── docs/
│   ├── requirements.pdf        # 课程指导书
│   ├── reference_menu.png      # 东方红魔乡原版菜单截图（UI 布局参考）
│   ├── ARCHITECTURE.md         # 本文件
│   └── TODO.md                 # 缺口清单（对照指导书）
├── include/                    # 接口声明层
│   ├── scene.h                 # Scene 抽象基类：Update() / Draw()
│   ├── game.h                  # Game 主类、Difficulty 枚举、GameResult、共享资源、HiScore
│   ├── sceneMain.h             # TitleScene / MenuScene / DifficultyScene
│   ├── sceneResult.h           # ResultScene（结算画面）
│   ├── difficultyConfig.h      # DifficultyConfig：按难度配置敌人 / BOSS 参数
│   ├── play_constants.h        # 弹幕区布局与公共判定半径常量
│   ├── play_scene.h            # PlayScene 编排层（持有 BulletPool / Player / EnemyManager / Boss）
│   ├── player.h                # Player：移动、动画、技能、射击、受击
│   ├── enemy.h                 # Enemy / Nemuno / EnemyManager（贝塞尔路径、独立攻击、扇形弹）
│   ├── boss.h                  # Boss：入场、摆动、两套弹幕、受击
│   ├── bullet_pool.h           # PlayerBullet / EnemyBullet / BulletPool
│   └── hud.h                   # HudState / DrawPlayHud / DrawPauseOverlay
├── src/                        # 实现层
│   ├── main.cpp                # 入口：构造 Game 并 Run()（8 行）
│   ├── game.cpp                # 窗口、资源加载、主循环、场景切换、960×720 画布缩放（119 行）
│   ├── scene.cpp               # 空文件（0 字节，可删）
│   ├── sceneMain.cpp           # 标题 / 菜单 / 难度选择（252 行）
│   ├── sceneResult.cpp         # 结算画面 + 本局数据（186 行）
│   ├── difficultyConfig.cpp    # 四档难度参数表（19 行）
│   ├── play_scene.cpp          # PlayScene 编排：流程、碰撞、计分、道具、暂停、结算（341 行）
│   ├── player.cpp              # 玩家实现（200 行）
│   ├── enemy.cpp               # 小怪 + Nemuno 实现（355 行）
│   ├── boss.cpp                # BOSS 实现（137 行）
│   ├── bullet_pool.cpp         # 子弹池实现（110 行）
│   └── hud.cpp                 # 状态栏 / 暂停面板绘制（214 行）
└── res/                        # 资源（约 6.4 MB）
    ├── title.png               # 标题图 2130×1597（自带旧版 FPS 水印）
    ├── level bkgd.png          # 博丽神社背景 1920×1200
    ├── character_and_spell.png # 玩家精灵表 552×368（灵梦 / 魔理沙，8 帧 × 3 行）
    ├── enemies.png             # 敌人精灵表 538×3176（天空璋素材长条图）
    ├── ui.ttf                  # UI 字体
    └── reference_menu.png      # 菜单参考图
```

## 二、运行时分层

```
┌──────────────────────────────────────────────────────────┐
│ L1 启动层   main.cpp → Game::Run()                       │
├──────────────────────────────────────────────────────────┤
│ L2 框架层   Game                                         │
│   · InitWindow 960×720 / SetExitKey(KEY_NULL) / 不限帧率  │
│   · 加载 4 张纹理 + ui.ttf，创建 960×720 RenderTexture    │
│   · 每帧：scene_->Update() → 处理 nextScene_ 切换        │
│          → 渲染到 canvas → 等比缩放贴到窗口（4:3 黑边）   │
│   · F11 全屏切换；场景切换后清空按键缓冲                  │
│   · ShowResult()/LastResult() 传递本局结算数据            │
├──────────────────────────────────────────────────────────┤
│ L3 场景层   Scene（抽象基类，纯虚 Update/Draw）           │
│   ├─ TitleScene        标题图 + PRESS ANY KEY            │
│   ├─ MenuScene         8 项菜单，Start→难度，Quit→退出    │
│   ├─ DifficultyScene   4 张难度卡片，四档难度全部可选      │
│   ├─ PlayScene         游戏主界面（左侧 600×688 弹幕区    │
│   │                    + 右侧 320 宽状态栏）              │
│   └─ ResultScene       GAME CLEAR/GAME OVER + 本局数据    │
│                         ENTER 重试 / ESC 回难度选择        │
├──────────────────────────────────────────────────────────┤
│ L4 玩法层（六个模块分工）                                 │
│   ├─ PlayScene (play_scene) 编排：输入流转、子系统调度、   │
│   │     碰撞与计分、道具、暂停、结算                       │
│   ├─ Player (player) 移动 / 动画 / 技能 / 射击 / 受击      │
│   ├─ EnemyManager (enemy) 小怪路径+4种攻击、Nemuno 扇形弹  │
│   ├─ Boss (boss) BOSS 入场 / 摆动 / 两套弹幕 / 受击        │
│   ├─ BulletPool (bullet_pool) 玩家弹与敌弹更新/回收/绘制   │
│   └─ HudState → DrawPlayHud / DrawPauseOverlay (hud)      │
├──────────────────────────────────────────────────────────┤
│ L5 数据层                                                 │
│   PlayerBullet / EnemyBullet / Enemy / Nemuno / PathLane /│
│   Boss 内部状态 / Item / DifficultyConfig + 计分/擦弹/暂停 │
├──────────────────────────────────────────────────────────┤
│ L6 资源层   Game 持有的 Texture2D / Font（构造加载，      │
│             析构统一 Unload）                             │
└──────────────────────────────────────────────────────────┘
```

## 三、场景状态机（当前实际可走通的路径）

```
TitleScene ──任意键──▶ MenuScene ──Start──▶ DifficultyScene ──4 档难度──▶ PlayScene
    ▲                    │                        ▲                            │
    │                    │                        │                   生命=0 / BOSS击破
    │                    │                        │                            ▼
    └────Esc/X───────────┘                        └──────ESC/回车────────▶ ResultScene
                         └──Quit──▶ 退出程序
```

- `MenuScene` 的其余 6 项（Extra Start / Practice Start / Replay / Score / Music Room /
  Option）只有 `TraceLog` 输出，没有对应场景。
- `PlayScene` 按 Esc 进入**暂停覆盖层**（`paused_`，冻结所有玩法计时），菜单项：
  RESUME / RESTART / BACK TO DIFFICULTY / QUIT GAME。
- 胜负出口已齐：生命扣光 → `FinishGame(false)`；BOSS 血量归零 → `FinishGame(true)`。

## 四、现有数据结构与算法

| 数据结构 | 位置 | 用途 / 实现方式 |
|---|---|---|
| `FixedPool<PlayerBullet>` | bullet_pool.h | 玩家子弹固定容量池：初始 1024 连续槽位，超过后容量翻倍；交换删除 O(1)，出界集中回收；Power 决定 1~5 发散射模式 |
| `std::vector<Enemy>` | enemy.h | eternity 小怪；沿预计算贝塞尔路径按弧长推进（`distance` 累加）；各自携带 `attackType`（4 种独立攻击）与 `fireCooldown` 开火计时 |
| `std::vector<Nemuno>` | enemy.h | 中 boss；随机出生点 → 直线飞向随机落点 → 定时 5 发扇形弹 |
| `FixedPool<EnemyBullet>` | bullet_pool.h | 敌弹固定容量池：初始 8192 连续槽位，超过后容量翻倍（日志记录）；交换删除 O(1)；单位方向 + 年龄；非恒定弹速度 1 秒内从玩家移速衰减到 10%；`expiring/expireTimer` 控制 Nemuno 死亡后残留；`grazed` 标记每发只计一次擦弹 |
| `std::vector<Item>` | play_scene.h | 掉落 P 点；下落 + 拾取半径判定 |
| `Boss` | boss.h | 单 BOSS：滑入入场 → 正弦左右摆动 → 交替 5 向自机狙扇形 / 18 向旋转环形弹 |
| `PathLane paths_[2][2]` | enemy.h | 两波各 2 条车道三次贝塞尔曲线，256 采样，累计弧长表 + 二分查找定位 |
| `SkillState` 枚举 | player.h | 技能三态：Ready → Active(15s) → Cooldown(60s) |
| `DifficultyConfig[]` | difficultyConfig.cpp | 4 档难度参数表（Nemuno 数量/间隔、BOSS HP/间隔、每波小怪数、小怪开火间隔倍率） |
| `GameResult` | game.h | 结算数据：victory / difficulty / elapsedTime / lives / power / defeated |
| `HudState` | hud.h | 状态栏一帧快照（HiScore/Score/生命/Power/Graze/Items/技能/BOSS 血量） |
| 公共常量 | play_constants.h | 弹幕区布局 `kPlayX/Y/W/H`、公共判定半径、玩家速/子弹伤害 |

## 五、关键常量

- 玩家移速 448 px/s（基础 320 × 140%）、子弹 900 px/s、射速约 9 发/秒（0.11s）
- 技能 X：15 秒内射速 +50%，发动时回 1 命，冷却 60 秒；受击后 1.5s 无敌闪烁
- 小怪：两波（5s / 20s 开始，0.22s 间隔），每波数量随难度 16/24/24/30，HP 100，一发伤害 100
  （一枪一个），40% 掉 P；进入弹幕区后按自身攻击类型定时开火（单发自机狙 2.0s / 三路扇形 2.8s /
  环形 6 发 3.2s / 随机 2 发 2.4s，再乘以难度倍率 1.3/1.1/1.0/0.75）
- Nemuno：3 波（30s / 45s / 60s），HP 400，5 发扇形（60°）间隔 2s（Lunatic 1s），
  出现后 3 秒内必须开火；被击破后其弹幕 1.5s 后消失（`expiring` 标志修复后已生效）
- BOSS：所有 Nemuno 清空后入场（160 px/s），停在顶部 1/3，左右正弦摆动 ±180px（0.9 rad/s）；
  HP 4000/5000/6000/7000，弹幕间隔 1.5/1.3/1.15/0.9s，弹速 165，受击半径 34，绘制缩放 1.8
- Power：每拾取 +5（上限 100），每 10 点切换一种弹型（1~5 发散射），受击 -20
- 计分：击破小怪 +500、Nemuno +2000、BOSS +10000、道具 +100、擦弹 +10（18px 擦弹半径）；
  HiScore 由 `Game::hiScore_` 在本次运行内累计