// clang++ -std=c++20 -Isrc -I<sdk>/runtime tests/pad_aim_test.cpp src/common/pad_aim.cpp -o /tmp/t && /tmp/t
#include <cmath>
#include <cstdio>

#include "common/pad_aim.h"

static int g_failed;
#define CHECK(x) \
    if (!(x)) g_failed++, std::printf("line %d: %s\n", __LINE__, #x)

constexpr int kWhite = 5, kLT = 6, kRT = 7;
constexpr uint16_t kClick = 0x80, kCrouch = 0x40;

static input::Pad Poll(uint8_t lt, uint8_t lb, bool click, uint64_t now, bool on = true) {
    input::Pad p;
    p.analog[kLT] = lt;
    p.analog[kWhite] = lb;
    p.analog[kRT] = 200;
    p.buttons = uint16_t(kCrouch | (click ? kClick : 0));
    pad_aim::Poll(p, on, now);
    CHECK(p.analog[kRT] == 200 && (p.buttons & kCrouch));  // the others are never touched
    return p;
}

static pad_aim::Turn Look(float x, float y, pad_aim::Options o = {}, float scale = 1, bool aiming = true, float dt = 0.01f) {
    input::Pad p;
    p.rx = int16_t(x * 32767);
    p.ry = int16_t(y * 32767);
    pad_aim::Poll(p, true, 0);
    CHECK(p.rx == int16_t(x * 32767));  // the game still sees the stick
    return pad_aim::Look(o, dt, scale, aiming);
}

int main() {
    // not in play yet: the game's own
    input::Pad p = Poll(255, 0, false, 5000);
    CHECK(p.analog[kLT] == 255 && !(p.buttons & kClick));
    // held into play it stays what it was pressed as
    pad_aim::Playing(true, 5010);
    p = Poll(255, 0, false, 5010);
    CHECK(p.analog[kLT] == 255 && !(p.buttons & kClick));
    Poll(0, 0, false, 5020);
    // a light pull does nothing, a pull aims, with hysteresis
    p = Poll(30, 0, false, 5030);
    CHECK(p.analog[kLT] == 0 && !(p.buttons & kClick));
    p = Poll(80, 0, false, 5040);
    CHECK(p.analog[kLT] == 0 && (p.buttons & kClick));
    CHECK(Poll(50, 0, false, 5050).buttons & kClick);
    CHECK(!(Poll(39, 0, false, 5060).buttons & kClick));
    CHECK(!(Poll(50, 0, false, 5070).buttons & kClick));
    // the grenade, also while aiming; the stick's click is LB
    p = Poll(255, 255, false, 5080);
    CHECK(p.analog[kLT] == 255 && p.analog[kWhite] == 0 && (p.buttons & kClick));
    p = Poll(0, 0, true, 5090);
    CHECK(p.analog[kLT] == 0 && p.analog[kWhite] == 255 && !(p.buttons & kClick));
    // aim held as the game pauses: still aim, never a grenade, until let go
    Poll(0, 0, false, 5100);
    Poll(255, 0, false, 5110);
    p = Poll(255, 0, false, 9000);
    CHECK(p.analog[kLT] == 0 && (p.buttons & kClick));
    Poll(0, 0, false, 9010);
    CHECK(Poll(255, 0, false, 9020).analog[kLT] == 255);
    Poll(0, 0, false, 9030);
    // a custom layout, and the option off
    pad_aim::Playing(false, 9040);
    CHECK(Poll(255, 0, false, 9040).analog[kLT] == 255);
    Poll(0, 0, false, 9050);
    pad_aim::Playing(true, 9060);
    CHECK(Poll(255, 0, false, 9060, false).analog[kLT] == 255);

    // directions: left and down positive
    CHECK(Look(1, 0).left < 0 && Look(0, 1).down < 0);
    CHECK(std::fabs(Look(1, 0).left + 2.0f) < 0.01f && std::fabs(Look(0, 1).down + 1.3f) < 0.01f);
    // the dead zone is round, and starts from nothing
    CHECK(Look(0.1f, 0).left == 0 && !pad_aim::Pushed({}));
    CHECK(Look(0.1f, 0.1f).left < 0 && pad_aim::Pushed({}));
    CHECK(std::fabs(Look(0.13f, 0).left) < 0.01f);
    CHECK(Look(0.3f, 0, {1, 1, 0.4f}).left == 0);
    CHECK(Look(1, 0, {1, 1, 1}).left < 0);
    // full into a corner is no faster than full across
    CHECK(std::fabs(Look(0.99f, 0.99f).left) < 2.0f);
    // sensitivity and zoom scale
    CHECK(std::fabs(Look(1, 0, {2, 1, 0}, 0.5f).left + 2.0f) < 0.01f);
    // the same turn at 30 and 240 fps, and half as fast again once full stick is held at the hip
    auto total = [](float dt) {
        Look(0, 0);
        float left = 0;
        for (int i = 0; i < int(std::lround(2 / dt)); i++) left += Look(1, 0, {}, 1, false, dt).left;
        return left;
    };
    CHECK(std::fabs(total(1 / 30.0f) / total(1 / 240.0f) - 1) < 0.02f);
    CHECK(std::fabs(Look(1, 0, {}, 1, false).left + 3.0f) < 0.02f);
    CHECK(Look(1, 0, {}, 1, false, 0).left == 0);  // a paused frame
    // the prompts' order against what Poll does
    CHECK(pad_aim::Physical(15) == kLT && pad_aim::Physical(kLT) == kWhite && pad_aim::Physical(kWhite) == 15);
    CHECK(pad_aim::Physical(0) == 0 && pad_aim::Physical(14) == 14);
    std::printf(g_failed ? "%d failed\n" : "ok\n", g_failed);
    return g_failed != 0;
}
