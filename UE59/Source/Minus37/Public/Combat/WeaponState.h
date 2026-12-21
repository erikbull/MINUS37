#pragma once
#include <algorithm>

struct FWeaponState
{
    bool Rifle = false, ScopedGun = false, Pistol = false;
    int Rounds = 0, Magazine = 8, Mags = 2;
    int Barrel[2] = {1, 1}, Next = 0, Ammo = 24;
    bool Cocked[2] = {true, true}, Open = false;
    float Reload = 0, Delay = 0;
    bool Shotgun() const { return !Pistol && !ScopedGun; }
    bool Switch(int Weapon)
    {
        if ((Weapon == 2 && !Rifle) || Delay > 0 || Reload > 0)
            return false;
        ScopedGun = Weapon == 2;
        Pistol = Weapon == 3;
        return true;
    }
    int RifleLoaded = 0;
    int FillOrder[2] = {}, FillCount = 0;
    float Insert = 0;
    int Chamber = 0;
    bool StartReload()
    {
        if (Reload > 0)
            return false;
        if (Pistol)
        {
            if (Mags <= 0 || Magazine >= 8)
                return false;
            Reload = 1.25f;
        }
        else if (ScopedGun)
        {
            if (RifleLoaded || Rounds <= 0)
                return false;
            Reload = 1.15f;
        }
        else
        {
            FillCount = 0;
            for (int I = 0; I < 2 && FillCount < Ammo; I++)
                if (Barrel[I] != 1)
                    FillOrder[FillCount++] = I;
            if (!FillCount)
                return false;
            Open = true;
            for (int& B : Barrel)
                if (B == 2)
                    B = 0;
            Reload = .7f + .46f * FillCount;
        }
        return true;
    }
    void ReloadStep(float D)
    {
        if (Reload <= 0)
            return;
        Reload = std::max(0.f, Reload - D);
        if (Shotgun())
        {
            Insert = 0;
            for (int I = 0; I < FillCount; I++)
            {
                float Phase = Reload - .35f - .46f * (FillCount - 1 - I);
                int Slot = FillOrder[I];
                if (Phase > 0 && Phase <= .38f)
                {
                    Chamber = Slot;
                    Insert = Phase;
                }
                if (Phase <= .16f && Barrel[Slot] == 0 && Ammo > 0)
                {
                    --Ammo;
                    Barrel[Slot] = 1;
                }
            }
            Open = Reload > .28f;
            if (!Reload)
                for (int I = 0; I < 2; I++)
                    Cocked[I] = Barrel[I] == 1;
        }
        else if (!Reload)
        {
            if (Pistol)
            {
                --Mags;
                Magazine = 8;
            }
            else
            {
                --Rounds;
                RifleLoaded = 1;
            }
        }
    }
    bool Ready(int I) const { return !Reload && !Open && Barrel[I] == 1 && Cocked[I]; }
    int Fire()
    {
        if (Reload > 0 || Delay > 0 || Open)
            return -1;
        if (Pistol)
        {
            if (!Magazine)
                return -1;
            --Magazine;
            Delay = .21f;
            return 3;
        }
        if (ScopedGun)
        {
            if (!RifleLoaded)
                return -1;
            --RifleLoaded;
            Delay = 1.15f;
            return 2;
        }
        int I = Ready(Next) ? Next : 1 - Next;
        if (!Ready(I))
            return -1;
        Next = 1 - I;
        Barrel[I] = 2;
        Cocked[I] = false;
        Delay = .28f;
        return I;
    }

    void Step(float D)
    {
        Delay -= D;
        ReloadStep(D);
    }
};
