#include "play_scene.h"

#include <algorithm>
#include <cmath>

#include "game.h"
#include "hud.h"
#include "play_constants.h"

namespace {

constexpr float kItemFallSpeed = kBasePlayerSpeed * 0.8f;  // 掉落物下落 = 原主角速度的 80%
constexpr float kItemPickupRadius = 22.0f;
constexpr int kDropChancePercent = 40;
constexpr int kNemunoDropChancePercent = 60;
constexpr float kNemunoBulletDeathLinger = 1.5f;  // 主人死后弹幕残留时间

// 计分规则与擦弹判定
constexpr int kScoreSmallEnemy = 500;
constexpr int kScoreNemuno = 2000;
constexpr int kScoreBoss = 10000;
constexpr int kScorePowerItem = 100;
constexpr int kScoreGraze = 10;
constexpr float kGrazeRadius = 18.0f;  // 擦弹判定半径（相对玩家中心，像素）

// 把背景图等比铺满指定区域（多出的部分裁掉）
void DrawCoverInRect(const Texture2D& texture, Rectangle dest) {
    const float scale = std::max(dest.width / texture.width, dest.height / texture.height);
    const float sourceWidth = dest.width / scale;
    const float sourceHeight = dest.height / scale;
    const Rectangle source{(texture.width - sourceWidth) * 0.5f,
                           (texture.height - sourceHeight) * 0.5f, sourceWidth, sourceHeight};
    DrawTexturePro(texture, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

}  // namespace

PlayScene::PlayScene(Game& game) : game_(game) {
    config_ = GetDifficultyConfig(game.GetDifficulty());
}

// ============================================================
// 更新：暂停 → 玩家/子弹 → 敌人/BOSS → 碰撞 → 道具 → 结算检查
// ============================================================

void PlayScene::Update() {
    // 暂停中：冻结全部玩法计时，只处理暂停菜单
    if (paused_) {
        UpdatePauseMenu();
        return;
    }

    const float dt = std::min(GetFrameTime(), 0.05f);
    elapsedTime_ += dt;

    player_.Update(dt, bulletPool_);
    bulletPool_.UpdatePlayer(dt);

    const Vector2 playerCenter = player_.Center();
    enemyManager_.Update(dt, bulletPool_, playerCenter, config_);

    // 所有小怪与 Nemuno 清空后 BOSS 入场（入场当帧不移动，与原逻辑一致）
    if (!boss_.Spawned()) {
        if (enemyManager_.Empty() && enemyManager_.AllNemunoSpawned(config_)) {
            boss_.Spawn(config_);
            bulletPool_.ClearEnemy();  // 清掉上一阶段残留弹幕，避免入场时被偷袭
        }
    } else {
        boss_.Update(dt, bulletPool_, playerCenter, config_);
    }

    bulletPool_.UpdateEnemy(dt);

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
    game_.UpdateHiScore(score_);

    if (IsKeyPressed(KEY_ESCAPE)) {
        paused_ = true;
        pauseSelected_ = 0;
    }
}

void PlayScene::UpdatePauseMenu() {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        pauseSelected_ = (pauseSelected_ - 1 + kPauseItemCount) % kPauseItemCount;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        pauseSelected_ = (pauseSelected_ + 1) % kPauseItemCount;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        paused_ = false;
        return;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE) ||
        IsKeyPressed(KEY_Z)) {
        switch (pauseSelected_) {
            case 0:  // RESUME
                paused_ = false;
                break;
            case 1:  // RESTART
                game_.StartPlay();
                break;
            case 2:  // BACK TO DIFFICULTY
                game_.BackToDifficulty();
                break;
            default:  // QUIT GAME
                game_.RequestExit();
                break;
        }
    }
}

// ============================================================
// 碰撞判定
// ============================================================

