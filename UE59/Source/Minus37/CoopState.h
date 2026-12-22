#pragma once
#include "CoreMinimal.h"
#include "Rules.h"

struct FCoopMember
{
    FVector Position = FVector::ZeroVector;
    float Heading = 0, Pitch = 0, Remaining = 0;
    FWinterRules Rules;
    friend FArchive& operator<<(FArchive& Ar, FCoopMember& M)
    {
        auto& G = M.Rules;
        Ar << M.Position << M.Heading << M.Pitch << M.Remaining;
        Ar << G.Hp << G.Heat << G.Full << G.Frostbite << G.Virus << G.Time << G.Last << G.Urge;
        Ar << G.Addicted << G.Withdrawal << G.Kit << G.Serum << G.Lighters << G.Wood << G.Med << G.Cigs << G.Food;
        Ar << G.Pistol << G.ScopedGun << G.Rifle << G.Magazine << G.SpareBullets << G.Mags << G.RifleLoaded << G.Rounds;
        Ar << G.Ammo << G.Next << G.Delay << G.Open << G.Reload << G.Insert << G.FillCount << G.Chamber;
        for (int I=0; I<2; ++I)
            Ar << G.Barrel[I] << G.Cocked[I] << G.FillOrder[I];
        int32 Count = int32(G.History.size());
        Ar << Count;
        if (Count < 0 || Count > 64 || G.Next < 0 || G.Next > 1 || G.FillCount < 0 || G.FillCount > 2 ||
            G.FillOrder[0] < 0 || G.FillOrder[0] > 1 || G.FillOrder[1] < 0 || G.FillOrder[1] > 1 ||
            M.Position.ContainsNaN() || !FMath::IsFinite(G.Hp) || !FMath::IsFinite(M.Remaining))
        {
            Ar.SetError();
            return Ar;
        }
        G.History.resize(Count);
        for (auto& Time : G.History) Ar << Time;
        return Ar;
    }
};

struct FCoopWorld
{
    int64 Revision = 0;
    int32 Chapter = 1;
    bool Cache = false, BarrierOpen = false;
    float BarrierLift = 0;
    TArray<FString> Flags;
    TMap<FString,FCoopMember> Members;
    TArray<FCoopMember> Packs;
    TArray<int32> Taken;
    TArray<float> Doors, Gates;
    friend FArchive& operator<<(FArchive& Ar,FCoopWorld& W)
    {
        return Ar << W.Revision << W.Chapter << W.Cache << W.BarrierOpen << W.BarrierLift << W.Flags << W.Members << W.Packs
                  << W.Taken << W.Doors << W.Gates;
    }
};
