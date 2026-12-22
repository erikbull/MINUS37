#include "Player/FrostPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameModeBase.h"
#include "Misc/ConfigCacheIni.h"

AFrostPawn::AFrostPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Body")));
    Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eye->SetupAttachment(RootComponent);
    Eye->SetRelativeLocation(FVector(0, 0, 170));
}

void AFrostPawn::BeginPlay()
{
    Super::BeginPlay();
    GConfig->GetFloat(TEXT("Minus37"), TEXT("Volume"), Volume, GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Minus37"), TEXT("Mouse"), Sensitivity, GGameUserSettingsIni);
    SetActorLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
    CheckRun = FParse::Param(FCommandLine::Get(), TEXT("M37Check"));
    Friendly = !FParse::Param(FCommandLine::Get(), TEXT("M37Hostile"));
    GConfig->GetFloat(TEXT("Minus37"), TEXT("TapeMix"), VHS, GGameUserSettingsIni);
    const auto* Mode = UGameplayStatics::GetGameMode(this);
    const bool Respawn = Mode && UGameplayStatics::HasOption(Mode->OptionsString, TEXT("M37Respawn"));
    AtTitle = !Respawn && !CheckRun && !FParse::Param(FCommandLine::Get(), TEXT("M37HudShots"));
#if !UE_BUILD_SHIPPING
    AtTitle |= FParse::Param(FCommandLine::Get(), TEXT("M37MenuCheck"));
#endif
    if (!AtTitle)
        EnterDistrict();
}

void AFrostPawn::EnterDistrict()
{
    if (WorldRoot)
        return;
    AtTitle = false;
    WorldRoot = Node(nullptr, FVector::ZeroVector);
    City();
    Outfit();
    BuildViewModel();
    if (CheckRun)
        VerifyWorld();
}

void AFrostPawn::Tick(float D)
{
    Super::Tick(D);
    if (AtTitle)
    {
        if (StartRequested)
            EnterDistrict();
        return;
    }
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC)
        return;
    if (!InputReady && PC->PlayerInput)
    {
        PC->SetInputMode(FInputModeGameOnly());
        InputReady = true;
    }
    D = FMath::Min(D, .08f);
    InputStep(D, PC);
    if (Menu || Game.Hp <= 0)
        return;
    Hit -= D;
    NoticeTime -= D;
    if (CheckRun)
        VerifyWorld();
    const FVector Origin = GetActorLocation();

    UpdateSnow(Origin);
    DoorStep(D);
    UpdateSpray(D);
    const bool Hot = UpdateFires(D, Origin);
    AdvanceRules(D, Hot);
    UpdateEnemies(D);
    UpdateLighting();
    UpdatePostProcess();
    UpdateView(D, PC->IsInputKeyDown(EKeys::RightMouseButton));
}
