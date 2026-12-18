#include "enemy.h"

#include <algorithm>
#include <cmath>

#include "bullet_pool.h"
#include "play_constants.h"

namespace {

constexpr float kEnemySpeed = kBasePlayerSpeed * 0.5f;  // 小怪移速 = 原主角速度的一半
constexpr int kEnemyHP = 100;
constexpr float kEnemySpawnInterval = 0.22f;
constexpr float kWaveStartTimes[] = {5.0f, 20.0f};  // 两波 eternity
constexpr int kEnemyAttackTypeCount = 4;            // 小怪独立攻击方式数量
constexpr float kEnemyFireIntervals[kEnemyAttackTypeCount] = {
    2.0f, 2.8f, 3.2f, 2.4f};  // 各类攻击的发射间隔（秒）

constexpr float kNemunoWaveStartTimes[] = {30.0f, 45.0f, 60.0f};  // Nemuno 三波
constexpr float kNemunoSpawnInterval = 1.2f;
constexpr float kNemunoStartShootWindow = 3.0f;  // 出现后 3 秒内开始射击
constexpr int kNemunoHP = 400;
constexpr int kNemunoAnimFrames = 4;
constexpr float kNemunoFrameX = 12.0f;
constexpr float kNemunoFrameY = 338.0f;
constexpr float kNemunoFrameW = 64.0f;
constexpr float kNemunoFrameH = 96.0f;

constexpr int kEnemyAnimFrames = 6;
constexpr float kEnemyDrawScale = 0.5f;  // 绘制尺寸为素材的一半
constexpr float kEnemyFrameX = 10.0f;
constexpr float kEnemyFrameY = 35.0f;
constexpr float kEnemyFrameW = 80.0f;
constexpr float kEnemyFrameH = 96.0f;
constexpr float kEnemyContentOffsetX = 34.5f;
constexpr float kEnemyContentOffsetY = 41.0f;

Vector2 LerpVector(Vector2 from, Vector2 to, float t) {
    return Vector2{from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t};
}

Vector2 BezierPoint(Vector2 p0, Vector2 p1, Vector2 p2, float t) {
    const float u = 1.0f - t;
    return Vector2{u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x,
                   u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y};
}

}  // namespace

EnemyManager::EnemyManager() {
    BuildEnemyPaths();
}

// 两波平行弧线：第一波左上 → 右下，第二波右上 → 左下
void EnemyManager::BuildEnemyPaths() {
    struct WaveControls {
        Vector2 p0;
        Vector2 p1;
        Vector2 p2;
    };

    const WaveControls waveControls[kWaveCount] = {
        {{kPlayX - 60.0f, kPlayY - 60.0f},
         {kPlayX + kPlayW * 0.85f, kPlayY + kPlayH * 0.12f},
         {kPlayX + kPlayW + 60.0f, kPlayY + kPlayH + 60.0f}},
        {{kPlayX + kPlayW + 60.0f, kPlayY - 60.0f},
         {kPlayX + kPlayW * 0.15f, kPlayY + kPlayH * 0.12f},
         {kPlayX - 60.0f, kPlayY + kPlayH + 60.0f}},
    };

    constexpr int kSamples = 256;
    for (int wave = 0; wave < kWaveCount; ++wave) {
        for (int lane = 0; lane < 2; ++lane) {
            PathLane& path = paths_[wave][lane];
            path.points.clear();
            path.lengths.clear();
            path.points.reserve(kSamples + 1);
            path.lengths.reserve(kSamples + 1);

            const float laneOffset = (lane == 0) ? -32.0f : 32.0f;
            const Vector2 control0 = waveControls[wave].p0;
            const Vector2 control1 = waveControls[wave].p1;
            const Vector2 control2 = waveControls[wave].p2;

            for (int i = 0; i <= kSamples; ++i) {
                const float t = static_cast<float>(i) / kSamples;
                const Vector2 point = BezierPoint(control0, control1, control2, t);

                const Vector2 before =
                    BezierPoint(control0, control1, control2, std::max(0.0f, t - 0.002f));
                const Vector2 after =
                    BezierPoint(control0, control1, control2, std::min(1.0f, t + 0.002f));
                const float tangentX = after.x - before.x;
                const float tangentY = after.y - before.y;
                const float tangentLength = std::sqrt(tangentX * tangentX + tangentY * tangentY);
                const Vector2 normal =
                    (tangentLength > 0.0f)
                        ? Vector2{-tangentY / tangentLength, tangentX / tangentLength}
                        : Vector2{0.0f, 0.0f};

                const Vector2 lanePoint{point.x + normal.x * laneOffset,
                                        point.y + normal.y * laneOffset};
                path.points.push_back(lanePoint);

                if (i == 0) {
                    path.lengths.push_back(0.0f);
                } else {
                    const Vector2 delta{lanePoint.x - path.points[i - 1].x,
                                        lanePoint.y - path.points[i - 1].y};
                    path.lengths.push_back(path.lengths.back() +
                                           std::sqrt(delta.x * delta.x + delta.y * delta.y));
                }
            }
            path.totalLength = path.lengths.back();
        }
    }
}

