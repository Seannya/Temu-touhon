#include "sceneMain.h"

#include <algorithm>
#include <cmath>

#include "game.h"

namespace {

constexpr const char* kMenuItems[] = {
    "Start",
    "Extra Start",
    "Practice Start",
    "Replay",
    "Score",
    "Music Room",
    "Option",
    "Quit",
};
constexpr int kMenuItemCount = static_cast<int>(sizeof(kMenuItems) / sizeof(kMenuItems[0]));
constexpr int kQuitIndex = kMenuItemCount - 1;

struct DifficultyOption {
    Difficulty difficulty;
    const char* name;
    const char* description;
    const char* stages;
    Color color;
};

const DifficultyOption kDifficultyOptions[] = {
    {Difficulty::Easy, "Easy", "For those who are not good at STG", "(All 5 Stages)", Color{120, 200, 90, 255}},
    {Difficulty::Normal, "Normal", "A difficulty for ordinary people", "(All 6 Stages)", Color{85, 155, 235, 255}},
    {Difficulty::Hard, "Hard", "Standard arcade STG difficulty", "(All 6 Stages)", Color{195, 115, 215, 255}},
    {Difficulty::Lunatic, "Lunatic", "For people who are a bit strange", "(All 6 Stages)", Color{230, 75, 45, 255}},
};
constexpr int kDifficultyCount = static_cast<int>(sizeof(kDifficultyOptions) / sizeof(kDifficultyOptions[0]));

// 目前只有 Easy 和 Lunatic 可选，Normal / Hard 锁定
bool IsSelectableDifficulty(int index) {
    return index == static_cast<int>(Difficulty::Easy) ||
           index == static_cast<int>(Difficulty::Lunatic);
}

// 背景图等比铺满窗口（多出的部分裁掉，不拉伸变形）
void DrawBackgroundCover(const Texture2D& texture) {
    const float screenWidth = static_cast<float>(Game::kScreenWidth);
    const float screenHeight = static_cast<float>(Game::kScreenHeight);
    const float textureWidth = static_cast<float>(texture.width);
    const float textureHeight = static_cast<float>(texture.height);

    const float scale = std::max(screenWidth / textureWidth, screenHeight / textureHeight);
    const float sourceWidth = screenWidth / scale;
    const float sourceHeight = screenHeight / scale;

    Rectangle source{(textureWidth - sourceWidth) * 0.5f, (textureHeight - sourceHeight) * 0.5f,
                     sourceWidth, sourceHeight};
    Rectangle dest{0.0f, 0.0f, screenWidth, screenHeight};
    DrawTexturePro(texture, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

// 带描边/阴影的文字
void DrawOutlinedText(const Font& font, const char* text, Vector2 position, float fontSize, float spacing,
                      Color fill, Color outline, float thickness, float alpha) {
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) continue;
            DrawTextEx(font, text,
                       Vector2{position.x + dx * thickness, position.y + dy * thickness},
                       fontSize, spacing, Fade(outline, alpha));
        }
    }
    DrawTextEx(font, text, position, fontSize, spacing, Fade(fill, alpha));
}

// 标题画面右下角：遮住背景图里自带的旧帧率字样
void DrawTitleFpsPatch() {
    DrawRectangle(Game::kScreenWidth - 220, Game::kScreenHeight - 38, 220, 38, Color{8, 4, 2, 255});
}

// 右下角帧率显示
void DrawFpsCounter(const Font& font) {
    const int width = Game::kScreenWidth;
    const int height = Game::kScreenHeight;

    const char* text = TextFormat("%i FPS", GetFPS());
    const float fontSize = 20.0f;
    const float textWidth = MeasureTextEx(font, text, fontSize, 1.0f).x;
    DrawTextEx(font, text,
               Vector2{static_cast<float>(width) - textWidth - 14.0f, static_cast<float>(height) - 29.0f},
               fontSize, 1.0f, Color{235, 225, 220, 255});
}

float EaseOutCubic(float t) {
    const float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

}  // namespace

TitleScene::TitleScene(Game& game) : game_(game) {}

