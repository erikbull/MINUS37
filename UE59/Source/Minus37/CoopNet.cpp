#include "Frost.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace CoopNet
{
const TArray<FKey>& Keys()
{
    static const TArray<FKey> List={EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::LeftShift,EKeys::LeftControl,
        EKeys::RightMouseButton,EKeys::E,EKeys::G,EKeys::Q,EKeys::V,EKeys::B,EKeys::SpaceBar,
        EKeys::R,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Tab,EKeys::LeftMouseButton,EKeys::C,EKeys::T};
    return List;
}
}
void AFrostPawn::StartCoop(bool Resume)
{
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Oregon/Timber")),true,
        Resume ? TEXT("listen?M37Load") : TEXT("listen"));
}
bool AFrostPawn::RemoteKey(FKey Key,bool Tap) const
{
    const int I=CoopNet::Keys().IndexOfByKey(Key);
    return I!=INDEX_NONE && ((Tap ? Pressed : Held)&(1<<I))!=0;
}
void AFrostPawn::ServerJoin_Implementation(FGuid Key)
{
    if (!Key.IsValid() || Joined || IsLocallyControlled()) return;
    const FString Id=Key.ToString();
    AFrostPawn* Host=nullptr;
    for (TActorIterator<AFrostPawn> It(GetWorld());It;++It)
    {
        if (It->Member==Id) return;
        if (It->Member==TEXT("Host")) Host=*It;
    }
    if (!Host || !Host->WorldRoot) return;
    Member=Id;
    Leader=Host;
    if (const auto* Saved=Host->Session.Members.Find(Id)) RestoreMember(*Saved);
    else { SetActorLocation(Host->GetActorLocation()); Game.Time=Host->Game.Time; }
    Joined=true;
    ClientReady(Host->HasCache);
    UE_LOG(LogTemp,Display,TEXT("M37 guest joined"));
}
void AFrostPawn::ClientReady_Implementation(bool Cache)
{
    HasCache=Cache;
    Joined=true;
    if (auto* PC=Cast<APlayerController>(GetController()))
        PC->SetInputMode(FInputModeGameOnly());
    EnterDistrict();
}
void AFrostPawn::ServerMove_Implementation(int32 Buttons,float Heading,float AimPitch)
{
    if (!Joined || !FMath::IsFinite(Heading) || !FMath::IsFinite(AimPitch)) return;
    Held=Buttons;
    Yaw=FMath::UnwindDegrees(FMath::Clamp(Heading,-180.f,180.f));
    Pitch=FMath::Clamp(AimPitch,-81.f,81.f);
    LastPacket=GetWorld()->GetTimeSeconds();
}
void AFrostPawn::ServerAction_Implementation(int32 Buttons)
{
    if (Joined && Game.Hp>0) Pressed|=Buttons;
}
void AFrostPawn::MulticastPose_Implementation(bool Fallen)
{
    if (IsLocallyControlled() || GetNetMode()==NM_DedicatedServer) return;
    if (!Marker)
    {
        Marker=Node(GetRootComponent(),FVector::ZeroVector);
        Piece(Marker,{0,0,100},{47,40,82},0x374636,2);
        Piece(Marker,{0,0,158},{34,34,36},0x766550,1);
        for (int I:{-1,1}) Piece(Marker,{0,I*13.,36},{18,18,70},0x292f35,2);
    }
    Marker->SetRelativeScale3D(FVector(1,1,Fallen?.34:1.));
}
void AFrostPawn::ClientSync_Implementation(const TArray<uint8>& Bytes)
{
    if (!WorldRoot || !Joined) return;
    FMemoryReader Ar(Bytes);
    FCoopMember State;
    bool Bag=false;
    Ar << State << Session.Chapter << Bag << Hint << Notice << NoticeTime << Smoking;
    if (Ar.IsError()) return;
    SetActorLocation(State.Position);
    Game=MoveTemp(State.Rules);
    Game.Bag=Bag;
    RescueLeft=State.Remaining;
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("M37NetCheck")))
    {
        if (Hint.Contains(TEXT("Поднять"))) ServerAction(1<<CoopNet::Keys().IndexOfByKey(EKeys::E));
        if (Notice.Contains(TEXT("снова в строю")))
        {
            UE_LOG(LogTemp,Display,TEXT("M37NetCheck guest PASS"));
            FPlatformMisc::RequestExit(false);
        }
    }
#endif
    if (!InputReady) { Yaw=State.Heading; Pitch=State.Pitch; InputReady=true; }
    TArray<int32> Taken;
    TArray<uint8> Open;
    TArray<FVector> Locations;
    Ar << Taken << Open << Locations << PassOpen << PassLift;
    int32 Count=0;
    Ar << Count;
    for (int I=0;I<Count && Enemies.IsValidIndex(I);++I)
    {
        FVector3f Point;
        uint8 Angle=0;
        bool Dead=false;
        Ar << Point << Angle << Dead;
        auto& Enemy=Enemies[I];
        Enemy.Root->SetWorldLocationAndRotation(FVector(Point),
            FRotator(0,FRotator::DecompressAxisFromByte(Angle),Dead ? 89 : 0));
    }
    for (int I:Taken)
        if (Items.IsValidIndex(I) && Items[I].Kind>=0)
        {
            Items[I].Kind=-1;
            Items[I].Root->SetVisibility(false,true);
        }
    int N=0;
    for (auto& Door:Doors) if (Open.IsValidIndex(N)) Door.Open=Open[N++]!=0;
    for (auto& Gate:MillGates) if (Open.IsValidIndex(N)) Gate.Open=Open[N++]!=0;
    Session.Packs.SetNum(Locations.Num());
    for (int I=0;I<Locations.Num();++I) Session.Packs[I].Position=Locations[I];
    RefreshPacks();
}