Vector2 EnemyManager::PathPosition(int wave, int lane, float distance) const {
    const PathLane& path = paths_[wave][lane];
    if (path.points.empty()) return Vector2{0.0f, 0.0f};
    if (distance <= 0.0f) return path.points.front();
    if (distance >= path.totalLength) return path.points.back();

    const auto it = std::lower_bound(path.lengths.begin(), path.lengths.end(), distance);
    const int index = static_cast<int>(it - path.lengths.begin());
    const float segmentStart = path.lengths[index - 1];
    const float segmentLength = path.lengths[index] - segmentStart;
    const float t = (segmentLength > 0.0f) ? (distance - segmentStart) / segmentLength : 0.0f;
    return LerpVector(path.points[index - 1], path.points[index], t);
}

Vector2 EnemyManager::EnemyPosition(const Enemy& enemy) const {
    return PathPosition(enemy.wave, enemy.lane, enemy.distance);
}

bool EnemyManager::AllNemunoSpawned(const DifficultyConfig& config) const {
    for (int wave = 0; wave < kNemunoWaveCount; ++wave) {
        if (nemunoSpawned_[wave] < config.nemunoPerWave) {
            return false;
        }
    }
    return true;
}

void EnemyManager::Update(float dt, BulletPool& bulletPool, Vector2 playerCenter,
                          const DifficultyConfig& config) {
    UpdateEnemies(dt, bulletPool, playerCenter, config);
    UpdateNemuno(dt, bulletPool, config);
}

void EnemyManager::UpdateEnemies(float dt, BulletPool& bulletPool, Vector2 playerCenter,
                                 const DifficultyConfig& config) {
    waveClock_ += dt;

    for (int wave = 0; wave < kWaveCount; ++wave) {
        while (enemiesSpawned_[wave] < config.enemyPerWave &&
               waveClock_ >= kWaveStartTimes[wave] +
                                 enemiesSpawned_[wave] * kEnemySpawnInterval) {
            Enemy enemy;
            enemy.wave = wave;
            enemy.lane = enemiesSpawned_[wave] % 2;
            enemy.hp = kEnemyHP;
            // 按生成顺序轮流分配攻击方式；首轮开火时间错开
            enemy.attackType = enemiesSpawned_[wave] % kEnemyAttackTypeCount;
            enemy.fireCooldown = 0.5f + 0.15f * (enemiesSpawned_[wave] % 4);
            enemies_.push_back(enemy);
            ++enemiesSpawned_[wave];
        }
    }

    for (Enemy& enemy : enemies_) {
        enemy.distance += kEnemySpeed * dt;

        // 进入弹幕区后才开始开火计时
        const Vector2 center = PathPosition(enemy.wave, enemy.lane, enemy.distance);
        const bool visible = center.x >= kPlayX && center.x <= kPlayX + kPlayW &&
                             center.y >= kPlayY && center.y <= kPlayY + kPlayH;
        if (!visible) continue;

        enemy.fireCooldown -= dt;
        if (enemy.fireCooldown <= 0.0f) {
            FireEnemyAttack(enemy, center, playerCenter, bulletPool);
            enemy.fireCooldown =
                kEnemyFireIntervals[enemy.attackType] * config.enemyFireIntervalScale;
        }
    }

    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
                                  [this](const Enemy& enemy) {
                                      return enemy.distance >=
                                             paths_[enemy.wave][enemy.lane].totalLength;
                                  }),
                   enemies_.end());
}

