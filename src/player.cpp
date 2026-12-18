#include "player.h"

#include <algorithm>
#include <cmath>

#include "bullet_pool.h"
#include "play_constants.h"

namespace {

constexpr int kAnimFrames = 8;
constexpr float kIdleFrameTime = 0.10f;
constexpr float kTurnFrameTime = 0.045f;

constexpr float kBulletSpeed = 900.0f;
constexpr float kBaseShotInterval = 0.11f;   // 约 9 发/秒
constexpr float kSkillRateMultiplier = 1.5f; // 技能期间射速 +50%
constexpr float kHitInvulnerableTime = 1.5f; // 受击后短暂无敌

constexpr int kMaxPower = 100;
constexpr int kPowerPerItem = 5;    // 每拾取一个 P 增加的 power
constexpr int kPowerLossOnHit = 20; // 受击减少的 power
constexpr int kPowerPerMode = 10;   // 每 10 点 power 切换一种攻击方式
constexpr int kMaxPowerMode = 5;    // 共五种攻击方式

}  // namespace

Player::Player() {
    position_ = Vector2{kPlayX + kPlayW * 0.5f - kSpriteW * 0.5f, kPlayY + kPlayH - 80.0f};
}

Vector2 Player::Center() const {
    return Vector2{position_.x + kSpriteW * 0.5f, position_.y + kSpriteH * 0.5f};
}

void Player::Update(float dt, BulletPool& bulletPool) {
    if (invulnerableTimer_ > 0.0f) {
        invulnerableTimer_ = std::max(0.0f, invulnerableTimer_ - dt);
    }

    // 方向键移动（WASD 兼容）
    Vector2 direction{0.0f, 0.0f};
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) direction.x -= 1.0f;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) direction.x += 1.0f;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) direction.y -= 1.0f;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) direction.y += 1.0f;

    if (direction.x != 0.0f && direction.y != 0.0f) {
        const float inv = 1.0f / std::sqrt(2.0f);
        direction.x *= inv;
        direction.y *= inv;
    }

    position_.x += direction.x * kPlayerSpeed * dt;
    position_.y += direction.y * kPlayerSpeed * dt;
    position_.x = std::clamp(position_.x, kPlayX, kPlayX + kPlayW - kSpriteW);
    position_.y = std::clamp(position_.y, kPlayY, kPlayY + kPlayH - kSpriteH);

    // 左右转身 / 待机动画
    const int targetRow = (direction.x < 0.0f) ? 1 : (direction.x > 0.0f) ? 2 : 0;

    if (animRow_ == 0 && targetRow != 0) {
        // 从待机直接切到转身，避免先倒放待机帧导致操作延迟
        animRow_ = targetRow;
        animFrame_ = 0;
        animTimer_ = 0.0f;
    }

    if (animRow_ == targetRow) {
        animTimer_ += dt;
        const float frameTime = (animRow_ == 0) ? kIdleFrameTime : kTurnFrameTime;
        while (animTimer_ >= frameTime) {
            animTimer_ -= frameTime;
            if (animRow_ == 0) {
                animFrame_ = (animFrame_ + 1) % kAnimFrames;
            } else if (animFrame_ < kAnimFrames - 1) {
                ++animFrame_;
            }
        }
    } else {
        // 先按原方向收回中间帧，再切换到目标方向
        animTimer_ += dt;
        while (animTimer_ >= kTurnFrameTime && animFrame_ > 0) {
            animTimer_ -= kTurnFrameTime;
            --animFrame_;
        }
        if (animFrame_ == 0) {
            animRow_ = targetRow;
            animTimer_ = 0.0f;
        }
    }

    // 技能：开启持续 15 秒，结束后冷却 60 秒
    if (skillState_ == SkillState::Active) {
        skillTimer_ -= dt;
        if (skillTimer_ <= 0.0f) {
            skillState_ = SkillState::Cooldown;
            skillTimer_ = kSkillCooldownTotal;
        }
    } else if (skillState_ == SkillState::Cooldown) {
        skillTimer_ -= dt;
        if (skillTimer_ <= 0.0f) {
            skillState_ = SkillState::Ready;
            skillTimer_ = 0.0f;
        }
    }

    if (IsKeyPressed(KEY_X) && skillState_ == SkillState::Ready) {
        skillState_ = SkillState::Active;
        skillTimer_ = kSkillDuration;
        // 技能发动时额外回复 1 点 HP（上限 3）
        lives_ = std::min(kMaxLives, lives_ + 1);
    }

    // 空格 / Z：按住连续射击（指导书要求空格键，保留 Z 作为兼容键）
    const bool skillActive = (skillState_ == SkillState::Active);
    const float shotInterval = kBaseShotInterval / (skillActive ? kSkillRateMultiplier : 1.0f);
    if (IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z)) {
        shootTimer_ -= dt;
        if (shootTimer_ <= 0.0f) {
            Shoot(bulletPool);
            shootTimer_ = shotInterval;
        }
    } else {
        shootTimer_ = 0.0f;
    }
}