void PlayScene::ResolveBulletHits() {
    for (int bulletIndex = 0; bulletIndex < bulletPool_.PlayerCount();) {
        const PlayerBullet& bullet = bulletPool_.PlayerAt(bulletIndex);
        bool consumed = false;

        // 玩家子弹 × eternity 小怪
        for (Enemy& enemy : enemyManager_.Enemies()) {
            if (enemy.hp <= 0) continue;

            const Vector2 center = enemyManager_.EnemyPosition(enemy);
            const float dx = bullet.position.x - center.x;
            const float dy = bullet.position.y - center.y;
            const float hitRadius = kEnemyHitRadius + kBulletHitRadius;

            if (dx * dx + dy * dy <= hitRadius * hitRadius) {
                enemy.hp -= kBulletDamage;
                consumed = true;

                if (enemy.hp <= 0) {
                    ++defeated_;
                    score_ += kScoreSmallEnemy;
                    if (GetRandomValue(0, 99) < kDropChancePercent) {
                        items_.push_back(Item{center});
                    }
                }
                break;
            }
        }

        // 玩家子弹 × Nemuno
        if (!consumed) {
            for (Nemuno& nemuno : enemyManager_.Nemunos()) {
                if (nemuno.hp <= 0) continue;

                const float dx = bullet.position.x - nemuno.position.x;
                const float dy = bullet.position.y - nemuno.position.y;
                const float hitRadius = kEnemyHitRadius + kBulletHitRadius;

                if (dx * dx + dy * dy <= hitRadius * hitRadius) {
                    nemuno.hp -= kBulletDamage;
                    consumed = true;

                    if (nemuno.hp <= 0) {
                        ++defeated_;
                        score_ += kScoreNemuno;
                        if (GetRandomValue(0, 99) < kNemunoDropChancePercent) {
                            items_.push_back(Item{nemuno.position});
                        }
                        // 主人死亡后，其弹幕 1.5 秒后消失
                        bulletPool_.ExpireOwnerBullets(nemuno.id, kNemunoBulletDeathLinger);
                    }
                    break;
                }
            }
        }

        // 玩家子弹 × BOSS
        if (!consumed && boss_.Alive() && !victory_) {
            if (boss_.Hit(bullet.position, kBulletHitRadius)) {
                consumed = true;
                if (!boss_.Alive()) {
                    ++defeated_;
                    score_ += kScoreBoss;
                    victory_ = true;
                }
            }
        }

        if (consumed) {
            bulletPool_.RemovePlayerAt(bulletIndex);  // 交换删除：原地继续检查换过来的弹
        } else {
            ++bulletIndex;
        }
    }

    enemyManager_.RemoveDead();
}

void PlayScene::ResolveEnemyBulletHits() {
    if (gameOver_ || !player_.Vulnerable()) return;

    const Vector2 playerCenter = player_.Center();
    const float hitRadius = kPlayerHitRadius + kEnemyBulletRadius;

    for (int i = 0; i < bulletPool_.EnemyCount();) {
        EnemyBullet& bullet = bulletPool_.EnemyAt(i);
        const float dx = bullet.position.x - playerCenter.x;
        const float dy = bullet.position.y - playerCenter.y;
        const float distSq = dx * dx + dy * dy;

        if (distSq <= hitRadius * hitRadius) {
            player_.TakeHit();
            if (!player_.Alive()) gameOver_ = true;
            bulletPool_.RemoveEnemyAt(i);  // 交换删除：不前进
        } else {
            // 擦弹：敌弹进入玩家周围一定范围但未命中，每发只计一次
            if (!bullet.grazed && distSq <= kGrazeRadius * kGrazeRadius) {
                bullet.grazed = true;
                ++graze_;
                score_ += kScoreGraze;
            }
            ++i;
        }
    }
}

// ============================================================
// 道具与结算
// ============================================================

void PlayScene::UpdateItems(float dt) {
    const Vector2 playerCenter = player_.Center();

    for (auto itemIt = items_.begin(); itemIt != items_.end();) {
        itemIt->position.y += kItemFallSpeed * dt;

        const float dx = itemIt->position.x - playerCenter.x;
        const float dy = itemIt->position.y - playerCenter.y;
        if (dx * dx + dy * dy <= kItemPickupRadius * kItemPickupRadius) {
            player_.CollectPowerItem();
            ++itemsCollected_;
            score_ += kScorePowerItem;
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

void PlayScene::FinishGame(bool victory) {
    game_.UpdateHiScore(score_);
    GameResult result;
    result.victory = victory;
    result.difficulty = game_.GetDifficulty();
    result.elapsedTime = elapsedTime_;
    result.lives = player_.Lives();
    result.power = player_.Power();
    result.defeated = defeated_;
    game_.ShowResult(result);
}

// ============================================================
// 绘制
// ============================================================

void PlayScene::DrawItems() const {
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
    enemyManager_.Draw(game_.EnemySheet());
    boss_.Draw(game_.EnemySheet());
    bulletPool_.DrawEnemy();
    bulletPool_.DrawPlayer();
    player_.Draw(game_.PlayerSheet());

    EndScissorMode();

    // 弹幕区边框
    DrawRectangleLinesEx(Rectangle{kPlayX - 2.0f, kPlayY - 2.0f, kPlayW + 4.0f, kPlayH + 4.0f},
                         2.0f, Color{190, 190, 205, 70});

    // 右侧状态栏 + BOSS 血条
    HudState hud;
    hud.hiScore = game_.HiScore();
    hud.score = score_;
    hud.lives = player_.Lives();
    hud.maxLives = Player::kMaxLives;
    hud.power = player_.Power();
    hud.graze = graze_;
    hud.items = itemsCollected_;
    hud.difficulty = game_.GetDifficulty();
    hud.skillActive = (player_.GetSkillState() == Player::SkillState::Active);
    hud.skillCooldown = (player_.GetSkillState() == Player::SkillState::Cooldown);
    hud.skillTimer = player_.SkillTimer();
    hud.skillDuration = Player::kSkillDuration;
    hud.skillCooldownTotal = Player::kSkillCooldownTotal;
    hud.bossVisible = boss_.Spawned() && boss_.Alive();
    hud.bossHpFraction = boss_.HpFraction();
    DrawPlayHud(font, hud);

    if (paused_) {
        DrawPauseOverlay(font, pauseSelected_);
    }
}