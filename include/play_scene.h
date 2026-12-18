#pragma once

#include <vector>

#include "raylib.h"

#include "boss.h"
#include "bullet_pool.h"
#include "difficultyConfig.h"
#include "enemy.h"
#include "player.h"
#include "scene.h"

class Game;

// 游戏主界面（编排层）：左侧 600×688 弹幕区 + 右侧状态栏。
// 负责输入流转、各子系统调度、碰撞与计分、道具、暂停与结算；
// 具体玩法逻辑分布到 bullet_pool / player / enemy / boss / hud 模块。
class PlayScene : public Scene {
public:
    explicit PlayScene(Game& game);

    void Update() override;
    void Draw() override;

private:
    struct Item {
        Vector2 position;
    };

    void UpdatePauseMenu();
    void UpdateItems(float dt);
    void ResolveBulletHits();
    void ResolveEnemyBulletHits();
    void FinishGame(bool victory);
    void DrawItems() const;

    Game& game_;
    DifficultyConfig config_{};

    BulletPool bulletPool_;
    Player player_;
    EnemyManager enemyManager_;
    Boss boss_;

    std::vector<Item> items_;
    bool gameOver_ = false;
    bool victory_ = false;
    float elapsedTime_ = 0.0f;
    int defeated_ = 0;
    int score_ = 0;          // 本局得分
    int graze_ = 0;          // 擦弹次数（敌弹贴近玩家但未命中）
    int itemsCollected_ = 0; // 拾取的 P 道具数量
    bool paused_ = false;
    int pauseSelected_ = 0;
};