int Player::PowerMode() const {
    return std::min(power_ / kPowerPerMode, kMaxPowerMode - 1);
}

void Player::Shoot(BulletPool& bulletPool) {
    const Vector2 origin{position_.x + kSpriteW * 0.5f, position_.y + 14.0f};
    const int mode = PowerMode();

    auto spawnBullet = [origin, &bulletPool](float angleDegrees, float offsetX) {
        const float radians = angleDegrees * DEG2RAD;
        bulletPool.SpawnPlayer(
            Vector2{origin.x + offsetX, origin.y},
            Vector2{std::sin(radians) * kBulletSpeed, -std::cos(radians) * kBulletSpeed});
    };

    switch (mode) {
        case 0:  // 单发直线
            spawnBullet(0.0f, 0.0f);
            break;
        case 1:  // 双发平行
            spawnBullet(0.0f, -6.0f);
            spawnBullet(0.0f, 6.0f);
            break;
        case 2:  // 三向散射
            spawnBullet(-7.0f, 0.0f);
            spawnBullet(0.0f, 0.0f);
            spawnBullet(7.0f, 0.0f);
            break;
        case 3:  // 四向散射
            spawnBullet(-13.0f, 0.0f);
            spawnBullet(-5.0f, 0.0f);
            spawnBullet(5.0f, 0.0f);
            spawnBullet(13.0f, 0.0f);
            break;
        default:  // 五向散射
            spawnBullet(-16.0f, 0.0f);
            spawnBullet(-8.0f, 0.0f);
            spawnBullet(0.0f, 0.0f);
            spawnBullet(8.0f, 0.0f);
            spawnBullet(16.0f, 0.0f);
            break;
    }
}

// 被敌人子弹击中：掉一颗星并减少 20 power，掉光后游戏结束
bool Player::TakeHit() {
    if (lives_ <= 0 || invulnerableTimer_ > 0.0f) return false;

    power_ = std::max(0, power_ - kPowerLossOnHit);
    --lives_;
    if (lives_ > 0) {
        invulnerableTimer_ = kHitInvulnerableTime;
    }
    return true;
}

void Player::CollectPowerItem() {
    power_ = std::min(kMaxPower, power_ + kPowerPerItem);
}

void Player::Draw(const Texture2D& sheet) const {
    // 受击后短暂闪烁
    const bool visible =
        (invulnerableTimer_ <= 0.0f) ||
        (std::fmod(static_cast<float>(GetTime()), 0.16f) < 0.08f);
    if (!visible) return;

    const Rectangle source{16.0f + animFrame_ * kSpriteW, 16.0f + animRow_ * kSpriteH,
                           kSpriteW, kSpriteH};
    DrawTexturePro(sheet, source,
                   Rectangle{position_.x, position_.y, kSpriteW, kSpriteH},
                   Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}