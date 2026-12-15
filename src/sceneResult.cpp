#include "sceneResult.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "game.h"

namespace {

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

void DrawOutlinedText(const Font& font, const char* text, Vector2 position, float fontSize,
                      float spacing, Color fill, Color outline, float thickness, float alpha) {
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

float EaseOutCubic(float t) {
    const float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

void DrawFpsCounter(const Font& font) {
    const int width = Game::kScreenWidth;
    const int height = Game::kScreenHeight;
    const char* text = TextFormat("%i FPS", GetFPS());
    const float fontSize = 20.0f;
    const float textWidth = MeasureTextEx(font, text, fontSize, 1.0f).x;
    DrawTextEx(font, text,
               Vector2{static_cast<float>(width) - textWidth - 14.0f,
                       static_cast<float>(height) - 29.0f},
               fontSize, 1.0f, Color{235, 225, 220, 255});
}

}  // namespace

ResultScene::ResultScene(Game& game) : game_(game) {}

void ResultScene::Update() {
    appearTime_ += GetFrameTime();

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE)) {
        game_.StartPlay();
    } else if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_X)) {
        game_.BackToDifficulty();
    }
}

void ResultScene::Draw() {
    const Font& font = game_.UIFont();
    const GameResult& result = game_.LastResult();

    DrawBackgroundCover(game_.LevelBackground());
    DrawRectangle(0, 0, Game::kScreenWidth, Game::kScreenHeight, Color{6, 5, 8, 170});

    const float t = EaseOutCubic(std::min(appearTime_ / 0.35f, 1.0f));

    const float panelW = 620.0f;
    const float panelH = 470.0f;
    const float panelX = (static_cast<float>(Game::kScreenWidth) - panelW) * 0.5f;
    const float panelY = 118.0f + (1.0f - t) * 24.0f;
    const Color accent = result.victory ? Color{255, 210, 100, 255} : Color{228, 72, 62, 255};

    // 面板
    DrawRectangleRounded(Rectangle{panelX, panelY, panelW, panelH}, 0.06f, 12,
                         Fade(Color{20, 18, 24, 255}, 0.92f * t));
    DrawRectangleRoundedLines(Rectangle{panelX, panelY, panelW, panelH}, 0.06f, 12, 2.0f,
                              Fade(accent, 0.75f * t));

    // 标题
    const char* title = result.victory ? "GAME CLEAR" : "GAME OVER";
    const float titleSize = 62.0f;
    const float titleWidth = MeasureTextEx(font, title, titleSize, 1.5f).x;
    DrawOutlinedText(font, title,
                     Vector2{(static_cast<float>(Game::kScreenWidth) - titleWidth) * 0.5f,
                             panelY + 34.0f},
                     titleSize, 1.5f, accent, Color{12, 6, 4, 255}, 2.5f, t);

    // 分隔线
    DrawRectangle(static_cast<int>(panelX + 60.0f), static_cast<int>(panelY + 128.0f),
                  static_cast<int>(panelW - 120.0f), 1, Fade(Color{255, 255, 255, 60}, t));

    // 本局数据
    const float labelX = panelX + 78.0f;
    const float valueRight = panelX + panelW - 78.0f;
    const float rowStartY = panelY + 158.0f;
    const float rowHeight = 46.0f;
    const float rowSize = 24.0f;
    const Color labelColor = Fade(Color{205, 198, 192, 255}, t);
    const Color valueColor = Fade(Color{245, 240, 234, 255}, t);

    const int minutes = static_cast<int>(result.elapsedTime) / 60;
    const float seconds = result.elapsedTime - minutes * 60.0f;

    char timeText[32];
    char livesText[32];
    char powerText[32];
    char defeatedText[32];
    std::snprintf(timeText, sizeof(timeText), "%02d:%05.2f", minutes, seconds);
    std::snprintf(livesText, sizeof(livesText), "%i / 3", result.lives);
    std::snprintf(powerText, sizeof(powerText), "%i / 100", result.power);
    std::snprintf(defeatedText, sizeof(defeatedText), "%i", result.defeated);

    const struct {
        const char* label;
        const char* value;
    } rows[] = {
        {"DIFFICULTY", DifficultyName(result.difficulty)},
        {"TIME", timeText},
        {"PLAYER", livesText},
        {"POWER", powerText},
        {"DEFEATED", defeatedText},
    };
    constexpr int kRowCount = static_cast<int>(sizeof(rows) / sizeof(rows[0]));

    for (int i = 0; i < kRowCount; ++i) {
        const float y = rowStartY + i * rowHeight;
        DrawTextEx(font, rows[i].label, Vector2{labelX, y}, rowSize, 0.5f, labelColor);

        const char* value = rows[i].value;
        const float valueWidth = MeasureTextEx(font, value, rowSize, 0.5f).x;
        const Color color = (i == 0) ? Fade(DifficultyColor(result.difficulty), t) : valueColor;
        DrawTextEx(font, value, Vector2{valueRight - valueWidth, y}, rowSize, 0.5f, color);
    }

    // 操作提示
    const char* retry = "ENTER : RETRY";
    const char* back = "ESC : BACK TO DIFFICULTY";
    const float hintSize = 18.0f;
    const float retryWidth = MeasureTextEx(font, retry, hintSize, 1.0f).x;
    const float backWidth = MeasureTextEx(font, back, hintSize, 1.0f).x;
    const float gap = 44.0f;
    const float totalWidth = retryWidth + gap + backWidth;
    const float hintX = (static_cast<float>(Game::kScreenWidth) - totalWidth) * 0.5f;
    const float hintY = panelY + panelH - 54.0f;

    DrawTextEx(font, retry, Vector2{hintX, hintY}, hintSize, 1.0f,
               Fade(Color{240, 235, 230, 255}, t));
    DrawTextEx(font, back, Vector2{hintX + retryWidth + gap, hintY}, hintSize, 1.0f,
               Fade(Color{195, 190, 185, 235}, t));

    DrawFpsCounter(font);
}
