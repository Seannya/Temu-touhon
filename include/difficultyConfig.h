#pragma once

#include "game.h"

// 各难度下敌人的参数配置
struct DifficultyConfig {
    int nemunoPerWave = 6;                 // 每波 Nemuno 数量
    float nemunoFireInterval = 2.0f;       // Nemuno 扇形弹发射间隔（秒）
    int bossHP = 5000;                     // BOSS 血量
    float bossFireInterval = 1.2f;         // BOSS 弹幕发射间隔（秒）
    int enemyPerWave = 24;                 // 每波 eternity 小怪数量
    float enemyFireIntervalScale = 1.0f;   // 小怪开火间隔倍率（越大越慢）
};

const DifficultyConfig& GetDifficultyConfig(Difficulty difficulty);