void TitleScene::Update() {
    time_ += GetFrameTime();

    if (GetKeyPressed() != 0) {
        game_.StartMenu();
    }
}

void TitleScene::Draw() {
    DrawBackgroundCover(game_.TitleBackground());
    DrawTitleFpsPatch();

    // 呼吸闪烁的提示文字
    const float blink = 0.5f + 0.5f * std::sin(time_ * 3.0f);
    const float alpha = 0.35f + 0.45f * blink;
    DrawOutlinedText(game_.UIFont(), "PRESS ANY KEY",
                     Vector2{24.0f, static_cast<float>(Game::kScreenHeight) - 40.0f},
                     18.0f, 2.0f, Color{240, 225, 215, 255}, BLACK, 1.0f, alpha);

    DrawFpsCounter(game_.UIFont());
}

MenuScene::MenuScene(Game& game) : game_(game) {}

void MenuScene::Update() {
    appearTime_ += GetFrameTime();

    if (IsKeyPressed(KEY_DOWN)) {
        selected_ = (selected_ + 1) % kMenuItemCount;
    }
    if (IsKeyPressed(KEY_UP)) {
        selected_ = (selected_ - 1 + kMenuItemCount) % kMenuItemCount;
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_X)) {
        game_.BackToTitle();
        return;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE) ||
        IsKeyPressed(KEY_Z)) {
        if (selected_ == 0) {
            game_.StartDifficulty();
        } else if (selected_ == kQuitIndex) {
            game_.RequestExit();
        } else {
            // TODO: 进入对应场景（Extra、Practice、Replay 等），当前仅 UI 阶段先不做处理
            TraceLog(LOG_INFO, "Menu item selected: %s", kMenuItems[selected_]);
        }
    }
}

void MenuScene::Draw() {
    DrawBackgroundCover(game_.TitleBackground());
    DrawTitleFpsPatch();

    // 菜单从右下角弹出：淡入 + 向左上滑动
    const float t = EaseOutCubic(std::min(appearTime_ / 0.35f, 1.0f));
    const float offsetX = (1.0f - t) * 70.0f;
    const float offsetY = (1.0f - t) * 90.0f;

    const float baseX = static_cast<float>(Game::kScreenWidth) * 0.68f + offsetX;
    const float baseY = static_cast<float>(Game::kScreenHeight) * 0.455f + offsetY;
    const float lineHeight = 39.0f;
    const float fontSize = 32.0f;

    for (int i = 0; i < kMenuItemCount; ++i) {
        const Vector2 position{baseX, baseY + i * lineHeight};
        const bool selected = (i == selected_);

        if (selected) {
            DrawOutlinedText(game_.UIFont(), kMenuItems[i], position, fontSize, 1.0f,
                             WHITE, Color{230, 30, 30, 255}, 2.5f, t);
        } else {
            DrawOutlinedText(game_.UIFont(), kMenuItems[i], position, fontSize, 1.0f,
                             Color{222, 216, 210, 255}, Color{0, 0, 0, 180}, 1.8f, t);
        }
    }

    DrawFpsCounter(game_.UIFont());
}

DifficultyScene::DifficultyScene(Game& game) : game_(game) {
    const int saved = static_cast<int>(game.GetDifficulty());
    selected_ = IsSelectableDifficulty(saved) ? saved : static_cast<int>(Difficulty::Easy);
}

void DifficultyScene::Update() {
    auto moveSelection = [this](int direction) {
        int next = selected_;
        do {
            next = (next + direction + kDifficultyCount) % kDifficultyCount;
        } while (!IsSelectableDifficulty(next));
        selected_ = next;
    };

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        moveSelection(1);
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        moveSelection(-1);
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_X)) {
        game_.BackToMenu();
        return;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE) ||
        IsKeyPressed(KEY_Z)) {
        if (IsSelectableDifficulty(selected_)) {
            game_.SetDifficulty(kDifficultyOptions[selected_].difficulty);
            game_.StartPlay();
        }
    }
}

