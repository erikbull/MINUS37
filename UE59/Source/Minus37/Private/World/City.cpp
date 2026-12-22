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
void AFrostPawn::City(){
 auto* Ground=Piece(WorldRoot,{3000,0,-12},{18400,12400,24},0xddecf3);
 Ground->SetMaterial(0,Finish(Ground,0xd7e2ea,TEXT("Snowpack"),.91f,46,31));
 Sun=NewObject<UDirectionalLightComponent>(this);Sun->SetMobility(EComponentMobility::Movable);Sun->SetupAttachment(WorldRoot);Sun->SetWorldRotation(FRotator(-22,-51,0));Sun->RegisterComponent();Sun->SetAtmosphereSunLight(true);
 auto* Sky=NewObject<USkyAtmosphereComponent>(this);Sky->SetupAttachment(WorldRoot);Sky->RegisterComponent();
 auto* Bounce=NewObject<USkyLightComponent>(this);Bounce->SetupAttachment(WorldRoot);Bounce->SetMobility(EComponentMobility::Movable);Bounce->RegisterComponent();
 Bounce->SetIntensity(2.35f);Bounce->RecaptureSky();
 auto* Fog=NewObject<UExponentialHeightFogComponent>(this);ValleyFog=Fog;Fog->SetupAttachment(WorldRoot);Fog->SetFogDensity(.32f);Fog->SetFogHeightFalloff(.19f);Fog->SetVolumetricFog(true);Fog->SetVolumetricFogDistance(10500);Fog->SetVolumetricFogExtinctionScale(.23f);Fog->RegisterComponent();
 FRandomStream Random(37);
 const uint32 Wall[]={0x475f65,0x885749,0x4c6079,0x967855};
 for(int I=-2;I<=2;I++){
  for(int Axis=0;Axis<2;Axis++){
   auto* Road=Node(WorldRoot,Axis?FVector(2400.*I,0,0):FVector(3000,2400.*I,1));
   if(Axis)Road->SetRelativeRotation({0,90,0});
   auto* Packed=Piece(Road,{0,0,0},{Axis?12100.:18100.,870,2},0xb8c9d6);
   Packed->SetMaterial(0,Finish(Packed,0xc0cfdd,TEXT("Road"),.89f,Axis?15:23,1));
  }
  for(int J=-2;J<=2;J++){
   FVector A(I*2400,J*2400,0);
   if((I+J)%3!=0&&!(I==2&&J==0)){
    // Two specific encounters replace regular walkers in the 16-slot district.
    if(I==1&&J==0)SpawnMob({830,-145,0},true);
    else SpawnMob(A,I==-1&&J==-1);
   }
   if(I==2||J==2)continue;
   A+=FVector(1200,1200,0);
   int H=300*Random.RandRange(2,5);
   if(J==0||J==-2)Car(A+FVector(-130,-870,0),I%2?0x793f35:0x435762);
   const auto FinishColor=Wall[Random.RandRange(0,3)];
   if((I+J)%2==0)Cabin(A,H,FinishColor,(I+2)*4+J+2);
   for(int S:{-1,1}){
    FVector Tree=A+FVector(816*S,620*S,0);
    StreetTrees.Add(Tree);
    Blocks.Add(FBox(Tree-FVector(13,13,0),Tree+FVector(13,13,360)));
   }

  }
 }
 for(int S:{-1,1}){
  for(int K=-2;K<=4;K++){
   FVector Base(K*2400+380,S*421,0);
   Piece(WorldRoot,Base+FVector(0,0,365),{23,23,730},0x554539,2);
   Blocks.Add(FBox(Base-FVector(12,12,0),Base+FVector(12,12,730)));
   Piece(WorldRoot,Base+FVector(0,0,681),{14,163,14},0x47372c);
   if(K==4)continue;
   for(int Side:{-1,1})for(int Seg=0;Seg<14;Seg++){
    auto Cable=[&](double T){return Base+FVector(2400*T,Side*64,696-490*T*(1-T));};
    FVector A=Cable(Seg/14.),B=Cable((Seg+1)/14.);
    Piece(WorldRoot,(A+B)*.5,{(B-A).Size()+1,2.7,2.7},0x22262b)->SetRelativeRotation((B-A).Rotation());
   }
  }
 }
 Outskirts();
 SpawnMob({1300,95,0});Noise(1400);
 if(CheckRun||Winter::RifleCache(FMath::RandRange(0,999))){
  auto* Loot=Node(WorldRoot,{4800,0,12});
  MakeRifle(Loot);Items.Add({Loot,7,0});
 }
 const uint32 Tint[]={0x914123,0xeac341,0x324d37,0x28c5bd,0xac3636,0xeee1b2};
 for(int I=0;I<180;I++){
  FVector Pos=I<6?FVector(215,I*62-160,26):FVector(Random.FRandRange(-5650,5650),2400*Random.RandRange(-2,2)+Random.FRandRange(-310,310),26);
  if(I>=120)Pos.X=Random.FRandRange(5800,11700);
  if(I>=120&&I<120+Ruins.Num())Pos=Ruins[I-120]+FVector(254,-120,4);
  int K=I%17==8?11:I%6;
  Pos.Z=I>=120&&I<120+Ruins.Num()?5.:3.;
  auto* Obj=Node(WorldRoot,Pos);
  if(K==0){
   for(int J=0;J<3;J++)Piece(Obj,{0,9.*J-9,5},{10,10,39},0x785641,2)->SetRelativeRotation({90,0,0});
  }else if(K==3||K==4){
   double R=K==3?9:15;
   Piece(Obj,{0,0,9},{R,R,18},Tint[K],2);
   Piece(Obj,{0,0,9},{R+.3,R+.3,10},0xe5dfcf,2);
   Piece(Obj,{0,0,19},{R,R,2},0x888d91,2);
   if(K==3){
    Piece(Obj,{-5,0,9},{1,6,2},0xaf2025);
    Piece(Obj,{-5,0,9},{1,2,6},0xaf2025);
   }
  }else if(K==2){
   Piece(Obj,{0,0,6},{14,22,12},Tint[K]);
   for(int J=0;J<5;J++)Piece(Obj,{0,J*4.-8,13},{3.6,3.6,6},0xa98544,2);
  }else{
   Piece(Obj,{0,0,7},{7,11,14},K==11?0x323d46:Tint[K]);
   Piece(Obj,{0,0,14},{7.4,11.4,4},K==5?0x912716:0x878880);
  }
  Items.Add(FFrostItem{Obj,K,0});
 }
}
