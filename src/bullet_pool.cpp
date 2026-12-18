#include "bullet_pool.h"

#include <algorithm>
#include <cmath>

#include "play_constants.h"

namespace {

constexpr float kBSpreadMargin = 24.0f;
constexpr float kNemunoBulletSlowTime = 1.0f;    // 1 秒内减速完成
constexpr float kNemunoBulletSlowFactor = 0.1f;  // 最终速度 = 主角 10%

float Lerp(float from, float to, float t) { return from + (to - from) * t; }

}  // namespace

BulletPool::BulletPool()
    : playerPool_(kPlayerInitialCapacity), enemyPool_(kEnemyInitialCapacity) {}

// ============================================================
// 玩家子弹
// ============================================================

void BulletPool::SpawnPlayer(Vector2 position, Vector2 velocity) {
    PlayerBullet& bullet = playerPool_.Add();
    bullet.position = position;
    bullet.velocity = velocity;
}

void BulletPool::UpdatePlayer(float dt) {
    int i = 0;
    while (i < playerPool_.Count()) {
        PlayerBullet& bullet = playerPool_.At(i);
        bullet.position.x += bullet.velocity.x * dt;
        bullet.position.y += bullet.velocity.y * dt;

        const bool outOfBounds = bullet.position.y < kPlayY - kBSpreadMargin ||
                                 bullet.position.y > kPlayY + kPlayH + kBSpreadMargin ||
                                 bullet.position.x < kPlayX - kBSpreadMargin ||
                                 bullet.position.x > kPlayX + kPlayW + kBSpreadMargin;
        if (outOfBounds) {
            playerPool_.RemoveAt(i);  // 交换删除：不前进，下一轮检查换过来的弹
        } else {
            ++i;
        }
    }
}

void BulletPool::DrawPlayer() const {
    for (int i = 0; i < playerPool_.Count(); ++i) {
        const PlayerBullet& bullet = playerPool_.At(i);
        DrawCircleGradient(static_cast<int>(bullet.position.x),
                           static_cast<int>(bullet.position.y), 8.0f,
                           Color{255, 190, 160, 210}, Color{255, 80, 60, 0});
        DrawCircle(bullet.position.x, bullet.position.y, kBulletHitRadius,
                   Color{255, 245, 235, 255});
    }
}

// ============================================================
// 敌方子弹
// ============================================================

void BulletPool::SpawnEnemy(const EnemyBullet& bullet) {
    enemyPool_.Add() = bullet;
}

void BulletPool::ExpireOwnerBullets(int ownerId, float linger) {
    for (int i = 0; i < enemyPool_.Count(); ++i) {
        EnemyBullet& bullet = enemyPool_.At(i);
        if (bullet.ownerId == ownerId) {
            bullet.expiring = true;
            bullet.expireTimer = linger;
        }
    }
}

void BulletPool::UpdateEnemy(float dt) {
    int i = 0;
    while (i < enemyPool_.Count()) {
        EnemyBullet& bullet = enemyPool_.At(i);
        bullet.age += dt;
        if (bullet.expiring) {
            bullet.expireTimer -= dt;
        }

        float speed = bullet.speed;
        if (!bullet.constantSpeed) {
            // 初速度为主角移速，1 秒内线性衰减到主角移速的 10%
            const float slowProgress =
                std::min(bullet.age, kNemunoBulletSlowTime) / kNemunoBulletSlowTime;
            speed = Lerp(kPlayerSpeed, kPlayerSpeed * kNemunoBulletSlowFactor, slowProgress);
        }

        bullet.position.x += bullet.direction.x * speed * dt;
        bullet.position.y += bullet.direction.y * speed * dt;

        const bool expired = bullet.expiring && bullet.expireTimer <= 0.0f;
        const bool outOfBounds = bullet.position.x < kPlayX - kBSpreadMargin ||
                                 bullet.position.x > kPlayX + kPlayW + kBSpreadMargin ||
                                 bullet.position.y < kPlayY - kBSpreadMargin ||
                                 bullet.position.y > kPlayY + kPlayH + kBSpreadMargin;
        if (expired || outOfBounds) {
            enemyPool_.RemoveAt(i);  // 交换删除：不前进
        } else {
            ++i;
        }
    }
}

void BulletPool::DrawEnemy() const {
    for (int i = 0; i < enemyPool_.Count(); ++i) {
        const EnemyBullet& bullet = enemyPool_.At(i);
        DrawCircleGradient(static_cast<int>(bullet.position.x),
                           static_cast<int>(bullet.position.y), 8.0f,
                           Color{170, 255, 170, 210}, Color{0, 220, 80, 0});
        DrawCircle(bullet.position.x, bullet.position.y, kEnemyBulletRadius,
                   Color{210, 255, 210, 255});
    }
}