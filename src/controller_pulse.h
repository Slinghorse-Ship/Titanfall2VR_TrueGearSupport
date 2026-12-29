#pragma once
#include "effects.h"
#include <chrono>

namespace tg {
// One pending OpenXR pulse. The worker holds its existing lock for every
// operation. A release always removes that hand before a pending send.
struct ControllerPulse {
    using Time = std::chrono::steady_clock::time_point;
    using Ms = std::chrono::milliseconds;
    unsigned hands = 0;
    int strength[2]{}, ms[2]{};
    Time at{}, ready{}, quietUntil{}, gameUntil{};
    bool standalone = false;

    void stop(unsigned mask) {
        for (unsigned i=0; i<2; ++i)
            if (mask & (1u<<i)) strength[i] = ms[i] = 0;
        hands &= ~mask;
    }

    void named(Time now, int duration) {
        stop(3);
        quietUntil = std::max(quietUntil, now + Ms(std::max(95,duration)));
        gameUntil = now + Ms(500);
    }

    bool add(Time now, unsigned mask, float amplitude, int duration) {
        if (now < quietUntil) return false;
        if (!hands) {
            at = now;
            // Many controller requests are stopped on the next frame, about
            // 14 ms later. Keep the longer game-event window during gameplay.
            standalone = now >= gameUntil;
            ready = now + Ms(standalone ? 5 : 30);
        }
        hands |= mask;
        const float level = standalone ? std::sqrt(amplitude) : amplitude;
        const int intensity = std::clamp(int(std::round(kControllerMax*level)),
                                         kMinimumStrength,kControllerMax);
        for (unsigned i=0; i<2; ++i) {
            if (!(mask & (1u<<i))) continue;
            strength[i] = std::max(strength[i], intensity);
            ms[i] = std::max(ms[i], std::clamp(duration, standalone ? 75 : 55, 110));
        }
        return true;
    }

    Track take(Time now) {
        Track pulse{0, std::max(ms[0],ms[1]), std::max(strength[0],strength[1]), {}};
        if (hands & 1) pulse.motors = {8,12,108,112};
        if (hands & 2) pulse.motors.insert(pulse.motors.end(), {11,15,111,115});
        quietUntil = now + Ms(standalone ? std::max(100,pulse.end) : 180);
        stop(3);
        return pulse;
    }
};
}
