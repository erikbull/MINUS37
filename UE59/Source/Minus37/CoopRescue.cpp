#include "Frost.h"
#include "WinterSurface.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

namespace CoopRescue
{
constexpr float Window=30.f, ReviveHp=35.f;
void Loot(FWinterRules& G,const FWinterRules& B)
{
    G.Kit+=B.Kit; G.Serum+=B.Serum; G.Lighters+=B.Lighters; G.Wood+=B.Wood;
    G.Food+=B.Food; G.Med+=B.Med; G.Cigs+=B.Cigs;
    G.Rifle|=B.Rifle; G.Rounds+=B.Rounds+B.RifleLoaded; G.Ammo+=B.Ammo;
    for (int I=0;I<2;++I)
        if (B.Barrel[I]==1)
        {
            if (G.Barrel[I]==1) ++G.Ammo;
            else { G.Barrel[I]=1; G.Cocked[I]=true; }
        }
    G.Mags+=B.Mags;
    const int Total=G.Magazine+B.Magazine;
    G.Magazine=FMath::Min(8,Total);
    G.SpareBullets+=Total-G.Magazine+B.SpareBullets;
}
}

void AFrostPawn::RefreshPacks()
{
    while (PackModels.Num()<Session.Packs.Num())
    {
        auto* Bag=Node(WorldRoot,FVector::ZeroVector);
        Piece(Bag,{0,0,17},{42,31,34},0x78532c);
        Piece(Bag,{0,0,34},{46,33,6},0x9c6a37);
        for (int S:{-1,1}) Piece(Bag,{S*12.,0,20},{4,35,38},0x282728);
        PackModels.Add(Bag);
    }
    for (int I=0;I<PackModels.Num();++I)
    {
        PackModels[I]->SetVisibility(Session.Packs.IsValidIndex(I),true);
        if (Session.Packs.IsValidIndex(I)) PackModels[I]->SetWorldLocation(Session.Packs[I].Position);
    }
}

void AFrostPawn::RescueStep(float D)
{
    if (!HasAuthority() || !Joined || Game.Hp>0) return;
    if (RescueLeft<=0)
    {
        RescueLeft=CoopRescue::Window;
        FVector Landing=FreeFlight ? FlightStart : GetActorLocation();
        Landing.Z=WinterSurface(DistrictOwner(),Landing,Landing.Z);
        SetActorLocation(Landing);
        FreeFlight=false;
        JumpMotion={};
        Game.Hp=0;
        Game.Bag=Menu=Inspect=false;
        if (MovingItem) MovingItem->SetVisibility(false,true);
        MovingItem=nullptr;
        Smoking=Pickup=0;
    }
    RescueLeft-=D;
    if (RescueLeft>0) return;
    auto& Host=DistrictOwner();
    const FVector Origin=GetActorLocation();
    FVector Spawn=Origin;
    bool Found=false;
    for (double Radius:{850.,550.,300.,150.})
    {
        for (int I=0;I<16;++I)
        {
            FVector P=Origin+FRotator(0,I*22.5,0).Vector()*Radius;
            P.Z=WinterSurface(Host,P,Origin.Z);
            if (!Host.Crossing(P.X,P.Y) || FMath::Abs(P.Z-Origin.Z)>450 ||
                !Host.Clear(P+FVector(0,0,40),P+FVector(0,0,165),36)) continue;
            bool Busy=false;
            for (const auto& Enemy:Host.Enemies)
                if (Enemy.Health>0 && FVector::Dist2D(P,Enemy.Root->GetComponentLocation())<350) Busy=true;
            for (TActorIterator<AFrostPawn> It(GetWorld());It;++It)
                if (*It!=this && FVector::Dist2D(P,It->GetActorLocation())<100) Busy=true;
            if (!Busy) { Spawn=P; Found=true; break; }
        }
        if (Found) break;
    }
    auto& Pack=Host.Session.Packs.AddDefaulted_GetRef();
    Capture(Pack);
    Host.RefreshPacks();
    const float Clock=Game.Time;
    Game=FWinterRules{};
    Game.Time=Clock;
    Game.Food=Game.Wood=Game.Lighters=Game.Med=Game.Mags=Game.Magazine=Game.Ammo=0;
    Game.Barrel[0]=Game.Barrel[1]=0;
    Game.Cocked[0]=Game.Cocked[1]=false;
    RescueLeft=0;
    Travel=FVector::ZeroVector;
    JumpMotion={};
    SetActorLocation(Spawn);
    Notify(TEXT("Ваш рюкзак остался на месте гибели"));
}

bool AFrostPawn::RescueAction(bool Use)
{
    if (Game.Hp<=0 || !Joined) return false;
    auto& Host=DistrictOwner();
    const FVector Here=GetActorLocation();
    auto Reach=[&](FVector There)
    {
        const FVector Z(0,0,85);
        return FVector::Dist(Here,There)<=200 && Host.Clear(Here+Z,There+Z);
    };
    for (TActorIterator<AFrostPawn> It(GetWorld());It;++It)
    {
        if (*It==this || !It->Joined || It->RescueLeft<=0 || !Reach(It->GetActorLocation())) continue;
        Hint=FString::Printf(TEXT("E   Поднять товарища   %d с"),FMath::CeilToInt(It->RescueLeft));
        if (Use)
        {
            It->Game.Hp=CoopRescue::ReviveHp;
            It->Travel=FVector::ZeroVector;
            It->RescueLeft=0;
            It->Notify(TEXT("Вас поднял товарищ"));
            Notify(TEXT("Товарищ снова в строю"));
        }
        return true;
    }
    for (int I=0;I<Host.Session.Packs.Num();++I)
    {
        if (!Reach(Host.Session.Packs[I].Position)) continue;
        Hint=TEXT("E   Забрать вещи из рюкзака");
        if (Use)
        {
            CoopRescue::Loot(Game,Host.Session.Packs[I].Rules);
            Host.Session.Packs.RemoveAtSwap(I);
            Host.RefreshPacks();
            Notify(TEXT("Вещи подобраны"));
        }
        return true;
    }
    return false;
}
