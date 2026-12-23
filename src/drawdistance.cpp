// Draw distance: docs/GAME-INTERNALS.md "City blocks". The game asks for each block of the city near the
// road whether it is close enough to draw, and streams the ones that are from the disc into a fixed pool.
// Farther blocks are let in only while the pool keeps room, so that a near one never has to wait for them.
#include "drawdistance.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "dream/runtime/memory.h"
#include "dreamcomp/hook.h"

namespace {
constexpr std::uint32_t kSlots = 0x0C26A2FC;      // 288 of 24 bytes: state, file, extra slots, wait, uses, data
constexpr std::uint32_t kSlotCount = 288, kSlotSize = 24;
constexpr std::uint32_t kFiles[2] = {0x0C26BE1C, 0x0C26BE20};   // -> file number of each block, per list
constexpr std::uint32_t kBlocks[2] = {0x0C1EC520, 0x0C1EC524};  // -> blocks of 20 bytes, per list; +16 slots
constexpr std::uint32_t kReserve = 72;            // slots kept free for near blocks (a quarter of the pool)

int g_times = 1;
float g_limit = 0.0f;  // the original limit while one of the simpler city loops runs, else 0
const bool g_trace = std::getenv("CT_TRACE_DRAW") != nullptr;
unsigned g_let = 0, g_refused = 0;

// In the pool already, or room for it with the reserve untouched.
bool fits(dream::Memory& m, std::uint32_t block, std::uint32_t list) {
    list = list ? 1 : 0;
    const std::uint32_t file = m.read32(m.read32(kFiles[list]) + block * 4);
    const std::uint32_t need = m.read32(m.read32(kBlocks[list]) + block * 20 + 16);
    std::uint32_t free = 0, run = 0, best = 0;
    for (std::uint32_t i = 0; i < kSlotCount;) {
        const std::uint32_t s = kSlots + i * kSlotSize;
        const std::uint32_t n = std::min(m.read32(s + 8), kSlotCount) + 1;
        const bool is_free = m.read8(s) == 0;
        if (m.read32(s + 4) == file && !is_free) return true;
        run = is_free ? run + n : 0;
        free += is_free ? n : 0;
        best = std::max(best, run);
        i += n;
    }
    return best >= need && free >= need + kReserve;
}

bool allow(dream::Memory& m, std::uint32_t block, std::uint32_t list) {
    const bool ok = fits(m, block, list);
    ++(ok ? g_let : g_refused);
    if (g_trace && (g_let + g_refused) % 2000 == 0)
        std::printf("draw distance %dx: %u let in, %u refused\n", g_times, g_let, g_refused);
    return ok;
}

bool city_loop(dream::sh4::Ctx& c) {
    if (g_limit > 0.0f) return false;  // an interrupt at the function's start runs the hook twice
    g_limit = c.fr[4];
    c.fr[4] *= static_cast<float>(g_times);
    return false;
}
}  // namespace

void ct::set_draw_distance(int times) { g_times = std::clamp(times, 1, 3); }
float ct::draw_distance() { return static_cast<float>(g_times); }

// The city's draw function, every frame; it goes on to one of three loops.
DC_HOOK_ENTRY(ct_city) {
    (void)c, (void)m;
    g_limit = 0.0f;
    return false;
}

// (r4 block, r5 stretch of road, r6 list, r7 position; fr4 distance, fr5 height, fr6 radius) -> 1 to draw.
// The limits, 2000 to 7000, depend on block and road.
DC_HOOK_ENTRY(ct_block_near) {
    if (g_times > 1 && c.fr[4] > 2000.0f && allow(m, c.r[4], c.r[6])) c.fr[4] /= static_cast<float>(g_times);
    return false;
}

// The two loops with one limit for all blocks, in fr4.
DC_HOOK_ENTRY(ct_city_loop1) {
    (void)m;
    return city_loop(c);
}
DC_HOOK_ENTRY(ct_city_loop2) {
    (void)m;
    return city_loop(c);
}

// (r4 block, r5 list, fr4 distance): draw the block, or have it loaded.
DC_HOOK_ENTRY(ct_block_draw) {
    return g_times > 1 && g_limit > 0.0f && c.fr[4] > g_limit && !allow(m, c.r[4], c.r[5]);
}
