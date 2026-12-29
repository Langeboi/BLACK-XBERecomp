#pragma once
// Modern aiming on a controller: LT aims, LB throws the grenade, the right stick turns the view directly
#include <cstdint>

#include "core/input.h"

namespace pad_aim {

uint64_t NowMs();

// the look update ran, in play: swap, the buttons trade places (the option on and the game's layout not a custom one)
void Playing(bool swap, uint64_t now_ms);

// port 0's controller before the game and the keyboard's keys: keeps the right stick for Look and moves the buttons.
// on: the option
void Poll(input::Pad& pad, bool on, uint64_t now_ms);

struct Options {
    float horizontal = 1.0f;  // sensitivities
    float vertical = 1.0f;
    float dead_zone = 0.0f;  // 0 the default
};
struct Turn {
    float left = 0;  // degrees
    float down = 0;
};

// the right stick is out of its dead zone, so Look turns the view and the game's own stick speed must not
bool Pushed(const Options& options);
// dt seconds; scale the game's zoom scale, 1 at the hip; aiming: no speeding up at full stick
Turn Look(const Options& options, float dt, float scale, bool aiming);

// the button a prompt has to show for a button of the game's default layout while they are swapped, both numbered as
// input::ButtonKey does
int Physical(int button);

}  // namespace pad_aim
