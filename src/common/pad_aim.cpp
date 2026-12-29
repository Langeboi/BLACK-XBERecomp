// Modern aiming on a controller. The console game aims with a click of the right stick, throws grenades with LT and
// eases the stick through a dead zone on each axis. In play, with the option on:
//   LT           aims while it is held, scopes too (HoldAim in src/game/mouse.cpp)
//   LB           throws the grenade LT did
//   RS click     what LB did, the next music track
//   right stick  turns the view directly, as the mouse does: one round dead zone and an even curve
// Every other button, and all of them in the menus, stays the game's. What a button does is settled as it is pressed,
// so one held into or out of a menu never turns into another. A custom layout made in the game keeps its buttons.
#include "common/pad_aim.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>

namespace pad_aim {

namespace {

constexpr int kWhite = 5;  // LB, in Pad::analog
constexpr int kLeftTrigger = 6;
constexpr uint16_t kStickClick = 1u << 7;

constexpr uint8_t kPress = 60;  // LT, of 255; apart, so a finger resting between them does not flicker
constexpr uint8_t kLetGo = 40;
constexpr uint64_t kStaleMs = 250;  // the look update last ran longer ago: not in play

constexpr float kYawSpeed = 200;  // degrees a second at full stick and sensitivity 1
constexpr float kPitchSpeed = 130;
constexpr float kDeadZone = 0.12f;
constexpr float kFullStick = 0.95f;  // held past this at the hip, turning speeds up:
constexpr float kBoost = 0.5f;       // by this much
constexpr float kBoostAfter = 0.25f;  // after and over these seconds
constexpr float kBoostOver = 0.35f;

std::atomic<bool> g_swap{false};
std::atomic<uint64_t> g_play_ms{0};
std::atomic<float> g_x{0};
std::atomic<float> g_y{0};

struct Button {
    bool held = false;
    bool moved = false;  // it was pressed as its swapped self
};

bool Moved(Button& b, bool down, bool swap) {
    if (!down || !b.held) b.moved = swap;
    b.held = down;
    return b.moved;
}

// how far the stick is past its dead zone, 0 to 1
float Push(float x, float y, float zone) {
    zone = std::clamp(zone > 0 ? zone : kDeadZone, 0.0f, 0.95f);
    return std::clamp((std::hypot(x, y) - zone) / (1 - zone), 0.0f, 1.0f);
}

}  // namespace

uint64_t NowMs() {
    auto since = std::chrono::steady_clock::now().time_since_epoch();
    return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(since).count());
}

void Playing(bool swap, uint64_t now_ms) {
    g_swap = swap;
    g_play_ms = now_ms;
}

void Poll(input::Pad& pad, bool on, uint64_t now_ms) {
    static Button trigger, bumper, click;
    g_x = std::clamp(pad.rx / 32767.0f, -1.0f, 1.0f);
    g_y = std::clamp(pad.ry / 32767.0f, -1.0f, 1.0f);
    // the look update may stamp the time just after this one was read
    bool swap = on && g_swap && now_ms < g_play_ms + kStaleMs;
    const uint8_t pull = pad.analog[kLeftTrigger];
    const uint8_t white = pad.analog[kWhite];
    const bool clicked = pad.buttons & kStickClick;
    const bool pulled = pull >= (trigger.held ? kLetGo : kPress);
    const bool aims = Moved(trigger, pulled, swap);
    const bool throws = Moved(bumper, white != 0, swap);
    const bool skips = Moved(click, clicked, swap);
    // each leaves its own place, then takes its new one
    if (aims) pad.analog[kLeftTrigger] = 0;  // a light pull too, or the game would throw a grenade
    if (throws) pad.analog[kWhite] = 0;
    if (skips) pad.buttons &= uint16_t(~kStickClick);
    if (aims && pulled) pad.buttons |= kStickClick;
    if (throws && white) pad.analog[kLeftTrigger] = 0xFF;
    if (skips && clicked) pad.analog[kWhite] = 0xFF;
}

bool Pushed(const Options& options) { return Push(g_x, g_y, options.dead_zone) > 0; }

Turn Look(const Options& options, float dt, float scale, bool aiming) {
    static float full_for = 0;  // seconds
    float x = g_x;
    float y = g_y;
    float push = Push(x, y, options.dead_zone);
    if (push <= 0 || !(dt > 0)) {
        if (push <= 0) full_for = 0;
        return {};
    }
    full_for = !aiming && push >= kFullStick ? full_for + dt : 0;
    float boost = 1 + kBoost * std::clamp((full_for - kBoostAfter) / kBoostOver, 0.0f, 1.0f);
    // squared: fine near the middle, full speed at the edge
    float turn = push * push * scale * dt / std::hypot(x, y);
    return {-x * turn * boost * kYawSpeed * options.horizontal, -y * turn * kPitchSpeed * options.vertical};
}

int Physical(int button) {
    constexpr int kClick = 15;
    if (button == kClick) return kLeftTrigger;
    if (button == kLeftTrigger) return kWhite;
    if (button == kWhite) return kClick;
    return button;
}

}  // namespace pad_aim
