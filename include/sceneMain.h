#pragma once

#include "scene.h"

class Game;

// 标题画面：显示标题图，按任意键进入菜单
class TitleScene : public Scene {
public:
    explicit TitleScene(Game& game);

    void Update() override;
    void Draw() override;

private:
    Game& game_;
    float time_ = 0.0f;
};

// 主菜单：从右下方弹出选项，可上下选择
class MenuScene : public Scene {
public:
    explicit MenuScene(Game& game);

    void Update() override;
    void Draw() override;

private:
    Game& game_;
    float appearTime_ = 0.0f;
    int selected_ = 0;
};

// 难度选择：Start 进入后显示 Easy / Normal / Hard / Lunatic
class DifficultyScene : public Scene {
public:
    explicit DifficultyScene(Game& game);

    void Update() override;
    void Draw() override;

private:
    Game& game_;
    int selected_ = 0;  // 默认选中 Easy（Normal/Hard 已锁定）
};
