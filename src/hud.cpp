#include "hud.h"

#include <cmath>

#include "play_constants.h"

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

void DrawStar(Vector2 center, float outerRadius, float innerRadius, Color color) {
    Vector2 points[10];
    for (int i = 0; i < 10; ++i) {
        const float angle = -PI / 2.0f + i * PI / 5.0f;
        const float radius = (i % 2 == 0) ? outerRadius : innerRadius;
        points[i] =
            Vector2{center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius};
    }
    for (int i = 0; i < 10; ++i) {
        DrawTriangle(center, points[(i + 1) % 10], points[i], color);
    }
}

void DrawRightAligned(const Font& font, const char* text, float rightX, float y, float size,
                      Color color) {
    const float width = MeasureTextEx(font, text, size, 0.5f).x;
    DrawTextEx(font, text, Vector2{rightX - width, y}, size, 0.5f, color);
}

void DrawFpsText(const Font& font) {
    const float width = static_cast<float>(Game::kScreenWidth);
    const float height = static_cast<float>(Game::kScreenHeight);
    const char* text = TextFormat("%i FPS", GetFPS());
    const float textWidth = MeasureTextEx(font, text, 20.0f, 1.0f).x;
    DrawTextEx(font, text, Vector2{width - textWidth - 14.0f, height - 29.0f}, 20.0f, 1.0f,
               Color{225, 220, 215, 235});
}

void DrawBossHealthBar(const Font& font, float hpFraction) {
    const float barWidth = kPlayW - 120.0f;
    const float barX = kPlayX + 60.0f;
    const float barY = kPlayY + 12.0f;
    const float barHeight = 9.0f;
    DrawRectangle(static_cast<int>(barX), static_cast<int>(barY), static_cast<int>(barWidth),
                  static_cast<int>(barHeight), Color{20, 16, 18, 210});
    DrawRectangle(static_cast<int>(barX), static_cast<int>(barY),
                  static_cast<int>(barWidth * hpFraction), static_cast<int>(barHeight),
                  Color{230, 70, 60, 255});
    DrawRectangleLinesEx(
        Rectangle{barX - 1.0f, barY - 1.0f, barWidth + 2.0f, barHeight + 2.0f}, 1.0f,
        Color{255, 255, 255, 70});
    DrawTextEx(font, "BOSS", Vector2{barX, barY + 12.0f}, 14.0f, 0.5f,
               Color{235, 210, 200, 230});
}

}  // namespace

