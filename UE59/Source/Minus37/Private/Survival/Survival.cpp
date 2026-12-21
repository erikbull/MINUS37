#include "Player/FrostPawn.h"

void AFrostPawn::AdvanceRules(float D, bool Hot)
{
    float Before = Game.Weapons.Reload;
    int Shells = Game.Weapons.Ammo;
    Game.Step(D, Hot);
    if (Game.Weapons.Ammo < Shells)
        Sound(920, .12f);
    if (Before > 0 && !Game.Weapons.Reload)
        Sound(460, .15f);
}
