#include "difficultyConfig.h"

namespace {

// 下标对应 Difficulty：Easy / Normal / Hard / Lunatic
// 字段顺序：nemunoPerWave, nemunoFireInterval, bossHP, bossFireInterval,
//          enemyPerWave, enemyFireIntervalScale
constexpr DifficultyConfig kDifficultyConfigs[] = {
    {3, 2.0f, 4000, 1.5f, 16, 1.3f},   // Easy：每波 3 只 Nemuno、16 只小怪，开火更慢
    {6, 2.0f, 5000, 1.3f, 24, 1.1f},   // Normal
    {6, 2.0f, 6000, 1.15f, 24, 1.0f},  // Hard
    {7, 1.0f, 7000, 0.9f, 30, 0.75f},  // Lunatic：每波 7 只 Nemuno、30 只小怪，攻击更快
};

}  // namespace

const DifficultyConfig& GetDifficultyConfig(Difficulty difficulty) {
    return kDifficultyConfigs[static_cast<int>(difficulty)];
}
