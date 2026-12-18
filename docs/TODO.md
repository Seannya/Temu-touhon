# 待补清单（对照指导书逐条）

> 状态：✅ 完成　◐ 部分完成　✗ 缺失
> 依据：`docs/requirements.pdf` 与当前代码（`c921849` + 后续本地改动，2026-12-15）逐条核对。

## 一、基础任务（6 项）

| # | 要求 | 现状 | 状态 |
|---|---|---|---|
| 1 | 创建窗口并显示图片 | `Game` 构造时加载 4 张纹理，标题/菜单/游玩/结算各场景均铺图 | ✅ |
| 2 | 方向键控制玩家移动 | 方向键 + WASD，斜向归一化，区域边界钳制 | ✅ |
| 3 | **空格键**发射魔法弹 | `PlayScene::Update` 已绑定 `KEY_SPACE`（保留 Z 作为兼容键），HUD 提示已同步 | ✅ |
| 4 | 敌人按时间间隔发射魔法弹 | 所有敌人均定时开火：eternity 小怪按各自攻击类型开火（单发自机狙/三路扇形/环形/随机弹），Nemuno 每 2s（Lunatic 1s）5 发扇形，BOSS 每 1.5~0.9s 交替弹幕 | ✅ |
| 5 | 双向碰撞判定 D < rs + rh | 玩家弹×小怪/Nemuno/BOSS、敌弹×玩家均平方距离比较；玩家判定半径 3、小怪 15、BOSS 34，与指导书一致（实现用 `<=`，规格书为严格 `<`，边界无实际差异） | ✅ |
| 6 | 胜利 / 失败条件 | 失败：3 命扣光 → GAME OVER；胜利：BOSS 血量归零 → GAME CLEAR；均进入结算界面 | ✅ |

**基础任务 6 项已全部完成 ✅**

## 二、进阶任务（4 项）

| # | 要求 | 现状 | 状态 |
|---|---|---|---|
| 1a | 至少 3 种复杂魔法弹幕 | BOSS 交替 2 种：5 向自机狙扇形、18 向旋转环形；Nemuno 有减速扇形；**缺螺旋/曲线弹、加速弹等，BOSS 没有分阶段** | ◐ |
| 1b | 多种移动模式（直线/曲线/随机） | 三种都有：贝塞尔曲线路径（小怪）、直线飞向随机落点（Nemuno）、正弦摆动（BOSS）；缺随机漂移/传送 | ◐ |
| 2a | 同屏 >1000 弹，帧率 ≥120 FPS | 子弹池已改为固定容量内存池：`FixedPool<T>` 初始敌弹 8192 / 玩家弹 1024，超容量时翻倍扩容（已验证扩容/交换删除/出界回收）；**尚缺压力测试入口与 >1000 弹的 120 FPS 实测数据** | ◐ |
| 2b | 无内存泄漏，运行 1 分钟帧率不明显下降 | 固定池 `unique_ptr<T[]>` RAII、运行期零分配，理论上无泄漏，但**无验证记录**（无 valgrind / 无长跑数据） | ◐ |
| 3a | 普通战斗多个小怪，每个独立单一攻击 | 两波小怪（数量随难度 16/24/24/30）按生成顺序轮流分配 4 种独立攻击方式（单发自机狙/三路扇形/环形/随机弹），各有独立开火冷却 | ✅ |
| 3b | 清完小怪 → BOSS 战（大号敌人 + 多种复杂弹幕） | 流程已通（小怪/Nemuno 清空 → BOSS 入场 → 击破胜利）；BOSS 仅 2 种弹幕、单血条无阶段；且复用 Nemuno 精灵放大 1.8 倍 | ◐ |
| 4 | 其他增强 | 已有：技能 X（回 1 命/15s 射速 +50%/60s CD）、Power 五档弹型、P 点掉落、受击无敌闪烁、4 档难度全解锁、暂停菜单、实时计分/擦弹 HUD、960×720 画布 + F11 全屏、FPS 显示、结算界面 | ✅ |

### 补齐动作（按优先级）

**P0 — 决定评分档位**

1. **BOSS 弹幕升级为 3 套 + 分阶段（进阶 1a / 3b）**
   - 给 `EnemyBullet` 加 `angle/speed/angularVel/accel`（或新增独立曲线弹容器），实现：
     - 螺旋弹（`angle += ω·dt`，双臂反向旋转）
     - 加速/减速弹（`speed += a·dt`，喷出后减速成弹墙）
     - 保留自机狙扇形、旋转环形
   - BOSS 按 HP 分 3 段（如 66%、33%），换阶段清屏 + 1.5s 缓冲 + 符卡名显示；
   - 素材建议改用 `res/enemies.png` 里 Okuu / Okina 等大号 BOSS 帧（当前用 Nemuno 帧放大）。

