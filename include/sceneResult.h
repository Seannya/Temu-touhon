#pragma once

#include "scene.h"

class Game;

// 结算画面：显示 GAME CLEAR / GAME OVER 及本局数据，可重试或返回难度选择
class ResultScene : public Scene {
public:
    explicit ResultScene(Game& game);

    void Update() override;
    void Draw() override;

private:
    Game& game_;
    float appearTime_ = 0.0f;
};