void DifficultyScene::Draw() {
    const Font& font = game_.UIFont();
    DrawBackgroundCover(game_.LevelBackground());

    // 标题
    const char* title = "SELECT MODE";
    const float titleSize = 40.0f;
    const float titleWidth = MeasureTextEx(font, title, titleSize, 2.0f).x;
    DrawOutlinedText(font, title,
                     Vector2{(static_cast<float>(Game::kScreenWidth) - titleWidth) * 0.5f, 46.0f},
                     titleSize, 2.0f, Color{235, 75, 50, 255}, Color{30, 4, 2, 255}, 2.0f, 1.0f);

    // 难度卡片
    const float cardWidth = 400.0f;
    const float cardHeight = 108.0f;
    const float cardX = (static_cast<float>(Game::kScreenWidth) - cardWidth) * 0.5f;
    const float cardGap = 22.0f;
    const float firstY = 158.0f;

    for (int i = 0; i < kDifficultyCount; ++i) {
        const DifficultyOption& option = kDifficultyOptions[i];
        const Rectangle card{cardX, firstY + i * (cardHeight + cardGap), cardWidth, cardHeight};
        const bool selectable = IsSelectableDifficulty(i);
        const bool selected = (i == selected_);

        if (!selectable) {
            // 锁定难度：变暗且不可选择
            DrawRectangleRounded(card, 0.12f, 12, Color{46, 42, 41, 155});
            DrawRectangleRoundedLines(card, 0.12f, 12, 1.0f, Color{110, 100, 96, 80});

            DrawOutlinedText(font, option.name, Vector2{card.x + 26.0f, card.y + 12.0f},
                             40.0f, 1.0f, Fade(option.color, 0.30f), Color{15, 4, 3, 200}, 2.2f,
                             1.0f);
            DrawTextEx(font, option.description, Vector2{card.x + 27.0f, card.y + 62.0f},
                       17.0f, 0.5f, Color{140, 135, 130, 170});

            const float stageSize = 16.0f;
            const float stageWidth = MeasureTextEx(font, option.stages, stageSize, 0.5f).x;
            DrawTextEx(font, option.stages,
                       Vector2{card.x + cardWidth - stageWidth - 22.0f,
                               card.y + cardHeight - 30.0f},
                       stageSize, 0.5f, Color{120, 115, 110, 160});

            const char* locked = "LOCKED";
            const float lockedSize = 14.0f;
            const float lockedWidth = MeasureTextEx(font, locked, lockedSize, 0.5f).x;
            DrawTextEx(font, locked,
                       Vector2{card.x + cardWidth - lockedWidth - 22.0f, card.y + 16.0f},
                       lockedSize, 0.5f, Color{175, 82, 78, 220});
            continue;
        }

        if (selected) {
            DrawRectangleRounded(card, 0.12f, 12, Color{246, 244, 240, 242});
            DrawRectangleRoundedLines(card, 0.12f, 12, 2.0f, Color{255, 255, 255, 170});
        } else {
            DrawRectangleRounded(card, 0.12f, 12, Color{72, 66, 63, 165});
            DrawRectangleRoundedLines(card, 0.12f, 12, 1.0f, Color{130, 118, 112, 90});
        }

        DrawOutlinedText(font, option.name, Vector2{card.x + 26.0f, card.y + 12.0f},
                         40.0f, 1.0f, option.color, Color{15, 4, 3, 255}, 2.2f, 1.0f);

        const Color descriptionColor =
            selected ? Color{45, 40, 37, 255} : Color{232, 228, 222, 235};
        DrawTextEx(font, option.description, Vector2{card.x + 27.0f, card.y + 62.0f},
                   17.0f, 0.5f, descriptionColor);

        const float stageSize = 16.0f;
        const float stageWidth = MeasureTextEx(font, option.stages, stageSize, 0.5f).x;
        const Color stageColor = selected ? Color{90, 80, 70, 235} : Color{215, 208, 200, 205};
        DrawTextEx(font, option.stages,
                   Vector2{card.x + cardWidth - stageWidth - 22.0f, card.y + cardHeight - 30.0f},
                   stageSize, 0.5f, stageColor);
    }

    DrawFpsCounter(font);
}