2. **压力测试与帧率验证（进阶 2a/2b）** — 对象池已完成（见 `FixedPool<T>`）
   - 按 `F` 键向池内补充弹幕到 2000+，`SetTargetFPS(120)`，现场用 `DrawFPS` 验证；
   - 长时间跑 3~5 分钟记录帧率与内存（`valgrind --leak-check=full`）。

**P1 — 体验与正确性（已全部完成 ✅）**

- ✅ **暂停界面（停止界面）**：`PlayScene` 按 Esc 进入暂停覆盖层（`paused_` + `UpdatePauseMenu` /
  `DrawPauseOverlay`），暂停期间冻结全部玩法计时；菜单项 RESUME / RESTART / BACK TO DIFFICULTY / QUIT GAME。
- ✅ **修复 `EnemyBullet::expireTimer` bug**：`EnemyBullet` 新增 `bool expiring` 标志；Nemuno 死亡时置位并设
  1.5s 倒计时，每帧仅 `expiring` 时递减，`<= 0` 时回收，弹幕现在会按期消失。
- ✅ **HUD 真实化**：实现 Score（击破小怪 +500、Nemuno +2000、BOSS +10000、道具 +100、擦弹 +10）、
  HiScore（`Game` 内记录本次运行最高分）、Graze（18px 擦弹半径、每发敌弹只计一次）、
  Items（P 点拾取数）；删除未实现的 Bomb 栏。
- ✅ **难度逻辑**：解锁全部 4 档难度（Normal / Hard 不再锁定）；`DifficultyConfig` 新增
  `enemyPerWave`（每波小怪数）与 `enemyFireIntervalScale`（小怪开火间隔倍率），四档难度同时影响
  小怪数量/开火速度、Nemuno 数量/间隔、BOSS 血量/弹幕间隔。
- ✅ **README 重写**：已补构建（Linux/WSL/Windows）、操作、玩法、目录结构与当前进度。

## 三、工程与报告质量

| 问题 | 影响 | 建议 |
|---|---|---|
| CMake 只链接 `X11` | 多数 Linux 发行版静态链接缺 `Xcursor/Xrandr/Xinerama/Xi/Xext/Xrender` | 补全库列表，或用 `find_package(raylib)` + 官方 target |
| ~~raylib 锁 5.0 且 CMake 4.x 配置失败~~ **（已修复）** | raylib 5.0 的 `cmake_minimum_required(VERSION 3.0)` 在 CMake ≥4.0 被拒绝 | `CMakeLists.txt` 已加 `CMAKE_POLICY_VERSION_MINIMUM=3.5` 兼容块（仅 CMake ≥4.0 生效）+ `GIT_SHALLOW TRUE` 加速拉取；另自动探测 `~/.local/usr` 本地 X11 开发文件。升级 raylib 5.5 时仍需把 `DrawRectangleRoundedLines` 改成 `...LinesEx`（`sceneMain.cpp` 3 处、`sceneResult.cpp` 1 处） |
| `src/scene.cpp` 0 字节 | 冗余文件 | 删除并从 CMakeLists 移除 |
| ~~`scenePlay.cpp` 1100+ 行~~ **（已完成）** | 原本单文件混合玩家、敌人、BOSS、子弹、碰撞、渲染、HUD | 已拆为 `play_scene`（编排，341 行）/ `player`（200）/ `enemy`（355）/ `boss`（137）/ `bullet_pool`（110）/ `hud`（214）+ 公共常量 `play_constants.h` |
| 无测试手段 | 报告"测试验证"无内容 | 加 `--selftest`（碰撞边界、路径采样、池边界）或至少手工测试清单 |
| 菜单 6 项空实现 | 演示点开无反应 | 灰显 / 标注 Coming Soon |
| 无音效 | 完整度 | 可选：射击/受击/击破音效（`LoadSound`） |
| Git 提交历史 | 远程已 4 次提交，本地此前停在初始提交 | 后续按功能分次提交；本地文档保持更新 |

## 四、建议补齐顺序

1. BOSS 3 套复杂弹幕 + 分阶段（进阶 1a/3b）
2. 压力测试 + 120 FPS / 内存验证（进阶 2a/2b，对象池已完成）
3. 模块拆分 + 自检脚本 + 音效 / 菜单空项等工程项
4. 按功能分次提交 Git，同步更新 `docs/ARCHITECTURE.md` / `docs/TODO.md`