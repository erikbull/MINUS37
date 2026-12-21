#pragma once
#include "Rules.h"

namespace Winter {
struct HudState {
 float Health;
 bool Critical, Cold;
 int Capacity, Reserve;
 bool Loaded[8]{};

 explicit HudState(const FWinterRules& g)
  : Health(std::clamp(g.Hp / 100.f, 0.f, 1.f)),
    Critical(g.Hp <= 25), Cold(g.Heat <= 30 || g.Frostbite > 0),
    Capacity(g.Pistol ? 8 : g.ScopedGun ? 1 : 2),
    Reserve(g.Pistol ? g.Mags : g.ScopedGun ? g.Rounds : g.Ammo) {
  for(int i=0; i<Capacity; ++i)
   Loaded[i] = g.Pistol ? i < g.Magazine : g.ScopedGun ? g.RifleLoaded > 0 : g.Barrel[i] == 1;
 }
};
}
