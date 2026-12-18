#pragma once

#include <vector>

#include "raylib.h"

#include "difficultyConfig.h"

class BulletPool;

// eternity 小怪：沿贝塞尔路径行进，进入弹幕区后按自己的攻击类型定时开火
struct Enemy {
    float distance = 0.0f;  // 沿弧形路径已行进的距离
    int wave = 0;           // 第几波
    int lane = 0;           // 0/1：两条队伍
    int hp = 0;
    int attackType = 0;         // 独立攻击类型：0 单发自机狙 / 1 三路扇形 / 2 环形 / 3 随机弹
    float fireCooldown = 0.0f;  // 下次开火倒计时（进入弹幕区后开始计时）
};

// Nemuno：从顶边随机位置飞入，落位后发射 5 发扇形减速弹
struct Nemuno {
    int id = 0;
    Vector2 position;  // 精灵主体中心
    Vector2 target;    // 落位目标
    bool arrived = false;
    bool firingStarted = false;
    float startTimer = 0.0f;   // 出现后 3 秒内必须开始射击
    float fireCooldown = 0.0f;
    int hp = 0;
};

// 贝塞尔路径的一条车道：采样点 + 累计弧长表
struct PathLane {
    std::vector<Vector2> points;
    std::vector<float> lengths;
    float totalLength = 0.0f;
};

// 普通敌人系统：统一管理两波 eternity 小怪与三波 Nemuno
// （路径预计算、生成、移动、独立攻击、扇形弹与绘制）
class EnemyManager {
public:
    static constexpr int kWaveCount = 2;
    static constexpr int kNemunoWaveCount = 3;

    EnemyManager();

    void Update(float dt, BulletPool& bulletPool, Vector2 playerCenter,
                const DifficultyConfig& config);
    void Draw(const Texture2D& sheet) const;

    // 供 PlayScene 做碰撞判定与清理
    std::vector<Enemy>& Enemies() { return enemies_; }
    std::vector<Nemuno>& Nemunos() { return nemuno_; }
    Vector2 EnemyPosition(const Enemy& enemy) const;

    bool AllNemunoSpawned(const DifficultyConfig& config) const;
    bool Empty() const { return enemies_.empty() && nemuno_.empty(); }
    void RemoveDead();

private:
    void BuildEnemyPaths();
    Vector2 PathPosition(int wave, int lane, float distance) const;
    void UpdateEnemies(float dt, BulletPool& bulletPool, Vector2 playerCenter,
                       const DifficultyConfig& config);
    void FireEnemyAttack(const Enemy& enemy, Vector2 position, Vector2 playerCenter,
                         BulletPool& bulletPool);
    void UpdateNemuno(float dt, BulletPool& bulletPool, const DifficultyConfig& config);
    void FireNemunoFan(const Nemuno& nemuno, BulletPool& bulletPool);

    std::vector<Enemy> enemies_;
    std::vector<Nemuno> nemuno_;
    PathLane paths_[kWaveCount][2];
    int enemiesSpawned_[kWaveCount] = {0, 0};
    int nemunoSpawned_[kNemunoWaveCount] = {0, 0, 0};
    int nextNemunoId_ = 1;
    float waveClock_ = 0.0f;
};