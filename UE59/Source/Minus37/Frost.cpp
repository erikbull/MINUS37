#include "Frost.h"
#include "TimberLots.h"
#include "ValleyWeather.h"
#include "FrostlineWidget.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Engine.h"
#include "Misc/Paths.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "Serialization/MemoryReader.h"
#include "Modules/ModuleManager.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Minus37, "Minus37");

AFrostMode::AFrostMode(){DefaultPawnClass=AFrostPawn::StaticClass();HUDClass=AFrostHUD::StaticClass();GameStateClass=AValleyWeather::StaticClass();}
AFrostPawn::AFrostPawn(){
 PrimaryActorTick.bCanEverTick=true; bReplicates=true; SetReplicateMovement(true); bAlwaysRelevant=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Body")));
 Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));Eye->SetupAttachment(RootComponent);
 Eye->SetRelativeLocation(FVector(0,0,170));
}
void AFrostPawn::BeginPlay(){
 Super::BeginPlay();
 GConfig->GetFloat(TEXT("Minus37"),TEXT("Volume"),Volume,GGameUserSettingsIni);
 GConfig->GetFloat(TEXT("Minus37"),TEXT("Mouse"),Sensitivity,GGameUserSettingsIni);
 SetActorLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
 CheckRun=FParse::Param(FCommandLine::Get(),TEXT("M37Check"));
 HudCheck=FParse::Param(FCommandLine::Get(),TEXT("M37HUD"));
 CheckRun|=HudCheck;
 Friendly=!FParse::Param(FCommandLine::Get(),TEXT("M37Hostile"));
 GConfig->GetFloat(TEXT("Minus37"),TEXT("TapeMix"),VHS,GGameUserSettingsIni);
 GConfig->GetFloat(TEXT("Minus37"),TEXT("HudScale"),HudScale,GGameUserSettingsIni);
 HudScale=FMath::Clamp(HudScale,.8f,1.8f);
 GConfig->GetBool(TEXT("Minus37"),TEXT("PinCritical"),PinCritical,GGameUserSettingsIni);
 GConfig->GetBool(TEXT("Minus37"),TEXT("FPS"),ShowFPS,GGameUserSettingsIni);
 if(HudCheck){ShowFPS=false;HudScale=1;PinCritical=true;}
 const auto* Mode=UGameplayStatics::GetGameMode(this);
 Coop=GetNetMode()!=NM_Standalone;
 if(Coop && (GetNetMode()==NM_Client || !IsLocallyControlled()))return;
 ResumeCoop=Mode&&UGameplayStatics::HasOption(Mode->OptionsString,TEXT("M37Load"));
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("M37CoopCheck"))){Coop=true;CoopCheck();return;}
#endif
 AtTitle=!Coop && !CheckRun && !FParse::Param(FCommandLine::Get(),TEXT("M37HudShots")) && !(Mode && UGameplayStatics::HasOption(Mode->OptionsString,TEXT("M37Respawn")));
#if !UE_BUILD_SHIPPING
 AtTitle|=FParse::Param(FCommandLine::Get(),TEXT("M37MenuCheck"));
#endif
 if(!AtTitle)EnterDistrict();
}
void AFrostPawn::EnterDistrict(){
 if(WorldRoot)return;
 AtTitle=false;
 if(HasAuthority())InitSession();
#if !UE_BUILD_SHIPPING
 if(Coop && FParse::Param(FCommandLine::Get(),TEXT("M37NetCheck"))){
  WorldRoot=Node(nullptr,FVector::ZeroVector);
  if(HasAuthority()){Game.Hp=0;RescueStep(1);}
  return;
 }
#endif
 WorldRoot=Node(nullptr,FVector::ZeroVector);City();Valley();Outfit();
 Gun=Node(Eye,{32,15,-14});Barrels=Node(Gun,{5,0,0});
 Flare=Node(Barrels,{27,0,3.33});
 auto* Flash=NewObject<UPointLightComponent>(this);
 Flash->SetMobility(EComponentMobility::Movable);Flash->SetupAttachment(Flare);
 Flash->SetRelativeLocation({7,0,0});Flash->SetIntensity(4600);Flash->SetAttenuationRadius(345);
 Flash->SetLightColor(FLinearColor(1,.4f,.095f));Flash->SetCastShadows(false);
 Flash->SetVolumetricScatteringIntensity(0);Flash->RegisterComponent();
 Flare->SetVisibility(false,true);
 LongGun=Node(Eye,{50,14,-16});MakeRifle(LongGun);LongGun->SetVisibility(false,true);
 Glove=Node(Eye,{33,-12,-23});
 Shell=Node(Glove,{8,0,4});
 Equipment();
 WinterPass();
 if(!CheckRun||FParse::Param(FCommandLine::Get(),TEXT("M37Pass"))){
  Yaw=180;Pitch=2;
  SetActorLocationAndRotation({-30000,0,Terrain(-30000,0)},{0,180,0});
 }
 if(Coop && HasAuthority())RestoreDistrict();
 if(CheckRun&&!HudCheck)VerifyWorld();
}
