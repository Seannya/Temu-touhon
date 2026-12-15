#include "difficultyConfig.h"

namespace {

// 下标对应 Difficulty：Easy / Normal / Hard / Lunatic
constexpr DifficultyConfig kDifficultyConfigs[] = {
    {3, 2.0f, 4000, 1.5f},  // Easy：每波 3 只
    {6, 2.0f, 5000, 1.3f},  // Normal：保持当前配置
    {6, 2.0f, 6000, 1.15f}, // Hard：保持当前配置
    {7, 1.0f, 7000, 0.9f},  // Lunatic：每波 7 只，攻击间隔减半
};

}  // namespace

const DifficultyConfig& GetDifficultyConfig(Difficulty difficulty) {
    return kDifficultyConfigs[static_cast<int>(difficulty)];
}