void DrawPlayHud(const Font& font, const HudState& state) {
    // BOSS 血条
    if (state.bossVisible) {
        DrawBossHealthBar(font, state.bossHpFraction);
    }

    // 右侧状态栏
    DrawRectangleGradientV(static_cast<int>(kSidebarX), 0,
                           Game::kScreenWidth - static_cast<int>(kSidebarX),
                           Game::kScreenHeight,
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
    DrawRightAligned(font, TextFormat("%09i", state.hiScore), valueRight, 54.0f, textSize,
                     valueColor);

    DrawTextEx(font, "Score", Vector2{labelX, 96.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, TextFormat("%09i", state.score), valueRight, 96.0f, textSize,
                     valueColor);

    DrawTextEx(font, "Player", Vector2{labelX, 160.0f}, textSize, 0.5f, labelColor);
    for (int i = 0; i < state.maxLives; ++i) {
        const Color starColor =
            (i < state.lives) ? Color{210, 60, 55, 255} : Color{80, 50, 50, 255};
        DrawStar(Vector2{labelX + 98.0f + i * 26.0f, 172.0f}, 9.0f, 4.0f, starColor);
    }

    DrawTextEx(font, "Power", Vector2{labelX, 254.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, TextFormat("%i", state.power), valueRight, 254.0f, textSize,
                     valueColor);

    DrawTextEx(font, "Graze", Vector2{labelX, 288.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, TextFormat("%i", state.graze), valueRight, 288.0f, textSize,
                     valueColor);

    DrawTextEx(font, "Items", Vector2{labelX, 322.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, TextFormat("%i", state.items), valueRight, 322.0f, textSize,
                     valueColor);

    DrawTextEx(font, "Difficulty", Vector2{labelX, 378.0f}, textSize, 0.5f, labelColor);
    DrawRightAligned(font, DifficultyName(state.difficulty), valueRight, 378.0f, textSize,
                     DifficultyColor(state.difficulty));

    DrawTextEx(font, "Skill", Vector2{labelX, 412.0f}, textSize, 0.5f, labelColor);
    const char* skillText = "READY";
    Color skillColor{120, 210, 120, 255};
    if (state.skillActive) {
        skillText = TextFormat("ACTIVE %.1fs", state.skillTimer);
        skillColor = Color{255, 210, 90, 255};
    } else if (state.skillCooldown) {
        skillText = TextFormat("CD %is", static_cast<int>(std::ceil(state.skillTimer)));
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
    if (state.skillActive && state.skillDuration > 0.0f) {
        skillFraction = state.skillTimer / state.skillDuration;
        skillBarColor = Color{255, 200, 90, 255};
    } else if (state.skillCooldown && state.skillCooldownTotal > 0.0f) {
        skillFraction = state.skillTimer / state.skillCooldownTotal;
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
    DrawTextEx(font, "SPACE/Z: SHOOT", Vector2{labelX, 620.0f}, hintSize, 0.5f, hintColor);
    DrawTextEx(font, "X      : SKILL +50% RATE", Vector2{labelX, 644.0f}, hintSize, 0.5f,
               hintColor);
    DrawTextEx(font, "ESC    : PAUSE", Vector2{labelX, 668.0f}, hintSize, 0.5f, hintColor);

    DrawFpsText(font);
}

void DrawPauseOverlay(const Font& font, int selected) {
    DrawRectangle(0, 0, Game::kScreenWidth, Game::kScreenHeight, Color{6, 5, 8, 170});

    const float panelW = 440.0f;
    const float panelH = 360.0f;
    const float panelX = (Game::kScreenWidth - panelW) * 0.5f;
    const float panelY = (Game::kScreenHeight - panelH) * 0.5f;
    DrawRectangleRounded(Rectangle{panelX, panelY, panelW, panelH}, 0.08f, 12,
                         Color{20, 18, 24, 235});
    DrawRectangleRoundedLines(Rectangle{panelX, panelY, panelW, panelH}, 0.08f, 12, 1.0f,
                              Color{230, 190, 150, 140});

    const char* title = "PAUSED";
    const float titleSize = 44.0f;
    const float titleW = MeasureTextEx(font, title, titleSize, 1.5f).x;
    DrawTextEx(font, title, Vector2{panelX + (panelW - titleW) * 0.5f, panelY + 34.0f},
               titleSize, 1.5f, Color{240, 225, 210, 255});

    const float itemSize = 24.0f;
    const float startY = panelY + 124.0f;
    const float lineH = 46.0f;
    for (int i = 0; i < kPauseItemCount; ++i) {
        const bool isSelected = (i == selected);
        const float itemW = MeasureTextEx(font, kPauseItems[i], itemSize, 0.5f).x;
        const float x = panelX + (panelW - itemW) * 0.5f;
        const float y = startY + i * lineH;
        if (isSelected) {
            DrawRectangleRounded(Rectangle{x - 26.0f, y - 8.0f, itemW + 52.0f, itemSize + 14.0f},
                                 0.3f, 8, Color{190, 55, 48, 185});
            DrawTextEx(font, kPauseItems[i], Vector2{x, y}, itemSize, 0.5f, WHITE);
        } else {
            DrawTextEx(font, kPauseItems[i], Vector2{x, y}, itemSize, 0.5f,
                       Color{210, 204, 198, 220});
        }
    }

    const char* hint = "ENTER : CONFIRM    ESC : RESUME";
    const float hintSize = 15.0f;
    const float hintW = MeasureTextEx(font, hint, hintSize, 0.5f).x;
    DrawTextEx(font, hint, Vector2{panelX + (panelW - hintW) * 0.5f, panelY + panelH - 44.0f},
               hintSize, 0.5f, Color{175, 170, 165, 215});
}