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
void AFrostPawn::FirePit(FVector Pos,bool Stove){
 auto* C=Node(WorldRoot,Pos);
 Piece(C,{0,0,Stove?47.:12.},{86,86,Stove?94.:24.},0x49332b,2);
 if(Stove)Piece(C,{0,0,150},{23,23,130},0x313944,2);
 auto* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(C);L->SetRelativeLocation({0,0,115});L->SetLightColor(FLinearColor(1,.27f,.04f));L->SetIntensity(3200);L->SetAttenuationRadius(530);L->RegisterComponent();
 Items.Add(FFrostItem{C,6,50});
}
