#include "scenePlay.h"

#include <algorithm>
#include <cmath>

#include "game.h"

namespace {

constexpr float kPlayX = 24.0f;
constexpr float kPlayY = 16.0f;
constexpr float kPlayW = 600.0f;
constexpr float kPlayH = 688.0f;
constexpr float kSidebarX = 640.0f;

constexpr float kSpriteW = 32.0f;
constexpr float kSpriteH = 48.0f;
constexpr int kAnimFrames = 8;
constexpr float kIdleFrameTime = 0.10f;
constexpr float kTurnFrameTime = 0.045f;

constexpr float kBasePlayerSpeed = 320.0f;
constexpr float kPlayerSpeed = kBasePlayerSpeed * 1.4f;  // 主角速度 = 原本的 140%
constexpr float kBulletSpeed = 900.0f;
constexpr float kBaseShotInterval = 0.11f;   // 约 9 发/秒
constexpr float kSkillRateMultiplier = 1.5f;  // 技能期间射速 +50%
constexpr float kSkillDuration = 15.0f;       // 技能持续 15 秒
constexpr float kSkillCooldown = 60.0f;       // 结束后冷却 60 秒
constexpr float kHitInvulnerableTime = 1.5f;  // 受击后短暂无敌，避免同一发弹多段伤害

constexpr float kEnemySpeed = kBasePlayerSpeed * 0.5f;     // 小怪移速 = 原主角速度的一半
constexpr float kItemFallSpeed = kBasePlayerSpeed * 0.8f;  // 掉落物下落 = 原主角速度的 80%
constexpr int kEnemyTotal = 24;
constexpr int kEnemyHP = 100;
constexpr int kBulletDamage = 100;
constexpr float kEnemyHitRadius = 15.0f;
constexpr float kBulletHitRadius = 3.5f;
constexpr float kEnemySpawnInterval = 0.22f;
constexpr float kWaveStartTimes[] = {5.0f, 20.0f};  // 两波 eternity
constexpr int kDropChancePercent = 40;

constexpr int kMaxPower = 100;
constexpr int kPowerPerItem = 5;         // 每拾取一个 P 增加的 power
constexpr int kPowerLossOnHit = 20;      // 受击减少的 power
constexpr int kPowerPerMode = 10;        // 每 10 点 power 切换一种攻击方式
constexpr int kMaxPowerMode = 5;         // 共五种攻击方式
constexpr float kItemPickupRadius = 22.0f;

constexpr float kNemunoWaveStartTimes[] = {30.0f, 45.0f, 60.0f};  // Nemuno 三波
constexpr float kNemunoSpawnInterval = 1.2f;
constexpr float kNemunoStartShootWindow = 3.0f;  // 出现后 3 秒内开始射击，之后持续射击
constexpr int kNemunoHP = 400;
constexpr int kNemunoDropChancePercent = 60;
constexpr float kNemunoBulletDeathLinger = 1.5f;  // 主人死后弹幕残留时间
constexpr float kNemunoBulletSlowTime = 1.0f;    // 1 秒内减速完成
constexpr float kNemunoBulletSlowFactor = 0.1f;  // 最终速度 = 主角 10%
constexpr float kPlayerHitRadius = 3.0f;
constexpr float kEnemyBulletRadius = 3.5f;       // 与主角子弹半径一致
constexpr int kNemunoAnimFrames = 4;
constexpr float kNemunoFrameX = 12.0f;
constexpr float kNemunoFrameY = 338.0f;
constexpr float kNemunoFrameW = 64.0f;
constexpr float kNemunoFrameH = 96.0f;

constexpr float kBossEnterSpeed = 160.0f;     // BOSS 入场移动速度
constexpr float kBossMoveAmplitude = 180.0f;  // BOSS 左右摆动幅度
constexpr float kBossMoveSpeed = 0.9f;        // BOSS 左右摆动速度
constexpr float kBossBulletSpeed = 165.0f;    // BOSS 弹幕速度
constexpr int kBossFanBullets = 5;            // 自机狙扇形弹数量
constexpr float kBossFanSpreadDegrees = 44.0f;
constexpr int kBossRingBullets = 18;          // 环形弹数量
constexpr float kBossRingRotateStep = 0.35f;  // 每轮环形弹的旋转偏移
constexpr float kBossHitRadius = 34.0f;       // BOSS 受击半径
constexpr float kBossDrawScale = 1.8f;        // BOSS 绘制缩放

constexpr int kEnemyAnimFrames = 6;
constexpr float kEnemyDrawScale = 0.5f;  // 绘制尺寸为素材的一半
constexpr float kEnemyFrameX = 10.0f;
constexpr float kEnemyFrameY = 35.0f;
constexpr float kEnemyFrameW = 80.0f;
constexpr float kEnemyFrameH = 96.0f;
constexpr float kEnemyContentOffsetX = 34.5f;
constexpr float kEnemyContentOffsetY = 41.0f;

const char* DifficultyName(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "Easy";
        case Difficulty::Normal: return "Normal";
        case Difficulty::Hard: return "Hard";
        case Difficulty::Lunatic: return "Lunatic";
    }
    return "Normal";
}

