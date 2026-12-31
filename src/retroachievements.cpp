// RetroAchievements (lib/recomp_achievements, rl_retroachievements.h): the game's existing set there, casual mode only.
// The library talks to the site on the game's thread; the options menu runs on another, so what it shows is copied
// and what it asks for waits for the next vblank.
#include "retroachievements.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <utility>
#include <vector>

#include "dream/runtime/gdrom/disc.h"
#include "dreamcomp/achievements.h"
#include "dreamcomp/settings.h"
#include "rl_retroachievements.h"
extern "C" {
#include "md5.h"
}

namespace {
using dreamcomp::AchievementStatus;

std::string g_disc;
bool g_held = false;           // mods are on: the rules expect the original game
bool g_asked = false;          // the player pressed Sign in, so a failure belongs on that page
bool g_offline_told = false;

std::mutex g_mutex;            // everything below
AchievementStatus g_status;
enum class Ask { None, In, Out } g_ask = Ask::None;
std::string g_user, g_password;

// What RetroAchievements tells Dreamcast discs apart by: MD5 of the first 256 bytes of IP.BIN and the boot file. Read
// with the game's own disc reader, so it works for every format the game starts from.
std::string fingerprint(const std::string& path) {
    std::string error, name;
    const auto disc = dream::gdrom::open_disc(std::filesystem::u8path(path), error);
    if (!disc) return {};
    const auto* track = disc->hd_track();
    std::uint8_t sector[dream::gdrom::kUserBytes];
    std::vector<std::uint8_t> boot;
    if (!track || !disc->read_user(track->lba, sector) || std::memcmp(sector, "SEGA SEGAKATANA ", 16) ||
        !dream::gdrom::read_root_file(*disc, "", boot, &name))
        return {};
    md5_state_t md5;
    md5_byte_t digest[16];
    md5_init(&md5);
    md5_append(&md5, sector, 256);
    md5_append(&md5, boot.data(), static_cast<int>(boot.size()));
    md5_finish(&md5, digest);
    char text[33];
    for (int i = 0; i < 16; ++i) std::snprintf(text + i * 2, 3, "%02x", digest[i]);
    return text;
}

void refresh() {
    using State = AchievementStatus::State;
    AchievementStatus s;
    const int status = rl_ra_status();
    s.state = status == RL_RA_OFF ? State::Off : status == RL_RA_SIGNED_OUT ? State::SignedOut
            : status == RL_RA_SIGNING_IN ? State::SigningIn : State::SignedIn;
    s.user = rl_ra_user();
    if (status == RL_RA_ACTIVE) {
        rl_ra_list([](const rl_ra_achievement_t* a, void* ud) {
            static_cast<AchievementStatus*>(ud)->list.push_back({a->title, a->description, a->unlocked ? "" : a->progress, a->points, a->unlocked != 0});
        }, &s);
        int have = 0;
        for (const auto& a : s.list) have += a.unlocked;
        s.summary = std::string(rl_ra_game_title()) + ": " + std::to_string(have) + " of " + std::to_string(s.list.size()) +
                    " unlocked. Casual mode.";
        if (g_held) s.summary += " Paused while mods are on.";
    } else if (status == RL_RA_NO_GAME) {
        s.summary = "RetroAchievements does not know this copy of the game.";
    } else if (s.state == State::SignedIn) {
        s.summary = "Loading the achievements...";
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    if (s.state == State::SignedOut) s.error = g_status.error;
    const auto same = [&] {
        if (s.state != g_status.state || s.user != g_status.user || s.summary != g_status.summary || s.list.size() != g_status.list.size()) return false;
        for (std::size_t i = 0; i < s.list.size(); ++i)
            if (s.list[i].title != g_status.list[i].title || s.list[i].unlocked != g_status.list[i].unlocked || s.list[i].progress != g_status.list[i].progress) return false;
        return true;
    };
    s.revision = g_status.revision + (g_status.revision && same() ? 0 : 1);
    g_status = std::move(s);
}

void on_notice(const rl_ra_notice_t* n, void*) {
    dreamcomp::Notice card{"RetroAchievements", n->title, n->text, "", 6.0f};
    if (card.title == card.heading) card.heading.clear();
    switch (n->kind) {
    case RL_RA_NOTICE_SIGNED_IN:
        g_asked = false;
        return;  // the game's own card follows
    case RL_RA_NOTICE_SIGN_IN_FAILED: {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_status.error = n->text;
        ++g_status.revision;
        if (std::exchange(g_asked, false)) return;
        if (g_offline_told) return;  // tried again every so often: once is enough
        g_offline_told = true;
        break;
    }
    case RL_RA_NOTICE_UNLOCK:
        card.heading = "RetroAchievements: unlocked, " + std::to_string(n->points) + (n->points == 1 ? " point" : " points");
        card.seconds = 8.0f;
        break;
    case RL_RA_NOTICE_PROGRESS:
        card.key = "progress";
        card.seconds = 3.0f;
        break;
    case RL_RA_NOTICE_PROGRESS_HIDE:
        card.key = "progress";
        card.title.clear();
        break;
    case RL_RA_NOTICE_CHALLENGE_SHOW:
    case RL_RA_NOTICE_CHALLENGE_HIDE:
        return;
    default: break;
    }
    dreamcomp::show_notice(card);
}
}  // namespace

const dreamcomp::AchievementService ct::kRetroAchievements = {
    "RetroAchievements",
    "Optional. Sign in with your account from retroachievements.org to unlock this game's achievements there while you "
    "play. They count as casual (softcore) unlocks.<br/><br/>Your password is sent to RetroAchievements once and is not "
    "saved: the game keeps the key it gets back, in retroachievements.json beside your settings. Signing out deletes "
    "it.<br/><br/>If you never sign in, the game does not contact RetroAchievements.",
    RL_RA_CREDIT,
    "https://retroachievements.org/createaccount.php",
    [] {
        std::lock_guard<std::mutex> lock(g_mutex);
        return g_status;
    },
    [](const std::string& user, const std::string& password) {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_ask = Ask::In;
        g_user = user;
        g_password = password;
        g_status.error.clear();
        ++g_status.revision;
    },
    [] {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_ask = Ask::Out;
    },
};

void ct::retroachievements_disc(const std::string& path) { g_disc = path; }

void ct::retroachievements_start(dreamcomp::Settings& settings) {
    const auto dir = settings.file().parent_path().u8string();
    rl_ra_on_notice(on_notice, nullptr);
    rl_ra_set_data_dir(std::string(dir.begin(), dir.end()).c_str());
#ifdef CT_RA_TEST_HOST
    rl_ra_set_host(CT_RA_TEST_HOST);  // tools/ra_test_server.py
#endif
    if (rl_ra_enable("CrazyTaxiRecomp", CT_VERSION)) {
        const std::string print = g_disc.empty() ? std::string() : fingerprint(g_disc);
        g_held = !settings.get("mods").empty();
        rl_ra_hold(g_held);
        std::printf("RetroAchievements: ready, this disc is %s\n", print.empty() ? "unreadable" : print.c_str());
        if (!print.empty()) rl_ra_load_game_hash(print.c_str());
    }
    refresh();
}

void ct::retroachievements_vblank() {
    static unsigned tick = 0;
    Ask ask;
    std::string user, password;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        ask = g_ask;
        g_ask = Ask::None;
        if (ask == Ask::In) {
            user.swap(g_user);
            password.swap(g_password);
        }
    }
    if (ask == Ask::In) {
        g_asked = true;
        rl_ra_login(user.c_str(), password.c_str());
        password.assign(password.size(), '\0');
    } else if (ask == Ask::Out) {
        rl_ra_logout();
    }
    if (ask != Ask::None || ++tick % 20 == 0) refresh();
}
