#pragma once

#include <vector>

#include "raylib.h"

#include "difficultyConfig.h"
#include "scene.h"

class Game;

// 游戏主界面：左侧弹幕区 + 右侧状态栏，控制主角移动、射击和技能
class PlayScene : public Scene {
public:
    explicit PlayScene(Game& game);

    void Update() override;
    void Draw() override;

private:
    struct Bullet {
        Vector2 position;
        Vector2 velocity;
    };

    struct Enemy {
        float distance = 0.0f;  // 沿弧形路径已行进的距离
        int wave = 0;           // 第几波
        int lane = 0;           // 0/1：两条队伍
        int hp = 0;
    };

    struct Item {
        Vector2 position;
    };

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

    struct EnemyBullet {
        Vector2 position;
        Vector2 direction;   // 单位方向
        float age = 0.0f;    // 用于速度衰减
        int ownerId = -1;    // 所属 Nemuno
        float expireTimer = -1.0f;  // 主人死亡后开始倒计时，<=0 时消失
        float speed = 0.0f;         // 恒定速度弹幕的速度（constantSpeed 为 true 时使用）
        bool constantSpeed = false; // true：不随 age 衰减
    };

    struct Boss {
        Vector2 position{};
        Vector2 target{};
        bool arrived = false;
        int hp = 0;
        int maxHp = 0;
        float fireCooldown = 0.0f;
        float moveTime = 0.0f;
        int patternIndex = 0;
        float ringOffset = 0.0f;
    };

    struct PathLane {
        std::vector<Vector2> points;
        std::vector<float> lengths;  // 每个采样点的累计弧长
        float totalLength = 0.0f;
    };

    enum class SkillState {
        Ready,
        Active,
        Cooldown,
    };

    static constexpr int kMaxLives = 3;
    static constexpr int kWaveCount = 2;
    static constexpr int kNemunoWaveCount = 3;

    void Shoot();
    void HitPlayer();
    int PowerMode() const;
    void BuildEnemyPaths();
    Vector2 PathPosition(int wave, int lane, float distance) const;
    void UpdateEnemies(float dt);
    void UpdateNemuno(float dt);
    void FireNemunoFan(const Nemuno& nemuno);
    void UpdateBoss(float dt);
    void FireBossPattern();
    void UpdateEnemyBullets(float dt);
    void ResolveEnemyBulletHits();
    void UpdateItems(float dt);
    void ResolveBulletHits();
    void FinishGame(bool victory);
    void DrawEnemies();
    void DrawNemuno();
    void DrawBoss();
    void DrawEnemyBullets();
    void DrawItems();

    Game& game_;
    DifficultyConfig config_{};

    Vector2 playerPosition_{};  // 精灵左上角坐标
    int animRow_ = 0;           // 0=待机/向前，1=左转，2=右转
    int animFrame_ = 0;
    float animTimer_ = 0.0f;
    std::vector<Bullet> bullets_;
    std::vector<Enemy> enemies_;
    std::vector<Nemuno> nemuno_;
    std::vector<EnemyBullet> enemyBullets_;
    std::vector<Item> items_;
    PathLane paths_[kWaveCount][2];
    int enemiesSpawned_[kWaveCount] = {0, 0};
    int nemunoSpawned_[kNemunoWaveCount] = {0, 0, 0};
    int nextNemunoId_ = 1;
    float waveClock_ = 0.0f;
    float shootTimer_ = 0.0f;
    SkillState skillState_ = SkillState::Ready;
    float skillTimer_ = 0.0f;
    int power_ = 0;
    int lives_ = kMaxLives;
    float invulnerableTimer_ = 0.0f;
    bool gameOver_ = false;
    bool victory_ = false;
    float elapsedTime_ = 0.0f;
    int defeated_ = 0;

    Boss boss_{};
    bool bossSpawned_ = false;
};
