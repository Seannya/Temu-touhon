#pragma once
#include "raylib.h"

// 弹幕区布局与各玩法模块共用的判定/数值常量
constexpr float kPlayX = 24.0f;
constexpr float kPlayY = 16.0f;
constexpr float kPlayW = 600.0f;
constexpr float kPlayH = 688.0f;
constexpr float kSidebarX = 640.0f;

constexpr float kSpriteW = 32.0f;
constexpr float kSpriteH = 48.0f;

constexpr float kBasePlayerSpeed = 320.0f;
constexpr float kPlayerSpeed = kBasePlayerSpeed * 1.4f;  // 主角移速 = 320 × 140%

// 击中判定半径（指导书要求）
constexpr float kPlayerHitRadius = 3.0f;    // 玩家判定半径 3 像素
constexpr float kEnemyHitRadius = 15.0f;    // 小怪判定半径 15 像素
constexpr float kBulletHitRadius = 3.5f;    // 玩家子弹半径
constexpr float kEnemyBulletRadius = 3.5f;  // 敌方子弹半径
constexpr float kBossHitRadius = 34.0f;     // BOSS 受击半径

constexpr int kBulletDamage = 100;  // 每发玩家子弹伤害（小怪 / Nemuno 一枪一个）