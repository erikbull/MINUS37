#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "../Combat/WeaponState.h"
#include "../Interaction/ItemKind.h"

namespace Winter
{
constexpr bool RifleCache(int Roll)
{
    return Roll >= 0 && Roll < 15;
} // One roll per world, 0..999.
constexpr int StepNoise(bool Low, bool Run)
{
    return Low ? 250 : Run ? 2700 : 800;
}
} // namespace Winter

struct FWinterRules
{
    FWeaponState Weapons;
    int Lighters = 1, Wood = 3, Food = 2, Med = 1, Cigs = 0, Kit = 0, Serum = 0;
    bool Bag = false, Addicted = false, Withdrawal = false;
    float Hp = 100, Heat = 100, Full = 100, Virus = 0, Time = 0, Urge = 0, Last = -1000;
    std::vector<float> History;
    static constexpr float Hour = 60, DaySeconds = 24 * Hour;

    bool Switch(int Weapon) { return !Bag && Weapons.Switch(Weapon); }
    bool StartReload() { return !Bag && Hp > 0 && Weapons.StartReload(); }
    int Fire() { return Bag || Hp <= 0 ? -1 : Weapons.Fire(); }

    // Resources and weapons are updated here so pickups can be tested without actors.
    void Collect(EItemKind Kind)
    {
        switch (Kind)
        {
        case EItemKind::Wood:
            Wood += 3;
            break;
        case EItemKind::Lighter:
            ++Lighters;
            break;
        case EItemKind::Shells:
            Weapons.Ammo += 8;
            break;
        case EItemKind::Vaccine:
            ++Med;
            break;
        case EItemKind::Food:
            ++Food;
            break;
        case EItemKind::Cigarettes:
            Cigs += 5;
            break;
        case EItemKind::Rifle:
            if (!Weapons.Rifle)
            {
                Weapons.RifleLoaded = 1;
                ++Weapons.Rounds;
            }
            else
                Weapons.Rounds += 2;
            Weapons.Rifle = true;
            break;
        case EItemKind::RifleRound:
            ++Weapons.Rounds;
            break;
        case EItemKind::Kit:
            ++Kit;
            break;
        case EItemKind::Serum:
            ++Serum;
            break;
        case EItemKind::Magazine:
            ++Weapons.Mags;
            break;
        case EItemKind::Fire:
        case EItemKind::Taken:
            break;
        }
    }
    void Eat()
    {
        if (Food && Full < 100)
        {
            --Food;
            Full = std::min(100.f, Full + 45);
            Hp = std::min(100.f, Hp + 20);
        }
    }
    void Vaccinate()
    {
        if (Med && Virus > 0)
        {
            --Med;
            Virus = 0;
        }
    }
    float Frostbite = 0;
    float Speed(bool Low, bool Run) const { return (Low ? 220 : Run ? 700 : 450) * (1 - .005f * Frostbite); }
    void MeleeHit(bool Icy)
    {
        Hp -= 12;
        if (Icy)
        {
            Heat = std::max(0.f, Heat - 18);
            Frostbite = std::min(100.f, Frostbite + 35);
        }
        else
            Virus = std::min(100.f, Virus + 12);
    }
    bool Craft()
    {
        if (!Kit || !Serum)
            return false;
        --Kit;
        --Serum;
        ++Med;
        return true;
    }
    bool Smoke()
    {
        if (!Lighters || !Cigs || Weapons.Open || Bag || Weapons.Reload > 0 || Time - Last < 10)
            return false;
        --Cigs;
        Last = Time;
        Withdrawal = false;
        Urge = 0;
        History.push_back(Time);
        while (Time - History.front() > 180)
            History.erase(History.begin());
        if (History.size() >= 4)
            Addicted = true;
        return true;
    }
    float Day() const { return .5f + .5f * std::cos(Time * 6.2831853f / DaySeconds + 1.f); }
    void Step(float D, bool Hot)
    {
        Frostbite = std::max(0.f, Frostbite - D * (Hot ? 13.f : .3f));
        Time += D;
        float T = Time - Last;
        Weapons.Step(D);
        if (T >= 21 * DaySeconds)
        {
            Addicted = false;
            History.clear();
        }
        Withdrawal = Addicted && T >= DaySeconds;
        Urge = Addicted && T >= 3 * Hour ? std::clamp(10.f + 90 * (T - 3 * Hour) / (21 * Hour), 10.f, 100.f) : 0.f;
        Heat = std::clamp(Heat + D * (Hot ? 9.f : -1.1f + .65f * Day()), 0.f, 100.f);
        Full = std::max(0.f, Full - D * .32f);
        if (Virus > 0)
            Virus = std::min(100.f, Virus + D * .65f);
        if (!Full || !Heat || Virus >= 100)
            Hp -= 5 * D;
    }
};
