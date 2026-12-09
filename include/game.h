#pragma once

#include <memory>

#include "raylib.h"

#include "scene.h"

enum class Difficulty {
    Easy = 0,
    Normal = 1,
    Hard = 2,
    Lunatic = 3,
};

// 游戏主类：负责窗口、全局资源与场景切换
class Game {
public:
    static constexpr int kScreenWidth = 960;
    static constexpr int kScreenHeight = 720;

    Game();
    ~Game();

    void Run();

    // 场景切换（延迟到当前帧 Update 结束后执行，避免在场景自己的 Update 中销毁自己）
    void StartMenu();
    void BackToTitle();
    void StartDifficulty();
    void BackToMenu();
    void StartPlay();
    void BackToDifficulty();
    void RequestExit() { exitRequested_ = true; }

    void SetDifficulty(Difficulty difficulty) { difficulty_ = difficulty; }
    Difficulty GetDifficulty() const { return difficulty_; }

    const Texture2D& TitleBackground() const { return titleBackground_; }
    const Texture2D& LevelBackground() const { return levelBackground_; }
    const Texture2D& PlayerSheet() const { return playerSheet_; }
    const Texture2D& EnemySheet() const { return enemySheet_; }
    const Font& UIFont() const { return uiFont_; }

private:
    std::unique_ptr<Scene> scene_;
    std::unique_ptr<Scene> nextScene_;

    Texture2D titleBackground_{};
    Texture2D levelBackground_{};
    Texture2D playerSheet_{};
    Texture2D enemySheet_{};
    Font uiFont_{};
    RenderTexture2D canvas_{};

    Difficulty difficulty_ = Difficulty::Normal;

    bool exitRequested_ = false;
};
