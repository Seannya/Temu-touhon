#pragma once

#include "raylib.h"

class BulletPool;

// 玩家角色：负责移动、转身/待机动画、技能状态机、射击与受击无敌
class Player {
public:
    static constexpr int kMaxLives = 3;
    static constexpr float kSkillDuration = 15.0f;
    static constexpr float kSkillCooldownTotal = 60.0f;

    enum class SkillState {
        Ready,
        Active,
        Cooldown,
    };

    Player();

    void Update(float dt, BulletPool& bulletPool);
    void Draw(const Texture2D& sheet) const;

    Vector2 Center() const;  // 判定点：图片中心
    Vector2 Position() const { return position_; }

    bool Alive() const { return lives_ > 0; }
    bool Vulnerable() const { return invulnerableTimer_ <= 0.0f; }

    // 被敌弹命中：扣 1 命、Power -20、进入短暂无敌；真正生效时返回 true
    bool TakeHit();
    // 拾取 P 道具：Power +5（上限 100）
    void CollectPowerItem();

    int Lives() const { return lives_; }
    int Power() const { return power_; }
    SkillState GetSkillState() const { return skillState_; }
    float SkillTimer() const { return skillTimer_; }

private:
    int PowerMode() const;
    void Shoot(BulletPool& bulletPool);

    Vector2 position_{};     // 精灵左上角坐标
    int animRow_ = 0;        // 0=待机/向前，1=左转，2=右转
    int animFrame_ = 0;
    float animTimer_ = 0.0f;
    float shootTimer_ = 0.0f;
    SkillState skillState_ = SkillState::Ready;
    float skillTimer_ = 0.0f;
    int power_ = 0;
    int lives_ = kMaxLives;
    float invulnerableTimer_ = 0.0f;
};