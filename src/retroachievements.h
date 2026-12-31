#pragma once
#include <string>
namespace dreamcomp { class Settings; struct AchievementService; }
namespace ct {
// RetroAchievements in casual mode, for a player who signs in on the options' Achievements tab. Without that it
// connects to nothing.
extern const dreamcomp::AchievementService kRetroAchievements;
void retroachievements_disc(const std::string& path);  // the player's disc image, before the game starts
void retroachievements_start(dreamcomp::Settings& settings);  // after rl_ach_init
void retroachievements_vblank();                              // after rl_ach_frame
}  // namespace ct
