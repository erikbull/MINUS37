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
void AFrostPawn::Sound(float Hz,float Seconds,bool Blast){
 if(Volume<=0)return;
 auto* W=NewObject<USoundWaveProcedural>(this);W->SetSampleRate(24000);W->NumChannels=1;
 TArray<int16> Samples;float Filtered=0;
 for(int I=0;I<int(Seconds*24000);I++){
  float T=I/24000.f;Filtered=.74f*Filtered+.26f*FMath::FRandRange(-1.f,1.f);
  Samples.Add(int16(15000*(Filtered*(Blast?1.3f:.4f)+.35f*FMath::Sin(T*Hz*6.283f))*FMath::Exp(-5*T/Seconds)));
 }
 W->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2);
 if(auto* Voice=UGameplayStatics::SpawnSound2D(this,W,Volume))Voice->FadeOut(Seconds,0);
}
