#include "difficultyConfig.h"

namespace {

// 下标对应 Difficulty：Easy / Normal / Hard / Lunatic
constexpr DifficultyConfig kDifficultyConfigs[] = {
    {3, 2.0f},  // Easy：每波 3 只
    {6, 2.0f},  // Normal：保持当前配置
    {6, 2.0f},  // Hard：保持当前配置
    {7, 1.0f},  // Lunatic：每波 7 只，攻击间隔减半
};

}  // namespace

const DifficultyConfig& GetDifficultyConfig(Difficulty difficulty) {
    return kDifficultyConfigs[static_cast<int>(difficulty)];
}
