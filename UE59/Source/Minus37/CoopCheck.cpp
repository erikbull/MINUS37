#include "Frost.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"

#if !UE_BUILD_SHIPPING
void AFrostPawn::CoopCheck()
{
    // Test only the coop slots. This runs on Entry without loading the Timber landscape.
    for (int I=0;I<2;++I)
        UGameplayStatics::DeleteGameInSlot(FString::Printf(TEXT("Minus37_CoopTest_%d"),I),0);
    InitSession();
    WorldRoot=Node(nullptr,FVector::ZeroVector);
    Game.Food=7;
    Session.Chapter=2;
    Session.Flags.Add(TEXT("TestEvent"));
    AFrostPawn* FriendPawn=GetWorld()->SpawnActorDeferred<AFrostPawn>(
        StaticClass(),FTransform(FVector(80,0,0)),nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!FriendPawn) { UE_LOG(LogTemp,Error,TEXT("M37CoopCheck spawn FAIL")); FPlatformMisc::RequestExit(false); return; }
    FriendPawn->SetActorLocation(FVector(80,0,0));
    FriendPawn->Joined=true;
    FriendPawn->Coop=true;
    FriendPawn->Leader=this;
    FriendPawn->Member=TEXT("Guest");
    FriendPawn->Game.Food=4;
    FriendPawn->Game.Hp=0;
    FriendPawn->RescueStep(5);
    bool OK=FriendPawn->RescueLeft==25 && Session.Packs.IsEmpty();
    OK &= SaveSession();
    OK &= RescueAction(true) && FriendPawn->Game.Hp==35 && FriendPawn->Game.Food==4 && Session.Packs.IsEmpty();
    FriendPawn->Game.Hp=0;
    FriendPawn->RescueStep(31);
    OK &= Session.Packs.Num()==1 && FriendPawn->Game.Food==0 && Game.Food==7 && Game.Hp==100;
    OK &= FriendPawn->GetActorLocation().Size2D()>250 && GetActorLocation().IsNearlyZero();
    OK &= SaveSession();
    Session={};
    ResumeCoop=true;
    InitSession();
    RestoreDistrict();
    OK &= Session.Packs.Num()==1 && Session.Chapter==2 && Session.Flags.Contains(TEXT("TestEvent"));
    OK &= RescueAction(true) && !RescueAction(true) && Game.Food==11;
    TArray<uint8> Broken={1,2,3};
    UGameplayStatics::SaveDataToSlot(Broken,TEXT("Minus37_CoopTest_1"),0);
    Session={};
    InitSession();
    RestoreDistrict();
    const auto* Guest=Session.Members.Find(TEXT("Guest"));
    OK &= Guest && Guest->Remaining==25 && Guest->Rules.Food==4 && Game.Food==7 && Session.Packs.IsEmpty();
    UE_LOG(LogTemp,Display,TEXT("M37CoopCheck %s"),OK ? TEXT("PASS") : TEXT("FAIL"));
    FriendPawn->Destroy();
    SetActorTickEnabled(false);
    FPlatformMisc::RequestExit(false);
}
#endif