bool AFrostPawn::CoopTick(float D,APlayerController* PC)
{
    if (!PC) return true;
    if (HasAuthority() && IsLocallyControlled() && !WorldRoot)
    {
        const auto* Mode=UGameplayStatics::GetGameMode(this);
        ResumeCoop=Mode && UGameplayStatics::HasOption(Mode->OptionsString,TEXT("M37Load"));
        EnterDistrict();
    }
    SyncTime-=D;
    if (!HasAuthority())
    {
        if (!IsLocallyControlled()) return true;
        if (!Joined)
        {
            if (SyncTime<=0)
            {
                FString Id;
                FGuid Key;
                GConfig->GetString(TEXT("Minus37"),TEXT("CoopProfile"),Id,GGameUserSettingsIni);
                if (!FGuid::Parse(Id,Key))
                {
                    Key=FGuid::NewGuid();
                    GConfig->SetString(TEXT("Minus37"),TEXT("CoopProfile"),*Key.ToString(),GGameUserSettingsIni);
                    GConfig->Flush(false,GGameUserSettingsIni);
                }
                ServerJoin(Key);
                SyncTime=2;
            }
            return true;
        }
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("M37NetCheck"))) return true;
#endif
        if (!InputReady || !PC->PlayerInput) return true;
        if (PC->WasInputKeyJustPressed(EKeys::Escape)) Menu=!Menu;
        float DX=0,DY=0;
        PC->GetInputMouseDelta(DX,DY);
        if (!Menu && Game.Hp>0)
        {
            Yaw=FMath::UnwindDegrees(Yaw+DX*.145f*Sensitivity);
            Pitch=FMath::Clamp(Pitch+DY*.145f*Sensitivity,-81.f,81.f);
        }
        SetActorRotation(FRotator(0,Yaw,0));
        Eye->SetRelativeRotation(FRotator(Pitch,0,0));
        int32 Buttons=0, Actions=0;
        if (!Menu && Game.Hp>0)
            for (int I=0;I<CoopNet::Keys().Num();++I)
            {
                const FKey& Key=CoopNet::Keys()[I];
                if (PC->IsInputKeyDown(Key)) Buttons|=1<<I;
                if (PC->WasInputKeyJustPressed(Key)) Actions|=1<<I;
            }
        if (SyncTime<=0 || Actions) { ServerMove(Buttons,Yaw,Pitch); SyncTime=.033f; }
        if (Actions) ServerAction(Actions);
        return false;
    }
    if (!Joined || (!Leader.IsValid() && Member!=TEXT("Host"))) return true;
#if !UE_BUILD_SHIPPING
    if (!Leader.IsValid() && FParse::Param(FCommandLine::Get(),TEXT("M37NetCheck")))
    {
        if (Game.Hp==35 && Session.Packs.IsEmpty() && GetWorld()->GetTimeSeconds()-LastPacket>3)
        {
            UE_LOG(LogTemp,Display,TEXT("M37NetCheck host PASS"));
            FPlatformMisc::RequestExit(false);
        }
        if (Game.Hp<=0) LastPacket=GetWorld()->GetTimeSeconds();
        return true;
    }
#endif
    RescueStep(D);
    if (SyncTime<=0) MulticastPose(RescueLeft>0);
    if (!Leader.IsValid())
    {
        if (SyncTime<=0) SyncTime=.15f;
        return false;
    }
    D=FMath::Min(D,.08f);
    if (GetWorld()->GetTimeSeconds()-LastPacket>.35) Held=0;
    NoticeTime-=D;
    Smoking=FMath::Max(0.f,Smoking-D);
    if (Game.Hp>0)
    {
        InputStep(D,PC);
        bool Hot=false;
        for (const auto& Item:Leader->Items)
            if (Item.Kind==6 && Item.Fuel>0 && FVector::Dist(Item.Root->GetComponentLocation(),GetActorLocation())<400)
                Hot=true;
        Game.Step(D,Hot);
    }
    Pressed=0;
    if (SyncTime<=0)
    {
        SyncTime=.08f;
        TArray<uint8> Data, Open;
        TArray<int32> Taken;
        TArray<FVector> Locations;
        for (int I=0;I<Leader->Items.Num();++I) if (Leader->Items[I].Kind<0) Taken.Add(I);
        for (const auto& Door:Leader->Doors) Open.Add(Door.Open);
        for (const auto& Gate:Leader->MillGates) Open.Add(Gate.Open);
        for (const auto& Pack:Leader->Session.Packs) Locations.Add(Pack.Position);
        FCoopMember State;
        Capture(State);
        FMemoryWriter Ar(Data);
        Ar << State << Leader->Session.Chapter << Game.Bag << Hint << Notice << NoticeTime << Smoking << Taken << Open << Locations << Leader->PassOpen << Leader->PassLift;
        int32 Count=Leader->Enemies.Num();
        Ar << Count;
        for (const auto& Enemy:Leader->Enemies)
        {
            FVector3f Point(Enemy.Root->GetComponentLocation());
            uint8 Angle=FRotator::CompressAxisToByte(Enemy.Root->GetComponentRotation().Yaw);
            bool Dead=Enemy.Health<=0;
            Ar << Point << Angle << Dead;
        }
        ClientSync(Data);
    }
    return true;
}
