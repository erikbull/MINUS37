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
void AFrostPawn::MakeRifle(USceneComponent* Parent){
 Piece(Parent,{-22,0,-3},{61,7,12},0x693b29,1);
 Piece(Parent,{8,0,0},{46,6,7},0x38414a);
 Piece(Parent,{46,0,1},{3,3,68},0x252a32,2)->SetRelativeRotation({90,0,0});
 Piece(Parent,{4,0,6},{12,3,7},0x22252c);
 for(int X:{-11,4,19})Piece(Parent,{double(X),0,10},FVector(X==4?4:7,X==4?4:7,X==4?30:8),0x171d24,2)->SetRelativeRotation({90,0,0});
}
void AFrostPawn::Shoot(){
 int Slot=Game.Fire();if(Slot<0)return; if(Slot<2){ShotSide=Slot;ShotAge=0;}
 Noise(5200);Sound(63,.48f,true);
 FVector From=Eye->GetComponentLocation();
 for(int I=0;I<(Game.Shotgun()?9:1);I++){
  float A=I*2.4f,R=.052f*FMath::Sqrt(I/8.f);
  FVector Dir=Eye->GetComponentQuat().RotateVector(FVector(1,R*FMath::Cos(A),R*FMath::Sin(A)).GetSafeNormal());
  double End=6500;
  for(double T=25;T<=6500;T+=25)if(!Clear(From,From+Dir*T)||From.Z+Dir.Z*T<0){End=T;break;}
  FFrostEnemy* Victim=nullptr;
  for(auto& E:DistrictOwner().Enemies)if(E.Health>0){
   const double Half=E.Icy?92.25*E.Scale():100.;
   FVector Center=E.Root->GetComponentLocation()+FVector(0,0,Half);
   double D=FVector::DotProduct(Center-From,Dir);
   FVector Q=Center-(From+Dir*D);
   if(D>0&&D<End&&Q.Size2D()<34*E.Scale()&&FMath::Abs(Q.Z)<Half){Victim=&E;End=D;}
  }
  FVector Point=From+Dir*End;
  if(I<3&&!Leader.IsValid())DrawDebugLine(GetWorld(),Game.Pistol?Sidearm->GetComponentLocation():Game.ScopedGun?LongGun->GetComponentLocation():Flare->GetComponentLocation(),Point,FColor(255,209,111),false,.06f,0,1.3f);
  if(Victim){
   Victim->Health-=Game.Pistol?39:Game.ScopedGun?145:24*FMath::Clamp(1-End/5500.,.34,1.);
   DistrictOwner().Splat(Point,Dir);
  }
 }
}
