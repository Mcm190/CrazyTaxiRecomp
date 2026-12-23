// Widescreen: docs/GAME-INTERNALS.md "Projection". Both hooks widen the view before the game derives its
// projection, clip planes and pixel scales from it, so everything follows and the vertical view is untouched.
#include "widescreen.h"
#include "drawdistance.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "dreamcomp/hook.h"
#include "dream/runtime/system.h"

namespace {
constexpr float kOriginal = 4.0f / 3.0f;
float g_aspect = kOriginal;
unsigned long long g_vblank = 0;
const bool g_trace = std::getenv("CT_TRACE_ASPECT") != nullptr;

void trace(const char* which, const dream::sh4::Ctx& c) {
    if (g_trace)
        std::printf("%s: vblank %llu pr %08x fov %u aspect %g near %g far %g\n", which, g_vblank, c.pr, c.r[4],
                    static_cast<double>(c.fr[4]), static_cast<double>(c.fr[5]), static_cast<double>(c.fr[6]));
}
// The game always passes 4:3 and 300. Anything else is a call these hooks have changed already: an interrupt
// at the function's start runs them twice.
constexpr float kFar = 300.0f;
void farther(dream::sh4::Ctx& c) {
    if (c.fr[6] == kFar) c.fr[6] *= ct::draw_distance();
}
float widening() { return g_aspect > kOriginal + 0.001f ? g_aspect / kOriginal : 1.0f; }
}  // namespace

void ct::set_aspect(dream::System&, float aspect) {
    ++g_vblank;
    g_aspect = aspect;
}

// (r4 vertical field of view, 65536 = a full turn; fr4 aspect, fr5 near, fr6 far)
DC_HOOK_ENTRY(ct_perspective) {
    trace("perspective", c);
    farther(c);
    if (c.fr[4] < kOriginal + 0.001f) c.fr[4] *= widening();
    return false;
}

// The same with a horizontal field of view, from which the game derives the vertical one as
// tan(v/2) = tan(h/2) / aspect: both grow, so the vertical one stays.
DC_HOOK_ENTRY(ct_perspective_h) {
    trace("perspective_h", c);
    farther(c);
    const float k = c.fr[4] < kOriginal + 0.001f ? widening() : 1.0f;
    const int fov = static_cast<int>(c.r[4]);
    if (k <= 1.0f || fov <= 0 || fov >= 32768) return false;
    constexpr double kTurn = 65536.0 / (2.0 * 3.14159265358979323846);
    const double half = std::atan(std::tan(fov / 2 / kTurn) * static_cast<double>(k));
    c.r[4] = static_cast<std::uint32_t>(2 * std::lround(half * kTurn));
    c.fr[4] *= k;
    return false;
}

// (fr4 horizontal field of view in degrees) The cone the game checks everything against before drawing it.
// It is made from the camera, not from the projection: left alone, things vanish at the edges of a 4:3 view.
DC_HOOK_ENTRY(ct_view_cone) {
    (void)m;
    const float k = widening();
    if (k <= 1.0f || c.fr[4] <= 0.0f || c.fr[4] >= 175.0f) return false;
    constexpr double kDegrees = 360.0 / 3.14159265358979323846;  // of a half angle, as a full one
    c.fr[4] = static_cast<float>(std::atan(std::tan(c.fr[4] / kDegrees) * static_cast<double>(k)) * kDegrees);
    return false;
}