Color DifficultyColor(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return Color{120, 200, 90, 255};
        case Difficulty::Normal: return Color{85, 155, 235, 255};
        case Difficulty::Hard: return Color{195, 115, 215, 255};
        case Difficulty::Lunatic: return Color{230, 75, 45, 255};
    }
    return WHITE;
}

// 把背景图等比铺满指定区域（多出的部分裁掉）
void DrawCoverInRect(const Texture2D& texture, Rectangle dest) {
    const float scale = std::max(dest.width / texture.width, dest.height / texture.height);
    const float sourceWidth = dest.width / scale;
    const float sourceHeight = dest.height / scale;
    const Rectangle source{(texture.width - sourceWidth) * 0.5f,
                           (texture.height - sourceHeight) * 0.5f, sourceWidth, sourceHeight};
    DrawTexturePro(texture, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

void DrawStar(Vector2 center, float outerRadius, float innerRadius, Color color) {
    Vector2 points[10];
    for (int i = 0; i < 10; ++i) {
        const float angle = -PI / 2.0f + i * PI / 5.0f;
        const float radius = (i % 2 == 0) ? outerRadius : innerRadius;
        points[i] = Vector2{center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius};
    }
    for (int i = 0; i < 10; ++i) {
        DrawTriangle(center, points[(i + 1) % 10], points[i], color);
    }
}

void DrawFpsText(const Font& font) {
    const float width = static_cast<float>(Game::kScreenWidth);
    const float height = static_cast<float>(Game::kScreenHeight);
    const char* text = TextFormat("%i FPS", GetFPS());
    const float textWidth = MeasureTextEx(font, text, 20.0f, 1.0f).x;
    DrawTextEx(font, text, Vector2{width - textWidth - 14.0f, height - 29.0f}, 20.0f, 1.0f,
               Color{225, 220, 215, 235});
}

void DrawRightAligned(const Font& font, const char* text, float rightX, float y, float size,
                      Color color) {
    const float width = MeasureTextEx(font, text, size, 0.5f).x;
    DrawTextEx(font, text, Vector2{rightX - width, y}, size, 0.5f, color);
}

Vector2 LerpVector(Vector2 from, Vector2 to, float t) {
    return Vector2{from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t};
}

float Lerp(float from, float to, float t) {
    return from + (to - from) * t;
}

Vector2 BezierPoint(Vector2 p0, Vector2 p1, Vector2 p2, float t) {
    const float u = 1.0f - t;
    return Vector2{u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x,
                   u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y};
}

}  // namespace

PlayScene::PlayScene(Game& game) : game_(game) {
    playerPosition_ = Vector2{kPlayX + kPlayW * 0.5f - kSpriteW * 0.5f,
                              kPlayY + kPlayH - 80.0f};
    config_ = GetDifficultyConfig(game.GetDifficulty());
    BuildEnemyPaths();
}

void PlayScene::Update() {
    const float dt = std::min(GetFrameTime(), 0.05f);
    elapsedTime_ += dt;

    if (invulnerableTimer_ > 0.0f) {
        invulnerableTimer_ = std::max(0.0f, invulnerableTimer_ - dt);
    }

    // 方向键移动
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

    playerPosition_.x += direction.x * kPlayerSpeed * dt;
    playerPosition_.y += direction.y * kPlayerSpeed * dt;
    playerPosition_.x = std::clamp(playerPosition_.x, kPlayX, kPlayX + kPlayW - kSpriteW);
    playerPosition_.y = std::clamp(playerPosition_.y, kPlayY, kPlayY + kPlayH - kSpriteH);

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
            skillTimer_ = kSkillCooldown;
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

    // Z：按住连续射击
    const bool skillActive = (skillState_ == SkillState::Active);
    const float shotInterval = kBaseShotInterval / (skillActive ? kSkillRateMultiplier : 1.0f);
    if (IsKeyDown(KEY_Z)) {
        shootTimer_ -= dt;
        if (shootTimer_ <= 0.0f) {
            Shoot();
            shootTimer_ = shotInterval;
        }
    } else {
        shootTimer_ = 0.0f;
    }

    // 更新子弹
    for (Bullet& bullet : bullets_) {
        bullet.position.x += bullet.velocity.x * dt;
        bullet.position.y += bullet.velocity.y * dt;
    }
    bullets_.erase(std::remove_if(bullets_.begin(), bullets_.end(),
                                  [](const Bullet& bullet) {
                                      return bullet.position.y < kPlayY - 24.0f ||
                                             bullet.position.y > kPlayY + kPlayH + 24.0f ||
                                             bullet.position.x < kPlayX - 24.0f ||
                                             bullet.position.x > kPlayX + kPlayW + 24.0f;
                                  }),
                   bullets_.end());

    UpdateEnemies(dt);
    UpdateNemuno(dt);
    UpdateBoss(dt);
    UpdateEnemyBullets(dt);
    ResolveBulletHits();
    if (victory_) {
        FinishGame(true);
        return;
    }
    ResolveEnemyBulletHits();
    if (gameOver_) {
        FinishGame(false);
        return;
    }
    UpdateItems(dt);

    if (IsKeyPressed(KEY_ESCAPE)) {
        game_.BackToDifficulty();
    }
}

void PlayScene::FinishGame(bool victory) {
    GameResult result;
    result.victory = victory;
    result.difficulty = game_.GetDifficulty();
    result.elapsedTime = elapsedTime_;
    result.lives = lives_;
    result.power = power_;
    result.defeated = defeated_;
    game_.ShowResult(result);
}

int PlayScene::PowerMode() const {
    return std::min(power_ / kPowerPerMode, kMaxPowerMode - 1);
}

void PlayScene::Shoot() {
    const Vector2 origin{playerPosition_.x + kSpriteW * 0.5f, playerPosition_.y + 14.0f};
    const int mode = PowerMode();

    auto spawnBullet = [this, origin](float angleDegrees, float offsetX) {
        const float radians = angleDegrees * DEG2RAD;
        bullets_.push_back(Bullet{
            Vector2{origin.x + offsetX, origin.y},
            Vector2{std::sin(radians) * kBulletSpeed, -std::cos(radians) * kBulletSpeed},
        });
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
void PlayScene::HitPlayer() {
    if (gameOver_ || invulnerableTimer_ > 0.0f) return;

    power_ = std::max(0, power_ - kPowerLossOnHit);

    --lives_;
    if (lives_ <= 0) {
        lives_ = 0;
        gameOver_ = true;
    } else {
        invulnerableTimer_ = kHitInvulnerableTime;
    }
}

// 两波平行弧线：第一波左上 → 右下，第二波右上 → 左下
void PlayScene::BuildEnemyPaths() {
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

Vector2 PlayScene::PathPosition(int wave, int lane, float distance) const {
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

void PlayScene::UpdateEnemies(float dt) {
    waveClock_ += dt;

    for (int wave = 0; wave < kWaveCount; ++wave) {
        while (enemiesSpawned_[wave] < kEnemyTotal &&
               waveClock_ >= kWaveStartTimes[wave] +
                                 enemiesSpawned_[wave] * kEnemySpawnInterval) {
            Enemy enemy;
            enemy.wave = wave;
            enemy.lane = enemiesSpawned_[wave] % 2;
            enemy.hp = kEnemyHP;
            enemies_.push_back(enemy);
            ++enemiesSpawned_[wave];
        }
    }

    for (Enemy& enemy : enemies_) {
        enemy.distance += kEnemySpeed * dt;
    }

    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
                                  [this](const Enemy& enemy) {
                                      return enemy.distance >=
                                             paths_[enemy.wave][enemy.lane].totalLength;
                                  }),
                   enemies_.end());
}

// Nemuno：从顶边随机位置飞入，落在上方 1/4 区域后随机开始扇形射击
void PlayScene::UpdateNemuno(float dt) {
    for (int wave = 0; wave < kNemunoWaveCount; ++wave) {
        while (nemunoSpawned_[wave] < config_.nemunoPerWave &&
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
                FireNemunoFan(nemuno);
                nemuno.firingStarted = true;
                nemuno.fireCooldown = config_.nemunoFireInterval;
            }
        } else {
            nemuno.fireCooldown -= dt;
            if (nemuno.fireCooldown <= 0.0f) {
                FireNemunoFan(nemuno);
                nemuno.fireCooldown = config_.nemunoFireInterval;
            }
        }
    }
}

void PlayScene::FireNemunoFan(const Nemuno& nemuno) {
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
        enemyBullets_.push_back(bullet);
    }
}

// BOSS：所有 Nemuno 清空后从顶边入场，落位后左右摆动并交替释放两种弹幕
void PlayScene::UpdateBoss(float dt) {
    if (!bossSpawned_) {
        bool allNemunoSpawned = true;
        for (int wave = 0; wave < kNemunoWaveCount; ++wave) {
            if (nemunoSpawned_[wave] < config_.nemunoPerWave) {
                allNemunoSpawned = false;
                break;
            }
        }
        if (allNemunoSpawned && nemuno_.empty() && enemies_.empty()) {
            const float centerX = kPlayX + kPlayW * 0.5f;
            boss_ = Boss{};
            boss_.position = Vector2{centerX, kPlayY - 70.0f};
            boss_.target = Vector2{centerX, kPlayY + 130.0f};
            boss_.hp = config_.bossHP;
            boss_.maxHp = config_.bossHP;
            boss_.fireCooldown = 1.2f;
            bossSpawned_ = true;
            enemyBullets_.clear();  // 清掉上一阶段残留弹幕，避免入场时被偷袭
        }
        return;
    }

    if (boss_.hp <= 0) return;

    if (!boss_.arrived) {
        const float dx = boss_.target.x - boss_.position.x;
        const float dy = boss_.target.y - boss_.position.y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        const float step = kBossEnterSpeed * dt;

        if (distance <= step || distance < 0.001f) {
            boss_.position = boss_.target;
            boss_.arrived = true;
        } else {
            boss_.position.x += dx / distance * step;
            boss_.position.y += dy / distance * step;
        }
        return;  // 入场过程中不开火
    }

    boss_.moveTime += dt;
    const float centerX = kPlayX + kPlayW * 0.5f;
    boss_.position.x = centerX + std::sin(boss_.moveTime * kBossMoveSpeed) * kBossMoveAmplitude;
    boss_.position.y = boss_.target.y + std::sin(boss_.moveTime * 1.7f) * 10.0f;

    boss_.fireCooldown -= dt;
    if (boss_.fireCooldown <= 0.0f) {
        FireBossPattern();
        boss_.fireCooldown = config_.bossFireInterval;
    }
}

void PlayScene::FireBossPattern() {
    const Vector2 origin{boss_.position.x, boss_.position.y + 16.0f};
    ++boss_.patternIndex;

    auto spawnBullet = [this, origin](float angleRadians, float speed) {
        EnemyBullet bullet;
        bullet.position = origin;
        bullet.direction = Vector2{std::cos(angleRadians), std::sin(angleRadians)};
        bullet.speed = speed;
        bullet.constantSpeed = true;
        enemyBullets_.push_back(bullet);
    };

    if (boss_.patternIndex % 2 == 1) {
        // 弹幕一：朝玩家方向的 5 向扇形自机狙
        const Vector2 playerCenter{playerPosition_.x + kSpriteW * 0.5f,
                                   playerPosition_.y + kSpriteH * 0.5f};
        const float baseAngle = std::atan2(playerCenter.y - origin.y, playerCenter.x - origin.x);
        for (int i = 0; i < kBossFanBullets; ++i) {
            const float t = static_cast<float>(i) / (kBossFanBullets - 1);
            const float offset = (t - 0.5f) * kBossFanSpreadDegrees * DEG2RAD;
            spawnBullet(baseAngle + offset, kBossBulletSpeed * 1.15f);
        }
    } else {
        // 弹幕二：环形扩散，每轮略微旋转
        for (int i = 0; i < kBossRingBullets; ++i) {
            const float angle = boss_.ringOffset + i * 2.0f * PI / kBossRingBullets;
            spawnBullet(angle, kBossBulletSpeed);
        }
        boss_.ringOffset += kBossRingRotateStep;
    }
}

void PlayScene::UpdateEnemyBullets(float dt) {
    for (EnemyBullet& bullet : enemyBullets_) {
        bullet.age += dt;
        if (bullet.expireTimer >= 0.0f) {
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
    }

    enemyBullets_.erase(
        std::remove_if(enemyBullets_.begin(), enemyBullets_.end(),
                       [](const EnemyBullet& bullet) {
                           const bool expired = bullet.expireTimer >= 0.0f &&
                                                bullet.expireTimer <= 0.0f;
                           return expired || bullet.position.x < kPlayX - 24.0f ||
                                  bullet.position.x > kPlayX + kPlayW + 24.0f ||
                                  bullet.position.y < kPlayY - 24.0f ||
                                  bullet.position.y > kPlayY + kPlayH + 24.0f;
                       }),
        enemyBullets_.end());
}

void PlayScene::ResolveEnemyBulletHits() {
    if (gameOver_ || invulnerableTimer_ > 0.0f) return;

    const Vector2 playerCenter{playerPosition_.x + kSpriteW * 0.5f,
                               playerPosition_.y + kSpriteH * 0.5f};
    const float hitRadius = kPlayerHitRadius + kEnemyBulletRadius;

    for (auto bulletIt = enemyBullets_.begin(); bulletIt != enemyBullets_.end();) {
        const float dx = bulletIt->position.x - playerCenter.x;
        const float dy = bulletIt->position.y - playerCenter.y;

        if (dx * dx + dy * dy <= hitRadius * hitRadius) {
            HitPlayer();
            bulletIt = enemyBullets_.erase(bulletIt);
        } else {
            ++bulletIt;
        }
    }
}

void PlayScene::UpdateItems(float dt) {
    const Vector2 playerCenter{playerPosition_.x + kSpriteW * 0.5f,
                               playerPosition_.y + kSpriteH * 0.5f};

    for (auto itemIt = items_.begin(); itemIt != items_.end();) {
        itemIt->position.y += kItemFallSpeed * dt;

        const float dx = itemIt->position.x - playerCenter.x;
        const float dy = itemIt->position.y - playerCenter.y;
        if (dx * dx + dy * dy <= kItemPickupRadius * kItemPickupRadius) {
            power_ = std::min(kMaxPower, power_ + kPowerPerItem);
            itemIt = items_.erase(itemIt);
        } else {
            ++itemIt;
        }
    }

    items_.erase(std::remove_if(items_.begin(), items_.end(),
                                [](const Item& item) {
                                    return item.position.y > kPlayY + kPlayH + 16.0f;
                                }),
                 items_.end());
}

void PlayScene::ResolveBulletHits() {
    for (auto bulletIt = bullets_.begin(); bulletIt != bullets_.end();) {
        bool consumed = false;

        for (Enemy& enemy : enemies_) {
            if (enemy.hp <= 0) continue;

            const Vector2 center = PathPosition(enemy.wave, enemy.lane, enemy.distance);
            const float dx = bulletIt->position.x - center.x;
            const float dy = bulletIt->position.y - center.y;
            const float hitRadius = kEnemyHitRadius + kBulletHitRadius;

            if (dx * dx + dy * dy <= hitRadius * hitRadius) {
                enemy.hp -= kBulletDamage;
                consumed = true;

                if (enemy.hp <= 0) {
                    ++defeated_;
                    if (GetRandomValue(0, 99) < kDropChancePercent) {
                        items_.push_back(Item{center});
                    }
                }
                break;
            }
        }

        if (!consumed) {
            for (Nemuno& nemuno : nemuno_) {
                if (nemuno.hp <= 0) continue;

                const float dx = bulletIt->position.x - nemuno.position.x;
                const float dy = bulletIt->position.y - nemuno.position.y;
                const float hitRadius = kEnemyHitRadius + kBulletHitRadius;

                if (dx * dx + dy * dy <= hitRadius * hitRadius) {
                    nemuno.hp -= kBulletDamage;
                    consumed = true;

                    if (nemuno.hp <= 0) {
                        ++defeated_;
                        if (GetRandomValue(0, 99) < kNemunoDropChancePercent) {
                            items_.push_back(Item{nemuno.position});
                        }
                        // 主人死亡后，其弹幕 1.5 秒后消失
                        for (EnemyBullet& enemyBullet : enemyBullets_) {
                            if (enemyBullet.ownerId == nemuno.id) {
                                enemyBullet.expireTimer = kNemunoBulletDeathLinger;
                            }
                        }
                    }
                    break;
                }
            }
        }

        // BOSS 受击判定
        if (!consumed && bossSpawned_ && boss_.hp > 0 && !victory_) {
            const float dx = bulletIt->position.x - boss_.position.x;
            const float dy = bulletIt->position.y - boss_.position.y;
            const float hitRadius = kBossHitRadius + kBulletHitRadius;

            if (dx * dx + dy * dy <= hitRadius * hitRadius) {
                boss_.hp -= kBulletDamage;
                consumed = true;

                if (boss_.hp <= 0) {
                    boss_.hp = 0;
                    ++defeated_;
                    victory_ = true;
                }
            }
        }

        if (consumed) {
            bulletIt = bullets_.erase(bulletIt);
        } else {
            ++bulletIt;
        }
    }

    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
                                  [](const Enemy& enemy) { return enemy.hp <= 0; }),
                   enemies_.end());

    nemuno_.erase(std::remove_if(nemuno_.begin(), nemuno_.end(),
                                 [](const Nemuno& nemuno) { return nemuno.hp <= 0; }),
                  nemuno_.end());
}

