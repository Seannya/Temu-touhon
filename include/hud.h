#pragma once

#include "raylib.h"

#include "game.h"

// 右侧状态栏与暂停覆盖层所需的一帧快照数据
struct HudState {
    int hiScore = 0;
    int score = 0;
    int lives = 0;
    int maxLives = 3;
    int power = 0;
    int graze = 0;
    int items = 0;
    Difficulty difficulty = Difficulty::Normal;
    bool skillActive = false;
    bool skillCooldown = false;
    float skillTimer = 0.0f;
    float skillDuration = 15.0f;
    float skillCooldownTotal = 60.0f;
    bool bossVisible = false;
    float bossHpFraction = 0.0f;
};

// 暂停菜单项（PlayScene 处理输入、HUD 负责绘制）
inline constexpr const char* kPauseItems[] = {
    "RESUME",
    "RESTART",
    "BACK TO DIFFICULTY",
    "QUIT GAME",
};
inline constexpr int kPauseItemCount =
    static_cast<int>(sizeof(kPauseItems) / sizeof(kPauseItems[0]));

// 绘制右侧状态栏（含 BOSS 血条、计分、技能条、操作提示、FPS）
void DrawPlayHud(const Font& font, const HudState& state);

// 绘制半透明暂停面板
void DrawPauseOverlay(const Font& font, int selected);