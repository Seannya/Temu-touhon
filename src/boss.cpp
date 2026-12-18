#include "boss.h"

#include <cmath>

#include "bullet_pool.h"
#include "play_constants.h"

namespace {

constexpr float kBossEnterSpeed = 160.0f;     // BOSS 入场移动速度
constexpr float kBossMoveAmplitude = 180.0f;  // BOSS 左右摆动幅度
constexpr float kBossMoveSpeed = 0.9f;        // BOSS 左右摆动速度
constexpr float kBossBulletSpeed = 165.0f;    // BOSS 弹幕速度
constexpr int kBossFanBullets = 5;            // 自机狙扇形弹数量
constexpr float kBossFanSpreadDegrees = 44.0f;
constexpr int kBossRingBullets = 18;          // 环形弹数量
constexpr float kBossRingRotateStep = 0.35f;  // 每轮环形弹的旋转偏移
constexpr float kBossDrawScale = 1.8f;        // BOSS 绘制缩放

// BOSS 暂时复用 Nemuno 的精灵帧（放大 1.8 倍绘制）
constexpr int kNemunoAnimFrames = 4;
constexpr float kNemunoFrameX = 12.0f;
constexpr float kNemunoFrameY = 338.0f;
constexpr float kNemunoFrameW = 64.0f;
constexpr float kNemunoFrameH = 96.0f;

}  // namespace

void Boss::Spawn(const DifficultyConfig& config) {
    const float centerX = kPlayX + kPlayW * 0.5f;
    position_ = Vector2{centerX, kPlayY - 70.0f};
    target_ = Vector2{centerX, kPlayY + 130.0f};
    hp_ = config.bossHP;
    maxHp_ = config.bossHP;
    fireCooldown_ = 1.2f;
    spawned_ = true;
    arrived_ = false;
    moveTime_ = 0.0f;
    patternIndex_ = 0;
    ringOffset_ = 0.0f;
}

void Boss::Update(float dt, BulletPool& bulletPool, Vector2 playerCenter,
                  const DifficultyConfig& config) {
    if (!spawned_ || hp_ <= 0) return;

    if (!arrived_) {
        const float dx = target_.x - position_.x;
        const float dy = target_.y - position_.y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        const float step = kBossEnterSpeed * dt;

        if (distance <= step || distance < 0.001f) {
            position_ = target_;
            arrived_ = true;
        } else {
            position_.x += dx / distance * step;
            position_.y += dy / distance * step;
        }
        return;  // 入场过程中不开火
    }

    moveTime_ += dt;
    const float centerX = kPlayX + kPlayW * 0.5f;
    position_.x = centerX + std::sin(moveTime_ * kBossMoveSpeed) * kBossMoveAmplitude;
    position_.y = target_.y + std::sin(moveTime_ * 1.7f) * 10.0f;

    fireCooldown_ -= dt;
    if (fireCooldown_ <= 0.0f) {
        FirePattern(bulletPool, playerCenter);
        fireCooldown_ = config.bossFireInterval;
    }
}

void Boss::FirePattern(BulletPool& bulletPool, Vector2 playerCenter) {
    const Vector2 origin{position_.x, position_.y + 16.0f};
    ++patternIndex_;

    auto spawnBullet = [&bulletPool, origin](float angleRadians, float speed) {
        EnemyBullet bullet;
        bullet.position = origin;
        bullet.direction = Vector2{std::cos(angleRadians), std::sin(angleRadians)};
        bullet.speed = speed;
        bullet.constantSpeed = true;
        bulletPool.SpawnEnemy(bullet);
    };

    if (patternIndex_ % 2 == 1) {
        // 弹幕一：朝玩家方向的 5 向扇形自机狙
        const float baseAngle =
            std::atan2(playerCenter.y - origin.y, playerCenter.x - origin.x);
        for (int i = 0; i < kBossFanBullets; ++i) {
            const float t = static_cast<float>(i) / (kBossFanBullets - 1);
            const float offset = (t - 0.5f) * kBossFanSpreadDegrees * DEG2RAD;
            spawnBullet(baseAngle + offset, kBossBulletSpeed * 1.15f);
        }
    } else {
        // 弹幕二：环形扩散，每轮略微旋转
        for (int i = 0; i < kBossRingBullets; ++i) {
            const float angle = ringOffset_ + i * 2.0f * PI / kBossRingBullets;
            spawnBullet(angle, kBossBulletSpeed);
        }
        ringOffset_ += kBossRingRotateStep;
    }
}

bool Boss::Hit(Vector2 bulletPos, float bulletRadius) {
    if (!Alive()) return false;

    const float dx = bulletPos.x - position_.x;
    const float dy = bulletPos.y - position_.y;
    const float hitRadius = kBossHitRadius + bulletRadius;

    if (dx * dx + dy * dy <= hitRadius * hitRadius) {
        hp_ -= kBulletDamage;
        if (hp_ <= 0) hp_ = 0;
        return true;
    }
    return false;
}

float Boss::HpFraction() const {
    if (maxHp_ <= 0) return 0.0f;
    return static_cast<float>(hp_) / static_cast<float>(maxHp_);
}

void Boss::Draw(const Texture2D& sheet) const {
    if (!spawned_ || hp_ <= 0) return;

    const int frame = static_cast<int>(GetTime() * 7.0) % kNemunoAnimFrames;
    const Rectangle source{kNemunoFrameX + frame * kNemunoFrameW, kNemunoFrameY,
                           kNemunoFrameW, kNemunoFrameH};
    const Rectangle dest{position_.x - 25.5f * kBossDrawScale,
                         position_.y - 38.0f * kBossDrawScale,
                         kNemunoFrameW * kBossDrawScale,
                         kNemunoFrameH * kBossDrawScale};
    DrawTexturePro(sheet, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}