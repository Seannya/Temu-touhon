#pragma once

#include "raylib.h"

#include "difficultyConfig.h"

class BulletPool;

// BOSS：所有 Nemuno 与先头小怪清空后从顶边入场，落位后左右摆动并交替释放弹幕
class Boss {
public:
    void Spawn(const DifficultyConfig& config);
    void Update(float dt, BulletPool& bulletPool, Vector2 playerCenter,
                const DifficultyConfig& config);
    void Draw(const Texture2D& sheet) const;

    // 被玩家子弹命中：扣血并返回 true
    bool Hit(Vector2 bulletPos, float bulletRadius);

    bool Spawned() const { return spawned_; }
    bool Alive() const { return spawned_ && hp_ > 0; }
    int Hp() const { return hp_; }
    int MaxHp() const { return maxHp_; }
    float HpFraction() const;

private:
    void FirePattern(BulletPool& bulletPool, Vector2 playerCenter);

    Vector2 position_{};
    Vector2 target_{};
    bool spawned_ = false;
    bool arrived_ = false;
    int hp_ = 0;
    int maxHp_ = 0;
    float fireCooldown_ = 0.0f;
    float moveTime_ = 0.0f;
    int patternIndex_ = 0;
    float ringOffset_ = 0.0f;
};