void PlayScene::DrawEnemies() {
    const Texture2D& sheet = game_.EnemySheet();
    const int frame = static_cast<int>(GetTime() * 8.0) % kEnemyAnimFrames;
    const Rectangle source{kEnemyFrameX + frame * kEnemyFrameW, kEnemyFrameY, kEnemyFrameW,
                           kEnemyFrameH};

    for (const Enemy& enemy : enemies_) {
        const Vector2 center = PathPosition(enemy.wave, enemy.lane, enemy.distance);
        const Rectangle dest{center.x - kEnemyContentOffsetX * kEnemyDrawScale,
                             center.y - kEnemyContentOffsetY * kEnemyDrawScale,
                             kEnemyFrameW * kEnemyDrawScale, kEnemyFrameH * kEnemyDrawScale};
        DrawTexturePro(sheet, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    }
}

void PlayScene::DrawNemuno() {
    const Texture2D& sheet = game_.EnemySheet();
    const int frame = static_cast<int>(GetTime() * 7.0) % kNemunoAnimFrames;
    const Rectangle source{kNemunoFrameX + frame * kNemunoFrameW, kNemunoFrameY,
                           kNemunoFrameW, kNemunoFrameH};

    for (const Nemuno& nemuno : nemuno_) {
        const Rectangle dest{nemuno.position.x - 25.5f * kEnemyDrawScale,
                             nemuno.position.y - 38.0f * kEnemyDrawScale,
                             kNemunoFrameW * kEnemyDrawScale,
                             kNemunoFrameH * kEnemyDrawScale};
        DrawTexturePro(sheet, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    }
}

void PlayScene::DrawBoss() {
    if (!bossSpawned_ || boss_.hp <= 0) return;

    const Texture2D& sheet = game_.EnemySheet();
    const int frame = static_cast<int>(GetTime() * 7.0) % kNemunoAnimFrames;
    const Rectangle source{kNemunoFrameX + frame * kNemunoFrameW, kNemunoFrameY,
                           kNemunoFrameW, kNemunoFrameH};
    const Rectangle dest{boss_.position.x - 25.5f * kBossDrawScale,
                        boss_.position.y - 38.0f * kBossDrawScale,
                        kNemunoFrameW * kBossDrawScale,
                        kNemunoFrameH * kBossDrawScale};
    DrawTexturePro(sheet, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

void PlayScene::DrawEnemyBullets() {
    for (const EnemyBullet& bullet : enemyBullets_) {
        DrawCircleGradient(static_cast<int>(bullet.position.x), static_cast<int>(bullet.position.y),
                           8.0f, Color{170, 255, 170, 210}, Color{0, 220, 80, 0});
        DrawCircle(bullet.position.x, bullet.position.y, kEnemyBulletRadius,
                   Color{210, 255, 210, 255});
    }
}

void PlayScene::DrawItems() {
    const Font& font = game_.UIFont();
    const float letterSize = 12.0f;
    const Vector2 letterBox = MeasureTextEx(font, "P", letterSize, 0.5f);

    for (const Item& item : items_) {
        const Rectangle box{item.position.x - 8.0f, item.position.y - 8.0f, 16.0f, 16.0f};
        DrawRectangleRec(box, Color{200, 45, 45, 255});
        DrawRectangleLinesEx(box, 1.0f, Color{255, 200, 190, 255});
        DrawTextEx(font, "P",
                   Vector2{item.position.x - letterBox.x * 0.5f,
                           item.position.y - letterBox.y * 0.5f},
                   letterSize, 0.5f, WHITE);
    }
}

void PlayScene::Draw() {
    ClearBackground(Color{10, 9, 12, 255});
    const Font& font = game_.UIFont();

    // 弹幕区背景
    DrawCoverInRect(game_.LevelBackground(), Rectangle{kPlayX, kPlayY, kPlayW, kPlayH});

    BeginScissorMode(static_cast<int>(kPlayX), static_cast<int>(kPlayY),
                     static_cast<int>(kPlayW), static_cast<int>(kPlayH));

    DrawItems();
    DrawEnemies();
    DrawNemuno();
    DrawBoss();
    DrawEnemyBullets();

    // 玩家子弹
    for (const Bullet& bullet : bullets_) {
        DrawCircleGradient(static_cast<int>(bullet.position.x), static_cast<int>(bullet.position.y),
                           8.0f, Color{255, 190, 160, 210}, Color{255, 80, 60, 0});
        DrawCircle(bullet.position.x, bullet.position.y, 3.5f, Color{255, 245, 235, 255});
    }

    // 主角（受击后短暂闪烁）
    const bool playerVisible =
        (invulnerableTimer_ <= 0.0f) || (std::fmod(static_cast<float>(GetTime()), 0.16f) < 0.08f);
    if (playerVisible) {
        const Rectangle source{16.0f + animFrame_ * kSpriteW, 16.0f + animRow_ * kSpriteH, kSpriteW,
                               kSpriteH};
        DrawTexturePro(game_.PlayerSheet(), source,
                       Rectangle{playerPosition_.x, playerPosition_.y, kSpriteW, kSpriteH},
                       Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    }

    EndScissorMode();

    // 弹幕区边框
    DrawRectangleLinesEx(Rectangle{kPlayX - 2.0f, kPlayY - 2.0f, kPlayW + 4.0f, kPlayH + 4.0f}, 2.0f,
                         Color{190, 190, 205, 70});

    // BOSS 血条
    if (bossSpawned_ && boss_.hp > 0) {
        const float barWidth = kPlayW - 120.0f;
        const float barX = kPlayX + 60.0f;
        const float barY = kPlayY + 12.0f;
        const float barHeight = 9.0f;
        DrawRectangle(static_cast<int>(barX), static_cast<int>(barY), static_cast<int>(barWidth),
                      static_cast<int>(barHeight), Color{20, 16, 18, 210});
        const float hpFraction =
            static_cast<float>(boss_.hp) / static_cast<float>(std::max(1, boss_.maxHp));
        DrawRectangle(static_cast<int>(barX), static_cast<int>(barY),
                      static_cast<int>(barWidth * hpFraction), static_cast<int>(barHeight),
                      Color{230, 70, 60, 255});
        DrawRectangleLinesEx(
            Rectangle{barX - 1.0f, barY - 1.0f, barWidth + 2.0f, barHeight + 2.0f}, 1.0f,
            Color{255, 255, 255, 70});
        DrawTextEx(font, "BOSS", Vector2{barX, barY + 12.0f}, 14.0f, 0.5f,
                   Color{235, 210, 200, 230});
    }

    // 右侧状态栏
    DrawRectangleGradientV(static_cast<int>(kSidebarX), 0,
                           Game::kScreenWidth - static_cast<int>(kSidebarX), Game::kScreenHeight,
                           Color{58, 55, 62, 255}, Color{24, 22, 27, 255});
    DrawRectangle(static_cast<int>(kSidebarX) - 1, 0, 2, Game::kScreenHeight,
                  Color{160, 155, 170, 45});
    DrawRectangleGradientH(static_cast<int>(kSidebarX), 0, 28, Game::kScreenHeight,
                           Color{0, 0, 0, 90}, Color{0, 0, 0, 0});

    const float labelX = kSidebarX + 24.0f;
    const float valueRight = Game::kScreenWidth - 24.0f;
    const float textSize = 21.0f;

    const Color labelColor{225, 220, 215, 235};
    const Color valueColor{240, 236, 230, 255};

    DrawTextEx(font, "HiScore", Vector2{labelX, 54.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, TextFormat("%09i", 1000000), valueRight, 54.0f, textSize, valueColor);

    DrawTextEx(font, "Score", Vector2{labelX, 96.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, TextFormat("%09i", 0), valueRight, 96.0f, textSize, valueColor);

    DrawTextEx(font, "Player", Vector2{labelX, 160.0f}, textSize, 0.5f, labelColor);
    for (int i = 0; i < kMaxLives; ++i) {
        const Color starColor = (i < lives_) ? Color{210, 60, 55, 255} : Color{80, 50, 50, 255};
        DrawStar(Vector2{labelX + 98.0f + i * 26.0f, 172.0f}, 9.0f, 4.0f, starColor);
    }

    DrawTextEx(font, "Bomb", Vector2{labelX, 196.0f}, textSize, 0.5f, labelColor);
    for (int i = 0; i < 3; ++i) {
        DrawStar(Vector2{labelX + 98.0f + i * 26.0f, 208.0f}, 9.0f, 4.0f, Color{90, 190, 80, 255});
    }

    DrawTextEx(font, "Power", Vector2{labelX, 254.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, TextFormat("%i", power_), valueRight, 254.0f, textSize, valueColor);

    DrawTextEx(font, "Graze", Vector2{labelX, 288.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, "0", valueRight, 288.0f, textSize, valueColor);

    DrawTextEx(font, "Point", Vector2{labelX, 322.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, "0", valueRight, 322.0f, textSize, valueColor);

    const Difficulty difficulty = game_.GetDifficulty();
    DrawTextEx(font, "Difficulty", Vector2{labelX, 378.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, DifficultyName(difficulty), valueRight, 378.0f, textSize,
                     DifficultyColor(difficulty));

    DrawTextEx(font, "Skill", Vector2{labelX, 412.0f}, textSize, 0.5f, labelColor);

    const bool skillActive = (skillState_ == SkillState::Active);
    const bool skillCooldown = (skillState_ == SkillState::Cooldown);
    const char* skillText = "READY";
    Color skillColor{120, 210, 120, 255};
    if (skillActive) {
        skillText = TextFormat("ACTIVE %.1fs", skillTimer_);
        skillColor = Color{255, 210, 90, 255};
    } else if (skillCooldown) {
        skillText = TextFormat("CD %is", static_cast<int>(std::ceil(skillTimer_)));
        skillColor = Color{190, 150, 130, 255};
    }
    DrawRightAligned(font, skillText, valueRight, 412.0f, textSize, skillColor);

    // 技能剩余时间条
    const float skillBarY = 444.0f;
    const float skillBarWidth = valueRight - labelX;
    const float skillBarHeight = 6.0f;
    DrawRectangle(labelX, skillBarY, skillBarWidth, skillBarHeight, Color{18, 16, 20, 255});

    float skillFraction = 1.0f;
    Color skillBarColor{90, 190, 80, 255};
    if (skillActive) {
        skillFraction = skillTimer_ / kSkillDuration;
        skillBarColor = Color{255, 200, 90, 255};
    } else if (skillCooldown) {
        skillFraction = skillTimer_ / kSkillCooldown;
        skillBarColor = Color{170, 130, 105, 255};
    }
    DrawRectangle(labelX, skillBarY, skillBarWidth * skillFraction, skillBarHeight, skillBarColor);
    DrawRectangleLinesEx(Rectangle{labelX - 1.0f, skillBarY - 1.0f, skillBarWidth + 2.0f,
                                   skillBarHeight + 2.0f},
                         1.0f, Color{255, 255, 255, 45});

    // 操作提示
    const float hintSize = 15.0f;
    const Color hintColor{175, 170, 165, 220};
    DrawTextEx(font, "ARROWS : MOVE", Vector2{labelX, 596.0f}, hintSize, 0.5f, hintColor);
    DrawTextEx(font, "Z      : SHOOT", Vector2{labelX, 620.0f}, hintSize, 0.5f, hintColor);
    DrawTextEx(font, "X      : SKILL +50% RATE", Vector2{labelX, 644.0f}, hintSize, 0.5f, hintColor);
    DrawTextEx(font, "ESC    : BACK", Vector2{labelX, 668.0f}, hintSize, 0.5f, hintColor);

    DrawFpsText(font);
}