// 小怪独立攻击：每只小怪按自己的 attackType 只使用一种弹幕
void EnemyManager::FireEnemyAttack(const Enemy& enemy, Vector2 position, Vector2 playerCenter,
                                   BulletPool& bulletPool) {
    const float playerAngle = std::atan2(playerCenter.y - position.y, playerCenter.x - position.x);

    auto spawnBullet = [&bulletPool, position](float angleRadians, float speed) {
        EnemyBullet bullet;
        bullet.position = position;
        bullet.direction = Vector2{std::cos(angleRadians), std::sin(angleRadians)};
        bullet.speed = speed;
        bullet.constantSpeed = true;  // 小怪弹幕保持匀速，避免减速后长时间滞留屏幕
        bulletPool.SpawnEnemy(bullet);
    };

    switch (enemy.attackType) {
        case 0:  // 单发自机狙
            spawnBullet(playerAngle, 220.0f);
            break;
        case 1: {  // 三路扇形自机狙
            constexpr float kSpread = 16.0f * DEG2RAD;
            spawnBullet(playerAngle - kSpread, 195.0f);
            spawnBullet(playerAngle, 195.0f);
            spawnBullet(playerAngle + kSpread, 195.0f);
            break;
        }
        case 2: {  // 环形弹
            constexpr int kRingBullets = 6;
            for (int i = 0; i < kRingBullets; ++i) {
                const float angle = i * 2.0f * PI / kRingBullets;
                spawnBullet(angle, 115.0f);
            }
            break;
        }
        default: {  // 随机方向弹（两发）
            for (int i = 0; i < 2; ++i) {
                const float angle = GetRandomValue(0, 359) * DEG2RAD;
                spawnBullet(angle, 160.0f);
            }
            break;
        }
    }
}

// Nemuno：从顶边随机位置飞入，落在上方 1/4 区域后随机开始扇形射击
void EnemyManager::UpdateNemuno(float dt, BulletPool& bulletPool,
                                const DifficultyConfig& config) {
    for (int wave = 0; wave < kNemunoWaveCount; ++wave) {
        while (nemunoSpawned_[wave] < config.nemunoPerWave &&
               waveClock_ >= kNemunoWaveStartTimes[wave] +
                                 nemunoSpawned_[wave] * kNemunoSpawnInterval) {
            Nemuno nemuno;
            nemuno.id = nextNemunoId_++;
            const float spawnX = static_cast<float>(
                GetRandomValue(static_cast<int>(kPlayX + 30.0f),
                               static_cast<int>(kPlayX + kPlayW - 30.0f)));
            nemuno.position = Vector2{spawnX, kPlayY - 50.0f};

            const float targetX = static_cast<float>(
                GetRandomValue(static_cast<int>(kPlayX + 40.0f),
                               static_cast<int>(kPlayX + kPlayW - 40.0f)));
            const float targetY = static_cast<float>(
                GetRandomValue(static_cast<int>(kPlayY + 30.0f),
                               static_cast<int>(kPlayY + kPlayH * 0.25f)));
            nemuno.target = Vector2{targetX, targetY};
            nemuno.hp = kNemunoHP;
            nemuno.startTimer = kNemunoStartShootWindow;

            nemuno_.push_back(nemuno);
            ++nemunoSpawned_[wave];
        }
    }

    for (Nemuno& nemuno : nemuno_) {
        if (!nemuno.firingStarted) {
            nemuno.startTimer -= dt;
        }

        if (!nemuno.arrived) {
            const float dx = nemuno.target.x - nemuno.position.x;
            const float dy = nemuno.target.y - nemuno.position.y;
            const float distance = std::sqrt(dx * dx + dy * dy);
            const float step = kEnemySpeed * dt;

            if (distance <= step || distance < 0.001f) {
                nemuno.position = nemuno.target;
                nemuno.arrived = true;
            } else {
                nemuno.position.x += dx / distance * step;
                nemuno.position.y += dy / distance * step;
            }
        }

        if (!nemuno.firingStarted) {
            // 落位后立即开火；若 3 秒内还没落位，也在当前位置开始射击
            if (nemuno.arrived || nemuno.startTimer <= 0.0f) {
                FireNemunoFan(nemuno, bulletPool);
                nemuno.firingStarted = true;
                nemuno.fireCooldown = config.nemunoFireInterval;
            }
        } else {
            nemuno.fireCooldown -= dt;
            if (nemuno.fireCooldown <= 0.0f) {
                FireNemunoFan(nemuno, bulletPool);
                nemuno.fireCooldown = config.nemunoFireInterval;
            }
        }
    }
}

