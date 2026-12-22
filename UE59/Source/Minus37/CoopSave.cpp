#include "Frost.h"
#include "WinterSurface.h"
#include "Components/SceneComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace CoopSave
{
constexpr uint32 Schema = 0x37370001; // bump if the seeded Timber layout changes
FString Slot(int Index)
{
    const bool Test = FParse::Param(FCommandLine::Get(),TEXT("M37CoopCheck"));
    return FString::Printf(TEXT("Minus37_%s_%d"),Test ? TEXT("CoopTest") : TEXT("Coop"),Index);
}
struct FReader final : FMemoryReader
{
    explicit FReader(const TArray<uint8>& Data) : FMemoryReader(Data) { ArMaxSerializeSize=Data.Num(); }
};
bool Read(int Index,FCoopWorld& Out)
{
    TArray<uint8> Bytes;
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Slot(Index),0) || Bytes.Num()<16 || Bytes.Num()>1048576)
        return false;
    FReader Ar(Bytes);
    uint32 Version=0, Check=0;
    Ar << Version << Check;
    if (Version!=Schema || Check!=FCrc::MemCrc32(Bytes.GetData()+8,Bytes.Num()-8)) return false;
    Ar << Out;
    return !Ar.IsError() && Ar.AtEnd() && Out.Revision>0 && Out.Members.Contains(TEXT("Host"));
}
int Latest(FCoopWorld& Out)
{
    int Best=INDEX_NONE;
    for (int I=0;I<2;++I)
    {
        FCoopWorld Candidate;
        if (Read(I,Candidate) && Candidate.Revision>Out.Revision)
        {
            Best=I;
            Out=MoveTemp(Candidate);
        }
    }
    return Best;
}
}

void AFrostPawn::Capture(FCoopMember& Out) const
{
    Out.Position=FreeFlight ? FlightStart : GetActorLocation();
    Out.Heading=Yaw;
    Out.Pitch=Pitch;
    Out.Remaining=RescueLeft;
    Out.Rules=Game;
    Out.Rules.Bag=false;
}
void AFrostPawn::RestoreMember(const FCoopMember& Data)
{
    Game=Data.Rules;
    Yaw=Data.Heading;
    Pitch=Data.Pitch;
    RescueLeft=Data.Remaining;
    SetActorLocationAndRotation(Data.Position,FRotator(0,Yaw,0));
    Travel=FVector::ZeroVector;
    JumpMotion={};
}
bool AFrostPawn::HasSession() const
{
    FCoopWorld Previous;
    return CoopSave::Latest(Previous)!=INDEX_NONE;
}
bool AFrostPawn::SaveSession()
{
    if (!HasAuthority() || !Coop || Member!=TEXT("Host")) return false;
    FCoopWorld Previous;
    const int Target=CoopSave::Latest(Previous)==0 ? 1 : 0;
    Session.Revision=Previous.Revision+1;
    Session.Cache=HasCache;
    Session.BarrierOpen=PassOpen;
    Session.BarrierLift=PassLift;
    for (TActorIterator<AFrostPawn> It(GetWorld());It;++It)
        if (It->Joined)
        {
            auto& Data=Session.Members.FindOrAdd(It->Member);
            It->Capture(Data);
            if (It->JumpMotion.Airborne) Data.Position.Z=WinterSurface(*this,Data.Position,Data.Position.Z);
        }
    Session.Taken.Reset();
    for (int I=0;I<Items.Num();++I)
        if (Items[I].Kind<0) Session.Taken.Add(I);
    Session.Doors.Reset();
    for (const auto& Door:Doors) Session.Doors.Add(Door.Open ? 1+Door.Fraction : -Door.Fraction);
    Session.Gates.Reset();
    for (const auto& Gate:MillGates) Session.Gates.Add(Gate.Open ? 1+Gate.Slide : -Gate.Slide);
    TArray<uint8> Bytes;
    FMemoryWriter Ar(Bytes);
    uint32 Version=CoopSave::Schema, Check=0;
    Ar << Version << Check << Session;
    if (Ar.IsError() || Bytes.Num()>1048576) return false;
    Check=FCrc::MemCrc32(Bytes.GetData()+8,Bytes.Num()-8);
    Ar.Seek(4);
    Ar << Check;
    FCoopWorld Verify;
    return UGameplayStatics::SaveDataToSlot(Bytes,CoopSave::Slot(Target),0) &&
        CoopSave::Read(Target,Verify) && Verify.Revision==Session.Revision;
}
void AFrostPawn::InitSession()
{
    if (Coop)
    {
        Member=TEXT("Host");
        Joined=true;
        if (ResumeCoop && CoopSave::Latest(Session)!=INDEX_NONE)
        {
            HasCache=Session.Cache;
            return;
        }
    }
    HasCache=CheckRun || Winter::RifleCache(FMath::RandRange(0,999));
}
void AFrostPawn::RestoreDistrict()
{
    if (const auto* Saved=Session.Members.Find(Member)) RestoreMember(*Saved);
    for (int I:Session.Taken)
        if (Items.IsValidIndex(I))
        {
            Items[I].Kind=-1;
            Items[I].Root->SetVisibility(false,true);
        }
    for (int I=0;I<Doors.Num() && I<Session.Doors.Num();++I)
    {
        auto& Door=Doors[I];
        Door.Open=Session.Doors[I]>=1;
        Door.Fraction=Door.Open ? Session.Doors[I]-1 : -Session.Doors[I];
        Door.Pivot->SetRelativeRotation(FRotator(0,Door.Side*90*Door.Fraction,0));
    }
    for (int I=0;I<MillGates.Num() && I<Session.Gates.Num();++I)
    {
        auto& Gate=MillGates[I];
        Gate.Open=Session.Gates[I]>=1;
        Gate.Slide=Gate.Open ? Session.Gates[I]-1 : -Session.Gates[I];
        Gate.Panel->SetWorldLocation(Gate.Center+FVector(Gate.Slide,0,0));
    }
    PassOpen=Session.BarrierOpen;
    PassLift=Session.BarrierLift;
    if (PassArm) PassArm->SetRelativeRotation({0,0,-85.*FMath::SmoothStep(0.f,1.f,PassLift)});
    RefreshPacks();
}
void AFrostPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Joined && HasAuthority() && Leader.IsValid())
        Capture(Leader->Session.Members.FindOrAdd(Member));
    Super::EndPlay(Reason);
}
