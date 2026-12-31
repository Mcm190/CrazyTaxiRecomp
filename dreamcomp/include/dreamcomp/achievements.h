// An achievement service the player can sign in to (RetroAchievements), for ports that have one: the
// Achievements tab of the settings panel, and short notices over the running game. The service itself
// is the port's (PortInfo::achievements); this only says what the frontend shows and calls.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace dreamcomp {

struct AchievementEntry {
    std::string title, description, progress;  // progress: "12/30" or empty
    unsigned points = 0;
    bool unlocked = false;
};

struct AchievementStatus {
    enum class State { Off, SignedOut, SigningIn, SignedIn };
    State state = State::Off;
    std::string user;     // signed in: the player's name there
    std::string summary;  // signed in: how it stands with this game
    std::string error;    // the last sign-in's problem
    std::vector<AchievementEntry> list;
    std::uint64_t revision = 0;  // changes with anything above
};

struct AchievementService {
    const char* name = "";        // "RetroAchievements"
    const char* about = "";       // RML for the description pane
    const char* credit = "";      // a line the service asks for
    const char* signup_url = "";  // where a player without an account makes one
    // All three from any thread.
    AchievementStatus (*status)() = nullptr;
    void (*sign_in)(const std::string& user, const std::string& password) = nullptr;
    void (*sign_out)() = nullptr;
};

// A card over the game for a few seconds; it takes no input. One with the `key` of a card on screen
// replaces it, and an empty title takes that card away.
struct Notice {
    std::string heading, title, text, key;
    float seconds = 6.0f;
};
// Any thread. Dropped when the game has no window or its menu is off.
void show_notice(const Notice& n);

}  // namespace dreamcomp
