#pragma once
#include "Rules.h"

namespace Winter {

// All values below are visual. No HUD thresholds affect survival rules.
inline float Ramp(float value, float start, float end) {
    const float t = std::clamp((value - start) / (end - start), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

struct HudState {
    float Health;
    float Chill;
    float Injury;
    float Freeze;
    int Capacity, Reserve;
    bool Loaded[8]{};

    explicit HudState(const FWinterRules& g)
        : Health(std::clamp(g.Hp * .01f, 0.f, 1.f)),
          Chill(std::max(Ramp(g.Heat, 65, 5), Ramp(g.Frostbite, 0, 65))),
          Injury(Ramp(g.Hp, 45, 4)),
          Freeze(std::max(Ramp(g.Heat, 35, 2), Ramp(g.Frostbite, 30, 95))),
          Capacity(g.Pistol ? 8 : g.ScopedGun ? 1 : 2),
          Reserve(g.Pistol ? g.Mags : g.ScopedGun ? g.Rounds : g.Ammo) {
        for (int i = 0; i < Capacity; ++i) {
            Loaded[i] = g.Pistol ? i < g.Magazine
                      : g.ScopedGun ? g.RifleLoaded > 0
                      : g.Barrel[i] == 1;
        }
    }
};

// Exponential attack and release. Separate slow phases move only the rims,
// keeping the aim point stable as the two effects overlap.
struct HudExposure {
    float Ice = 0, Red = 0;
    float IceWave = 0, RedWave = 0;

    void Update(const HudState& target, float seconds) {
        const float dt = std::clamp(seconds, 0.f, .1f);
        Ice += (target.Freeze - Ice) * (1.f - std::exp(-dt / 1.15f));
        Red += (target.Injury - Red) * (1.f - std::exp(-dt / .65f));
        constexpr float tau = 6.28318530718f;
        IcePhase = std::fmod(IcePhase + dt * tau / 8.f, tau);
        RedPhase = std::fmod(RedPhase + dt * tau / 5.f, tau);
        IceWave = std::sin(IcePhase);
        RedWave = std::sin(RedPhase);
    }

private:
    float IcePhase = 0, RedPhase = 0;
};
}