void EnemyManager::FireNemunoFan(const Nemuno& nemuno, BulletPool& bulletPool) {
    constexpr int kFanBullets = 5;
    constexpr float kFanSpreadDegrees = 60.0f;

    for (int i = 0; i < kFanBullets; ++i) {
        const float t = static_cast<float>(i) / (kFanBullets - 1);
        const float angleDegrees = 90.0f - kFanSpreadDegrees * 0.5f + kFanSpreadDegrees * t;
        const float radians = angleDegrees * DEG2RAD;

        EnemyBullet bullet;
        bullet.position = Vector2{nemuno.position.x, nemuno.position.y + 8.0f};
        bullet.direction = Vector2{std::cos(radians), std::sin(radians)};
        bullet.ownerId = nemuno.id;
        bulletPool.SpawnEnemy(bullet);
    }
}

void EnemyManager::RemoveDead() {
    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
                                  [](const Enemy& enemy) { return enemy.hp <= 0; }),
                   enemies_.end());
    nemuno_.erase(std::remove_if(nemuno_.begin(), nemuno_.end(),
                                 [](const Nemuno& nemuno) { return nemuno.hp <= 0; }),
                  nemuno_.end());
}

void EnemyManager::Draw(const Texture2D& sheet) const {
    // eternity 小怪
    const int enemyFrame = static_cast<int>(GetTime() * 8.0) % kEnemyAnimFrames;
    const Rectangle enemySource{kEnemyFrameX + enemyFrame * kEnemyFrameW, kEnemyFrameY,
                                kEnemyFrameW, kEnemyFrameH};
    for (const Enemy& enemy : enemies_) {
        const Vector2 center = PathPosition(enemy.wave, enemy.lane, enemy.distance);
        const Rectangle dest{center.x - kEnemyContentOffsetX * kEnemyDrawScale,
                             center.y - kEnemyContentOffsetY * kEnemyDrawScale,
                             kEnemyFrameW * kEnemyDrawScale, kEnemyFrameH * kEnemyDrawScale};
        DrawTexturePro(sheet, enemySource, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    }

    // Nemuno
    const int nemunoFrame = static_cast<int>(GetTime() * 7.0) % kNemunoAnimFrames;
    const Rectangle nemunoSource{kNemunoFrameX + nemunoFrame * kNemunoFrameW, kNemunoFrameY,
                                 kNemunoFrameW, kNemunoFrameH};
    for (const Nemuno& nemuno : nemuno_) {
        const Rectangle dest{nemuno.position.x - 25.5f * kEnemyDrawScale,
                             nemuno.position.y - 38.0f * kEnemyDrawScale,
                             kNemunoFrameW * kEnemyDrawScale,
                             kNemunoFrameH * kEnemyDrawScale};
        DrawTexturePro(sheet, nemunoSource, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    }
}