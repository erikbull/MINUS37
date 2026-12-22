#include "Frost.h"
#include "EngineUtils.h"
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
void AFrostPawn::SpawnMob(FVector Pos,bool Icy){
 auto& E=Enemies.AddDefaulted_GetRef();E.Root=Node(WorldRoot,Pos);E.Goal=Pos;
 E.Icy=Icy;
 if(Icy)E.Health*=1.5f;
 E.Root->SetRelativeScale3D(FVector(E.Scale()));
 E.Model=NewObject<UProceduralMeshComponent>(this);E.Model->SetupAttachment(E.Root);E.Model->RegisterComponent();PoseEnemy(E,0);
}
void AFrostPawn::Noise(float Radius){
 for(auto& E:DistrictOwner().Enemies)if(FVector::Dist(E.Root->GetComponentLocation(),GetActorLocation())<Radius){
  E.Goal=GetActorLocation();E.Memory=FMath::Clamp(Radius*.0058f,4.f,36.f);
 }
}
void AFrostPawn::UpdateEnemies(float D){
 FVector P=GetActorLocation();
 for(auto& E:Enemies){
  FRotator Rotation=E.Root->GetRelativeRotation();
  if(E.Health<=0){
   Rotation.Roll=FMath::Min(89.,Rotation.Roll+D*160);E.Root->SetRelativeRotation(Rotation);continue;
  }
  FVector A=E.Root->GetComponentLocation();
  AFrostPawn* Target=this;
  if(Coop){
   double Best=DBL_MAX;
   for(TActorIterator<AFrostPawn> It(GetWorld());It;++It)
    if(It->Joined && It->Game.Hp>0 && FVector::DistSquared(A,It->GetActorLocation())<Best){
     Target=*It; P=It->GetActorLocation();Best=FVector::DistSquared(A,P);
    }
   if(Best==DBL_MAX)continue;
  }
  double Dist=(A-P).Size();
  if((E.Frame<16 && Dist<1400) || (E.Frame>=16 && Dist>=1650))
   PoseEnemy(E,E.Frame%16);
  E.Attack-=D;E.Memory-=D;
  if(Friendly){
   // A sound can draw attention, but never start pursuit or an attack.
   FVector Look=E.Goal-A;
   if(E.Memory>0&&!Look.IsNearlyZero())
    E.Root->SetRelativeRotation(FMath::RInterpTo(Rotation,Look.Rotation(),D,4.f));
   if(E.Model){
    double T=Game.Time*1.9+A.Y*.009+A.X*.004;
    E.Model->SetRelativeRotation({1.7*FMath::Sin(T),3*FMath::Cos(T*.55),1.2*FMath::Sin(T*.7)});
   }
   continue;
  }
  bool Seen=Dist<1200&&Clear(A+FVector(0,0,120),P+FVector(0,0,120));
  if(Seen){E.Memory=6;E.Goal=P;}
  if(E.Memory<=0)continue;
  FVector Forward=(E.Goal-A).GetSafeNormal();
  if(!Forward.IsNearlyZero())E.Root->SetRelativeRotation(Forward.Rotation());
  if(Seen&&Dist<165*E.Scale()){
   if(E.Attack<=0){
    E.Attack=1.5f;Target->Hit=.5f;Target->Game.MeleeHit(E.Icy);
    if(E.Icy)Target->Notify(TEXT("Обморожение • Согрейтесь у огня"));
    Sound(115,.35f,true);
   }
   if(E.Model)E.Model->SetRelativeLocation({FMath::Max(0.,E.Attack-1.1)*105.,0,0});
  }else if((A-E.Goal).Size()>50){
   const float Pad=float(32*E.Scale());
   float Speed=Seen?138:116;
   FVector B=A+Forward*Speed*D;
   if(!Clear(A,B,Pad))B=A+FVector(-Forward.Y,Forward.X,0)*Speed*D;
   if(Clear(A,B,Pad))E.Root->SetWorldLocation(B);
   if(E.Model){
    E.Model->SetRelativeLocation(FVector::ZeroVector);
    E.Walk+=D*Speed/116;
    E.Model->SetRelativeRotation({-2.1+1.4*FMath::Sin(E.Walk*9.42),2*FMath::Cos(E.Walk*4.71),2.6*FMath::Sin(E.Walk*4.71)});
    PoseEnemy(E,int(E.Walk*12)%16);
   }
  }
 }
}
