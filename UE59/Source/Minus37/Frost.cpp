#include "Frost.h"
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

AFrostMode::AFrostMode(){DefaultPawnClass=AFrostPawn::StaticClass();HUDClass=AFrostHUD::StaticClass();}
AFrostPawn::AFrostPawn(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Body")));
 Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));Eye->SetupAttachment(RootComponent);
 Eye->SetRelativeLocation(FVector(0,0,170));
}
USceneComponent* AFrostPawn::Node(USceneComponent* Parent,FVector Loc){
 auto* C=NewObject<USceneComponent>(this);if(Parent)C->SetupAttachment(Parent);
 C->SetRelativeLocation(Loc);C->RegisterComponent();return C;
}
static UMaterialInstanceDynamic* Paint(UPrimitiveComponent* C,FColor Color,FVector Size=FVector::ZeroVector,bool Wood=false){
 auto* Base=Size.IsZero()?nullptr:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Winter/WinterSurface.WinterSurface"));
 bool Grain=Base!=nullptr;
 if(!Base)Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 if(!Base)return nullptr;
 auto* M=UMaterialInstanceDynamic::Create(Base,C);
 if(Grain){
  if(Wood)M->SetTextureParameterValue(TEXT("Grain"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/Winter/Timber.Timber")));
  double Repeat=Wood?180.:310.;
  M->SetScalarParameterValue(TEXT("UScale"),FMath::Max(1.,FMath::Max(Size.X,Size.Y)/Repeat));
  M->SetScalarParameterValue(TEXT("VScale"),FMath::Max(1.,(Size.Z<30?Size.Y:Size.Z)/Repeat));
 }
 M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Color));return M;
}
UStaticMeshComponent* AFrostPawn::Piece(USceneComponent* Parent,FVector Loc,FVector Size,uint32 RGB,int Shape){
 const TCHAR* Paths[]={TEXT("/Engine/BasicShapes/Cube.Cube"),TEXT("/Engine/BasicShapes/Sphere.Sphere"),TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),TEXT("/Engine/BasicShapes/Cone.Cone")};
 auto* C=NewObject<UStaticMeshComponent>(this);
 C->SetupAttachment(Parent);C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Paths[Shape]));
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetRelativeLocation(Loc);C->SetRelativeScale3D(Size/100.);
 bool Wood=RGB==0x733e27||RGB==0x894122||RGB==0x785641||RGB==0x996c49||RGB==0x693b29;
 C->SetMaterial(0,Paint(C,FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255),Wood||Size.GetMax()>220?Size:FVector::ZeroVector,Wood));
 C->RegisterComponent();return C;
}
void AFrostPawn::ReadWalk(){
 TArray<uint8> Bytes;
 if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Runtime/walk.m37"))))return;
 FMemoryReader R(Bytes);
 int32 Count,N,K;R<<Count<<N<<K;if(Count!=16||N!=11008||K!=18)return;
 for(int32 I=0;I<K;I++){
  int32 Red,Green,Blue,L;R<<Red<<Green<<Blue<<L;
  if(L<0||L>51000||L%3)return;
  auto& Part=Parts.AddDefaulted_GetRef();Part.Tint=FColor(Red,Green,Blue);
  TMap<int32,int32> Map;
  for(int32 J=0;J<L;J++){
   int32 Id;R<<Id;if(Id<0||Id>=N)return;
   if(!Map.Contains(Id))Map.Add(Id,Part.Remap.Add(Id));
   Part.Indices.Add(Map[Id]);if(J%3==2)Part.Indices.Swap(J,J-1);
  }
 }
 if(R.TotalSize()-R.Tell()!=Count*N*6)return;
 for(int I=0;I<Count;I++){
  auto& V=Frames.AddDefaulted_GetRef();
  for(int J=0;J<N;J++){int16 X,Y,Z;R<<X<<Y<<Z;V.Emplace(X*.1,Y*.1,Z*.1);}
 }
 // Source GLB materials and UVs share the same vertex order as walk.m37.
 // Keep the baked palette if the optional higher-detail mapping is missing.
 TArray<uint8> Extra;
 if(!FFileHelper::LoadFileToArray(Extra,*(FPaths::ProjectContentDir()/TEXT("Runtime/walker.uv")))||Extra.Num()!=291344)return;
 FMemoryReader Data(Extra);
 TArray<FVector2D> Coords;
 for(int I=0;I<N;I++){float U,V;Data<<U<<V;Coords.Emplace(U,V);}
 TArray<FWalkerPart> Mapped;
 for(int I=0;I<6;I++){
  int32 Red,Green,Blue,L;Data<<Red<<Green<<Blue<<L;
  if(L<=0||L%3||L*4LL>Data.TotalSize()-Data.Tell())return;
  auto& Part=Mapped.AddDefaulted_GetRef();Part.Tint=FColor(Red,Green,Blue);
  TMap<int32,int32> Map;
  for(int J=0;J<L;J++){
   int32 Id;Data<<Id;if(Id<0||Id>=N)return;
   if(!Map.Contains(Id)){Map.Add(Id,Part.Remap.Add(Id));Part.UV.Add(Coords[Id]);}
   Part.Indices.Add(Map[Id]);if(J%3==2)Part.Indices.Swap(J,J-1);
  }
 }
 if(!Data.IsError()&&Data.AtEnd())Parts=MoveTemp(Mapped);
}
void AFrostPawn::PoseEnemy(FFrostEnemy& E,int Index){
 if(!E.Model||Index==E.Frame)return;
 TArray<FColor> Colors;TArray<FProcMeshTangent> Tangents;
 for(int J=0;J<Parts.Num();J++){
  auto& P=Parts[J];const auto& UV=P.UV;TArray<FVector> V,Normals;
  for(int Id:P.Remap)V.Add(Frames[Index][Id]);
  Normals.Init(FVector::ZeroVector,V.Num());
  for(int T=0;T<P.Indices.Num();T+=3){
   int A=P.Indices[T],B=P.Indices[T+1],C=P.Indices[T+2];
   FVector Face=FVector::CrossProduct(V[C]-V[A],V[B]-V[A]);
   Normals[A]+=Face;Normals[B]+=Face;Normals[C]+=Face;
  }
  for(auto& Value:Normals)Value=Value.GetSafeNormal();
  if(E.Frame<0){
   E.Model->CreateMeshSection(J,V,P.Indices,Normals,UV,Colors,Tangents,false);
   auto* M=J==0&&UV.Num()?Finish(E.Model,0xffffff,TEXT("Walker"),.77f):Paint(E.Model,P.Tint); E.Model->SetMaterial(J,M);
  }else E.Model->UpdateMeshSection(J,V,Normals,UV,Colors,Tangents);
 }
 E.Frame=Index;
}
void AFrostPawn::SpawnEnemy(FVector Pos,int Kind){
 auto& E=Enemies.AddDefaulted_GetRef();E.Root=Node(WorldRoot,Pos);E.Kind=Kind;E.Goal=Pos;
 if(Kind==Snowball){
  E.Health=35;
  E.Ball=Piece(E.Root,{0,0,27.5},FVector(55),0xe8faff,1);
  Piece(E.Ball,{37,0,27},FVector(14),0x92aec8,1);
 }else if(!Kind&&Frames.Num()){
  E.Model=NewObject<UProceduralMeshComponent>(this);E.Model->SetupAttachment(E.Root);E.Model->RegisterComponent();PoseEnemy(E,0);
 }else{
  for(int I=0;I<3;I++)Piece(E.Root,{0,0,55.+I*60},FVector(116-I*24),Kind?0xd9eaf4:0xa83425,1);
  for(int S:{-1,1})Piece(E.Root,{32,S*12.,182},FVector(8),0x650813,1);
  Piece(E.Root,{0,0,209},{75,75,18},0x192331,2);
  Piece(E.Root,{0,0,148},{98,98,19},0x822331,2);
  Piece(E.Root,{44,0,169},{32,11,11},0xd97328,1);
  for(int S:{-1,1})Piece(E.Root,{0,S*62.,124},{6,6,85},0x48342c,2)->SetRelativeRotation({0,0,S*-55.});
  if(Kind==Sniper)MakeRifle(Node(E.Root,{54,32,144}));
 }
}
void AFrostPawn::MakeRifle(USceneComponent* Parent){
 Piece(Parent,{-22,0,-3},{61,7,12},0x693b29,1);
 Piece(Parent,{8,0,0},{46,6,7},0x38414a);
 Piece(Parent,{46,0,1},{3,3,68},0x252a32,2)->SetRelativeRotation({90,0,0});
 Piece(Parent,{4,0,6},{12,3,7},0x22252c);
 for(int X:{-11,4,19})Piece(Parent,{double(X),0,10},FVector(X==4?4:7,X==4?4:7,X==4?30:8),0x171d24,2)->SetRelativeRotation({90,0,0});
}
void AFrostPawn::FirePit(FVector Pos,bool Stove){
 auto* C=Node(WorldRoot,Pos);
 Piece(C,{0,0,Stove?47.:12.},{86,86,Stove?94.:24.},0x49332b,2);
 if(Stove)Piece(C,{0,0,150},{23,23,130},0x313944,2);
 auto* L=NewObject<UPointLightComponent>(this);L->SetupAttachment(C);L->SetRelativeLocation({0,0,115});L->SetLightColor(FLinearColor(1,.27f,.04f));L->SetIntensity(3200);L->SetAttenuationRadius(530);L->RegisterComponent();
 Items.Add(FFrostItem{C,6,50});
}
void AFrostPawn::City(){
 Piece(WorldRoot,{0,0,-12},{12400,12400,24},0xddecf3);
 Sun=NewObject<UDirectionalLightComponent>(this);Sun->SetupAttachment(WorldRoot);Sun->SetWorldRotation(FRotator(-22,-51,0));Sun->RegisterComponent();Sun->SetAtmosphereSunLight(true);
 auto* Sky=NewObject<USkyAtmosphereComponent>(this);Sky->SetupAttachment(WorldRoot);Sky->RegisterComponent();
 auto* Bounce=NewObject<USkyLightComponent>(this);Bounce->SetupAttachment(WorldRoot);Bounce->SetMobility(EComponentMobility::Movable);Bounce->RegisterComponent();
 Bounce->SetIntensity(3.2f);Bounce->RecaptureSky();
 auto* Fog=NewObject<UExponentialHeightFogComponent>(this);Fog->SetupAttachment(WorldRoot);Fog->SetFogDensity(.21f);Fog->SetFogHeightFalloff(.19f);Fog->RegisterComponent();
 FRandomStream Random(37);
 const uint32 Wall[]={0x475f65,0x885749,0x4c6079,0x967855};
 for(int I=-2;I<=2;I++){
  for(int Axis=0;Axis<2;Axis++){
   auto* Road=Node(WorldRoot,Axis?FVector(2400.*I,0,0):FVector(0,2400.*I,1));
   if(Axis)Road->SetRelativeRotation({0,90,0});
   auto* Packed=Piece(Road,{0,0,0},{12100,870,2},0xb8c9d6);
   Packed->SetMaterial(0,Finish(Packed,0xc0cfdd,TEXT("Road"),.89f,15,1));
  }
  for(int J=-2;J<=2;J++){
   FVector A(I*2400,J*2400,0);
   if(I||J)SpawnEnemy(A,I==2&&J==0?2:((I+J)%3==0?1:0));
   if(I==2||J==2)continue;
   A+=FVector(1200,1200,0);
   int H=300*Random.RandRange(2,5);
   if(J==0||J==-2)Car(A+FVector(-130,-870,0),I%2?0x793f35:0x435762);
   Cabin(A,H,Wall[Random.RandRange(0,3)],(I+2)*4+J+2);
   Piece(WorldRoot,A+FVector(0,0,H),{1450,1450,45},0xf3faff);
   Piece(WorldRoot,A+FVector(-388,353,H+77),{106,133,143},0x645952);
   Piece(WorldRoot,A+FVector(-388,353,H+153),{130,154,17},0xe4e9ef);
   for(int S:{-1,1}){
    for(int Z=180;Z<H;Z+=300)for(int W:{-480,-180,180,480}){
     uint32 Glass=Random.FRand()<.13f?0xffbe6e:0x233d51;
     Piece(WorldRoot,A+FVector(702*S,W,Z),{10,151,134},Glass);
     Piece(WorldRoot,A+FVector(W,702*S,Z),{151,10,134},Glass);
     Piece(WorldRoot,A+FVector(W,710*S,Z-68),{175,31,11},0xc5d5e0);
     Piece(WorldRoot,A+FVector(W,709*S,Z),{8,8,136},0x4f4441);
     Piece(WorldRoot,A+FVector(W,710*S,Z+20),{155,9,7},0x4f4441);
     Piece(WorldRoot,A+FVector(W,712*S,Z+72),{175,31,9},0x3c3938);
     if(Z==180&&W==-480){
      for(int Board:{-1,1})Piece(WorldRoot,A+FVector(W,719*S,Z+Board*27),{189,7,24},0x785641)->SetRelativeRotation({Board*11.,0,0});
     }
    }
    for(int Corner:{-1,1}){
     Piece(WorldRoot,A+FVector(Corner*655,S*714,H*.5),{15,15,double(H)},0x474b4b,2);
     for(int Z=100;Z<H;Z+=300)Piece(WorldRoot,A+FVector(Corner*655,S*714,Z),{20,20,7},0x76604d,2);
    }
    Piece(WorldRoot,A+FVector(0,S*708,316),{1435,46,24},0x534c46);
    Piece(WorldRoot,A+FVector(0,S*718,332),{1445,51,14},0xc5d5e0);
    for(int K=0;K<12;K++){
     double L=17.+FMath::Abs((I*15+J*37+K*77)%58);
     Piece(WorldRoot,A+FVector(311+K*18,S*743,315-L*.5),{6,6,L},0x9caec0,3)->SetRelativeRotation({180,0,0});
    }
    FVector Tree=A+FVector(816*S,620*S,0);
    Piece(WorldRoot,Tree+FVector(0,0,184),{26,26,368},0x48312a,2);
    Blocks.Add(FBox(Tree-FVector(13,13,0),Tree+FVector(13,13,360)));
    for(int B=0;B<5;B++){
     double L=145.-B*23;
     for(int K=0;K<5;K++){
      FRotator R(-20.-B*5,K*72.+B*51.,0);
      FVector V=Tree+FVector(0,0,135+B*63)+R.Vector()*L*.38;
      Piece(WorldRoot,V,{L*1.6,L*.73,56},0x1d4140,1)->SetRelativeRotation(R);
      Piece(WorldRoot,V+FVector(0,0,19),{L*1.5,L*.69,40},0xd0dee6,1)->SetRelativeRotation(R);
     }
    }
   }

  }
 }
 for(int S:{-1,1}){
  for(int K=-2;K<=2;K++){
   FVector Base(K*2400+380,S*421,0);
   Piece(WorldRoot,Base+FVector(0,0,365),{23,23,730},0x554539,2);
   Blocks.Add(FBox(Base-FVector(12,12,0),Base+FVector(12,12,730)));
   Piece(WorldRoot,Base+FVector(0,0,681),{14,163,14},0x47372c);
   if(K==2)continue;
   for(int Side:{-1,1})for(int Seg=0;Seg<14;Seg++){
    auto Cable=[&](double T){return Base+FVector(2400*T,Side*64,696-490*T*(1-T));};
    FVector A=Cable(Seg/14.),B=Cable((Seg+1)/14.);
    Piece(WorldRoot,(A+B)*.5,{(B-A).Size()+1,2.7,2.7},0x22262b)->SetRelativeRotation((B-A).Rotation());
   }
  }
 }
 SpawnEnemy({1300,95,0},0);Noise(1400);
 if(CheckRun||Winter::SpawnBall(FMath::RandRange(0,999)))SpawnEnemy({-2400,0,0},Snowball);
 const uint32 Tint[]={0x914123,0xeac341,0x324d37,0x28c5bd,0xac3636,0xeee1b2};
 for(int I=0;I<120;I++){
  FVector Pos=I<6?FVector(215,I*62-160,26):FVector(Random.FRandRange(-5650,5650),2400*Random.RandRange(-2,2)+Random.FRandRange(-310,310),26);
  int K=I%17==8?11:I%6;
  Pos.Z=3;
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
void AFrostPawn::BeginPlay(){
 Super::BeginPlay();
 GConfig->GetFloat(TEXT("Minus37"),TEXT("Volume"),Volume,GGameUserSettingsIni);
 GConfig->GetFloat(TEXT("Minus37"),TEXT("Mouse"),Sensitivity,GGameUserSettingsIni);
 SetActorLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
 CheckRun=FParse::Param(FCommandLine::Get(),TEXT("M37Check"));
 Friendly=!FParse::Param(FCommandLine::Get(),TEXT("M37Hostile"));
 GConfig->GetBool(TEXT("Minus37"),TEXT("WhiteDeath"),Game.WhiteDeath,GGameUserSettingsIni);
 GConfig->GetFloat(TEXT("Minus37"),TEXT("VHS"),VHS,GGameUserSettingsIni);
 WorldRoot=Node(nullptr,FVector::ZeroVector);ReadWalk();City();
 Gun=Node(Eye,{32,15,-14});Barrels=Node(Gun,{5,0,0});
 Flare=Piece(Barrels,{69,0,2},{16,9,10},0xffbd46,1);Flare->SetVisibility(false);
 LongGun=Node(Eye,{50,14,-16});MakeRifle(LongGun);LongGun->SetVisibility(false,true);
 Glove=Node(Eye,{33,-12,-23});
 Shell=Piece(Glove,{8,0,4},{2.9,2.9,7},0x982e21,2);Shell->SetRelativeRotation({90,0,0});
 Piece(Shell,{0,0,-43},{103,103,15},0xc99745,2);
 Equipment();
 if(CheckRun)VerifyWorld();
}
bool AFrostPawn::Clear(FVector A,FVector B,float Pad)const{
 if(FMath::Abs(B.X)>6000||FMath::Abs(B.Y)>6000)return false;
 for(const auto& Door:Doors){
  if(FMath::Min(A.X,B.X)>Door.Center.X+220+Pad||FMath::Max(A.X,B.X)<Door.Center.X-220-Pad||
     FMath::Min(A.Y,B.Y)>Door.Center.Y+220+Pad||FMath::Max(A.Y,B.Y)<Door.Center.Y-220-Pad)continue;
  const auto& T=Door.Pivot->GetComponentTransform();
  FVector Start=T.InverseTransformPosition(A),End=T.InverseTransformPosition(B);
  if(FMath::LineBoxIntersection(FBox(FVector(-6,0,-1),FVector(6,172,236)).ExpandBy(Pad),Start,End,End-Start))return false;
 }
 for(const FBox& Box:Blocks)if(FMath::LineBoxIntersection(Box.ExpandBy(Pad),A,B,B-A))return false;
 return true;
}
void AFrostPawn::Noise(float Radius){
 for(auto& E:Enemies)if(!E.Kind&&FVector::Dist(E.Root->GetComponentLocation(),GetActorLocation())<Radius){
  E.Goal=GetActorLocation();E.Memory=FMath::Clamp(Radius*.0058f,4.f,36.f);
 }
}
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
void AFrostPawn::Shoot(){
 int Slot=Game.Fire();if(Slot<0)return;
 Noise(5200);Sound(63,.48f,true);
 FVector From=Eye->GetComponentLocation();
 for(int I=0;I<(Game.Shotgun()?9:1);I++){
  float A=I*2.4f,R=.052f*FMath::Sqrt(I/8.f);
  FVector Dir=Eye->GetComponentQuat().RotateVector(FVector(1,R*FMath::Cos(A),R*FMath::Sin(A)).GetSafeNormal());
  double End=6500;
  for(double T=25;T<=6500;T+=25)if(!Clear(From,From+Dir*T)||From.Z+Dir.Z*T<0){End=T;break;}
  FFrostEnemy* Victim=nullptr;
  for(auto& E:Enemies)if(E.Health>0){
   double Half=E.Kind==Snowball?Winter::Diameter(E.Age)*.5:E.Kind==Giant?190.:100.;
   FVector Center=E.Root->GetComponentLocation()+FVector(0,0,Half);
   double D=FVector::DotProduct(Center-From,Dir);
   FVector Q=Center-(From+Dir*D);
   if(D>0&&D<End&&(E.Kind==Snowball?Q.Size()<Half:(Q.Size2D()<(E.Kind==Giant?105:E.Kind?50:34)&&FMath::Abs(Q.Z)<Half))){Victim=&E;End=D;}
  }
  FVector Point=From+Dir*End;
  if(I<3)DrawDebugLine(GetWorld(),Game.Pistol?Sidearm->GetComponentLocation():Game.ScopedGun?LongGun->GetComponentLocation():Flare->GetComponentLocation(),Point,FColor(255,209,111),false,.06f,0,1.3f);
  if(Victim){
   Victim->Health-=Game.Pistol?39:Game.ScopedGun?145:24*FMath::Clamp(1-End/5500.,.34,1.);
   if(Victim->Health<=0){
    if(Game.Kill(Victim->Kind,Victim->Kind==Sniper?FMath::RandRange(0,999):999)){
     auto* Loot=Node(WorldRoot,Victim->Root->GetComponentLocation()+FVector(0,0,20));
     MakeRifle(Loot);Items.Add({Loot,7,0});Notify(TEXT("Выпала снайперская винтовка"));
    }
    if(Victim->Kind==Giant){
     Notify(TEXT("Достижение • Белая смерть"));
     if(!CheckRun){
      GConfig->SetBool(TEXT("Minus37"),TEXT("WhiteDeath"),true,GGameUserSettingsIni);
      GConfig->Flush(false,GGameUserSettingsIni);
     }
    }
   }
   if(Victim->Kind>=Snowball)continue;
   if(Victim->Kind==Walker)Splat(Point,Dir);
  }
 }
}
void AFrostPawn::UpdateEnemies(float D){
 FVector P=GetActorLocation();
 for(auto& E:Enemies){
  FRotator Rotation=E.Root->GetRelativeRotation();
  if(E.Health<=0){
   Rotation.Roll=FMath::Min(89.,Rotation.Roll+D*160);E.Root->SetRelativeRotation(Rotation);continue;
  }
  FVector A=E.Root->GetComponentLocation();double Dist=(A-P).Size();
  if(E.Kind==Snowball){
   E.Age+=D;
   float Size=Winter::Diameter(E.Age);
   E.Ball->SetRelativeScale3D(FVector(Size/100));
   E.Ball->SetRelativeLocation({0,0,Size*.5});
   E.Ball->AddLocalRotation({-D*12600/Size,0,0});
   FVector B=A+FVector(FMath::Cos(E.Age*.15f),FMath::Sin(E.Age*.15f),0)*110*D;
   if(Clear(A,B,110))E.Root->SetWorldLocation(B);
   if(E.Age>=45){
    E.Ball->SetVisibility(false,true);E.Kind=Giant;E.Health=480;E.Attack=1.5f;
    for(int I=0;I<3;I++)Piece(E.Root,{0,0,95.+110*I},FVector(210-40*I),0xe8faff,1);
    for(int S:{-1,1}){
     Piece(E.Root,{61,S*24.,325},FVector(16),0x283744,1);
     Piece(E.Root,{0,S*130.,200},{12,12,160},0x653729,2)->SetRelativeRotation({0,0,-52.*S});
    }
    Piece(E.Root,{73,0,306},{55,18,18},0xff7722,1);
    Notify(TEXT("Снежный гигант пробудился"));
   }
   continue;
  }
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
  bool Seen=Dist<(E.Kind==Giant?3500:E.Kind==2?3800:E.Kind?2000:1200)&&Clear(A+FVector(0,0,120),P+FVector(0,0,120));
  if(Seen){E.Memory=6;E.Goal=P;}
  if(E.Memory<=0)continue;
  FVector Forward=(E.Goal-A).GetSafeNormal();
  if(!Forward.IsNearlyZero())E.Root->SetRelativeRotation(Forward.Rotation());
  if(Seen&&(Dist<(E.Kind==Giant?250:165)||E.Kind==2)){
   if(E.Attack<=0){
    E.Attack=E.Kind==2?5:1.5f;Hit=.5f;
    if(E.Kind==Giant){E.Attack=2.3f;Game.Freeze();Notify(TEXT("Обморожение! Найдите огонь"));}else Game.Hp-=12;
    if(!E.Kind)Game.Virus=FMath::Min(100.f,Game.Virus+12);
    if(E.Kind==2)DrawDebugLine(GetWorld(),A+FVector(0,0,144),P+FVector(0,0,139),FColor::Red,false,.18f,0,5);
    Sound(E.Kind==2?70:115,.35f,true);
   }
   if(E.Model)E.Model->SetRelativeLocation({FMath::Max(0.,E.Attack-1.1)*105.,0,0});
  }else if(E.Kind!=2&&(A-E.Goal).Size()>50){
   float Pad=E.Kind==Giant?110:32;
   float Speed=E.Kind==Giant?230:E.Kind?210:Seen?138:116;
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
void AFrostPawn::InputStep(float D,APlayerController* PC){
 auto Tap=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
 auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
 if(Tap(EKeys::Escape)||Tap(EKeys::P)){
  Menu=!Menu;
  GConfig->SetFloat(TEXT("Minus37"),TEXT("VHS"),VHS,GGameUserSettingsIni);
  GConfig->SetFloat(TEXT("Minus37"),TEXT("Volume"),Volume,GGameUserSettingsIni);
  GConfig->SetFloat(TEXT("Minus37"),TEXT("Mouse"),Sensitivity,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);
 }
 if(Menu){
  VHS=FMath::Clamp(VHS+D*(int(Down(EKeys::PageUp))-int(Down(EKeys::PageDown))),0.f,1.f);
  Volume=FMath::Clamp(Volume+D*(int(Down(EKeys::Right))-int(Down(EKeys::Left))),0.f,1.f);
  Sensitivity=FMath::Clamp(Sensitivity+D*(int(Down(EKeys::Up))-int(Down(EKeys::Down))),.15f,2.f);return;
 }
 if(Game.Hp<=0){if(Tap(EKeys::R))UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")));return;}
 float DX=0,DY=0;PC->GetInputMouseDelta(DX,DY);
 Yaw+=DX*Sensitivity*.16f;Pitch=FMath::Clamp(Pitch+DY*Sensitivity*.16f,-81.f,81.f);
 SetActorRotation(FRotator(0,Yaw,0));Eye->SetRelativeRotation(FRotator(Pitch,0,Game.Urge*(Game.Withdrawal?.014:.004)*FMath::Sin(Game.Time*6)));
 FVector P=GetActorLocation();
 FVector Move=GetActorForwardVector()*(int(Down(EKeys::W))-int(Down(EKeys::S)))+GetActorRightVector()*(int(Down(EKeys::D))-int(Down(EKeys::A)));
 Low=Down(EKeys::LeftControl)||Down(EKeys::RightControl);
 Eye->SetRelativeLocation({0,0,FMath::FInterpTo(Eye->GetRelativeLocation().Z,Low?105.:170.,D,10.)});
 bool Sprint=!Low&&Down(EKeys::LeftShift);
 FVector Delta=Move.GetSafeNormal()*D*Game.Speed(Low,Sprint);
 for(int I=0;I<2;I++){FVector Q=P;Q[I]+=Delta[I];if(Clear(P,Q,36))P=Q;}
 SetActorLocation(P);
 Stride=FMath::FInterpTo(Stride,Move.IsNearlyZero()?0.f:Low?.38f:Sprint?1.4f:.8f,D,9.f);
 Gait+=D*(Sprint?10.2f:Low?4.f:6.7f);
 if(!Move.IsNearlyZero()&&Game.Time>=Foot){Foot=Game.Time+(Sprint?.31f:.51f);Noise(Winter::StepNoise(Low,Sprint));}
 if(Smoking>0||MovingItem||Game.Reload>0){Hint.Empty();return;}
 if(Tap(EKeys::Tab))Game.Bag=!Game.Bag;
 if(Tap(EKeys::B))Notify(Game.Craft()?TEXT("Вакцина готова"):TEXT("Нужны набор и сыворотка"));
 if(Game.Bag)return;
 if(Tap(EKeys::One)||Tap(EKeys::Two)||Tap(EKeys::Three)){
  if(!Game.Switch(Tap(EKeys::Three)?3:Tap(EKeys::Two)?2:1))Notify(!Game.Rifle&&Tap(EKeys::Two)?TEXT("Нет винтовки"):TEXT("Оружие занято"));
 }
 if(Tap(EKeys::R)){
  if(Game.StartReload()){
   NoticeTime=0;Hint.Empty();Sound(Game.Shotgun()?670:540,.19f);
   return;
  }
  bool Full=Game.Pistol?Game.Magazine==8:Game.ScopedGun?Game.RifleLoaded>0:Game.Ready(0)&&Game.Ready(1);
  Notify(Full?TEXT("Оружие заряжено"):Game.Pistol?TEXT("Нет магазинов"):TEXT("Нет запасных патронов"));
 }
 if(Tap(EKeys::LeftMouseButton))Shoot();
 if(Tap(EKeys::Q)&&Game.Food&&Game.Full<100){Game.Food--;Game.Full=FMath::Min(100.f,Game.Full+45);Game.Hp=FMath::Min(100.f,Game.Hp+20);}
 if(Tap(EKeys::V)&&Game.Med&&Game.Virus>0){Game.Med--;Game.Virus=0;}
 if(Tap(EKeys::C)){
  if(Game.Smoke()){Smoking=4.8f;Noise(1200);Sound(310,.22f);return;}
  Notify(!Game.Cigs?TEXT("Нет сигарет"):!Game.Lighters?TEXT("Нужна зажигалка"):TEXT("Сейчас нельзя"));
 }
 FFrostItem* Pick=nullptr;FFrostItem* Fire=nullptr;double Best=260;Hint.Empty();
 static const TCHAR* Names[]={TEXT("Дрова"),TEXT("Зажигалка"),TEXT("Патроны"),TEXT("Вакцина"),TEXT("Консервы"),TEXT("Сигареты"),TEXT("Огонь"),TEXT("Винтовка"),TEXT("Винтовочный патрон"),TEXT("Набор"),TEXT("Сыворотка"),TEXT("Магазин пистолета")};
 for(auto& Item:Items){
  if(Item.Kind<0)continue;
  double Dist=FVector::Dist2D(P,Item.Root->GetComponentLocation());
  if(Dist>=260||!Clear(P+FVector(0,0,110),Item.Root->GetComponentLocation()+FVector(0,0,15)))continue;
  if(Item.Kind==6){if(Dist<260)Fire=&Item;}
  else if(Dist<Best){Best=Dist;Pick=&Item;}
 }
 if(UseDoor(Tap(EKeys::E)))return;
 if(Pick){
  Hint=FString(TEXT("E   "))+Names[Pick->Kind];
  if(Tap(EKeys::E)){
   switch(Pick->Kind){case 0:Game.Wood+=3;break;case 1:Game.Lighters++;break;case 2:Game.Ammo+=8;break;case 3:Game.Med++;break;case 4:Game.Food++;break;case 5:Game.Cigs+=5;break;
    case 7:if(!Game.Rifle){Game.RifleLoaded=1;Game.Rounds++;}else Game.Rounds+=2;Game.Rifle=true;Notify(TEXT("2 • винтовка    1 • двустволка"));break;
    case 8:Game.Rounds++;break;case 9:Game.Kit++;break;case 10:Game.Serum++;break;case 11:Game.Mags++;break;}
   Pickup=.72f;MovingItem=Pick->Root;PickupStart=MovingItem->GetComponentLocation();
   PickupSize=MovingItem->GetRelativeScale3D();Pick->Kind=-1;Sound(520,.16f);
  }
 }
 if(Fire)Hint+=FString::Printf(TEXT("    G   +40 с    Осталось %.0f с"),Fire->Fuel);
 if(Tap(EKeys::G)&&Game.Lighters>0){
  if(Fire&&Game.Wood){Game.Wood--;Fire->Fuel+=40;}
  else if(!Fire&&Game.Wood>=3&&Clear(P,P+GetActorForwardVector()*160,45)){Game.Wood-=3;FirePit(P+GetActorForwardVector()*160,false);}
 }
}
void AFrostPawn::Tick(float D){
 Super::Tick(D);auto* PC=Cast<APlayerController>(GetController());if(!PC)return;
 if(!InputReady&&PC->PlayerInput){PC->SetInputMode(FInputModeGameOnly());InputReady=true;}
 D=FMath::Min(D,.08f);InputStep(D,PC);if(Menu||Game.Hp<=0)return;
 bool Hot=false;Hit-=D;NoticeTime-=D;
 if(CheckRun)VerifyWorld();
 const FVector Origin=GetActorLocation();
 // Deterministic local snow field, wrapping with the player.
 for(int I=0;I<380;I++){
  auto Wrap=[](double X){return X-1800.*std::floor(X/1800.);};
  double X=Wrap(I*941.+Game.Time*29.-Origin.X)-900.;
  double Y=Wrap(I*367.+Game.Time*12.-Origin.Y)-900.;
  double Z=Wrap(I*489.-Game.Time*(210.+I%70))*.38;
  if(!Indoors(Origin+FVector(X,Y,Z)))DrawDebugPoint(GetWorld(),Origin+FVector(X,Y,Z),1.6f,FColor(217,235,255),false,0.f);
 }
 DoorStep(D);
 for(int I=Spray.Num()-1;I>=0;--I){
  auto& Drop=Spray[I];Drop.Life-=D;Drop.V.Z-=980*D;Drop.P+=Drop.V*D;
  if(Drop.Life<=0||Drop.P.Z<0){Spray.RemoveAtSwap(I);continue;}
  DrawDebugLine(GetWorld(),Drop.P,Drop.P-Drop.V*.028,FColor(122,8,19),false,0,0,1.6f);
 }
 for(auto& Item:Items)if(Item.Kind==6){
  Item.Fuel=FMath::Max(0.f,Item.Fuel-D);
  FVector Pos=Item.Root->GetComponentLocation();
  for(USceneComponent* Child:Item.Root->GetAttachChildren())if(auto* Light=Cast<UPointLightComponent>(Child))Light->SetVisibility(Item.Fuel>0);
  if(Item.Fuel>0){
   if(FVector::Dist2D(Pos,GetActorLocation())<400&&Clear(Pos+FVector(0,0,90),Origin+FVector(0,0,90)))Hot=true;
   DrawDebugSolidBox(GetWorld(),Pos+FVector(0,0,60),FVector(12,12,34+6*FMath::Sin(Game.Time*12)),FColor::Orange,false,0.f,0);
  }
 }
 float Before=Game.Reload;
 int Shells=Game.Ammo;
 Game.Step(D,Hot);
 if(Game.Ammo<Shells)Sound(920,.12f);
 if(Before>0&&!Game.Reload)Sound(460,.15f);
 UpdateEnemies(D);Sun->SetIntensity(.32f+Game.Day()*3.5f);
 Sun->SetWorldRotation({-4.-Game.Day()*19,-51,0});
 float Kick=FMath::Max(0.f,(Game.Delay-(Game.ScopedGun?.87f:0.f))/.28f);
 auto& PP=Eye->PostProcessSettings;
 PP.bOverride_VignetteIntensity=PP.bOverride_FilmGrainIntensity=PP.bOverride_SceneFringeIntensity=PP.bOverride_ColorSaturation=PP.bOverride_MotionBlurAmount=true;
 PP.bOverride_ColorContrast=true;PP.ColorContrast=FVector4(1,1,1,.935);
 PP.bOverride_ColorGain=true;PP.ColorGain=FVector4(1.05,1.09,1.15,1.08);
 PP.VignetteIntensity=.54f*VHS;PP.FilmGrainIntensity=.46f*VHS;PP.SceneFringeIntensity=1.6f*VHS;
 PP.ColorSaturation=FVector4(1,1,1,1-.28*VHS);PP.MotionBlurAmount=0;
 bool Aim=PC->IsInputKeyDown(EKeys::RightMouseButton)&&!Game.Open&&!Game.Bag&&!MovingItem&&Smoking<=0&&Game.Reload<=0;
 Sight=FMath::FInterpTo(Sight,Aim?1.f:0.f,D,12.f);
 Bend=FMath::FInterpTo(Bend,Game.Open?1.f:0.f,D,10.f);
 Eye->SetFieldOfView(FMath::Lerp(84.f,Game.ScopedGun?23.f:57.f,Sight));
 LongGun->SetRelativeLocation({50.-Kick*8,14.*(1-Sight),-16.+2*Sight});
 double Idle=(1-Sight)*(1-Bend);
 double Bob=Idle*(.18*FMath::Sin(Game.Time*1.83)+Stride*.59*FMath::Sin(Gait*2));
 double Drift=Idle*(.14*FMath::Cos(Game.Time*1.53)+Stride*.88*FMath::Cos(Gait));
 Gun->SetRelativeLocation({44.-6*Kick-4*Sight+4*Bend,14.*(1-Sight)-5*Bend+Drift,-11.8+7.86*Sight+Bob+2.6*Bend});
 Gun->SetRelativeRotation({9*Kick-1.6*Idle+8*Bend+Bob,-10*Idle-19*Bend+Drift,-5*Idle-14*Bend});
 Barrels->SetRelativeRotation({-44.*Bend,0,0});
 Animate(D,Aim,Kick);
 Flare->SetVisibility(Game.Shotgun()&&Game.Delay>.21f);
 for(int I=0;I<2;I++)Cases[I]->SetVisibility(Game.Shotgun()&&Game.Open&&Game.Barrel[I]==1,true);
}
void AFrostHUD::DrawHUD(){
 Super::DrawHUD();
 auto* P=Cast<AFrostPawn>(GetOwningPawn());if(!P||!Canvas)return;
 const auto& G=P->Game;float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Clamp(W/1250.f,.75f,1.8f);
 FLinearColor Ink(.008f,.019f,.034f,.84f),White(.9f,.95f,1),Gold(1,.63f,.24f);
 auto Text=[&](FString T,float X,float Y,float Scale,FLinearColor C){DrawText(T,C,X,Y,nullptr,S*Scale,false);};
 if(P->Smoking>0&&P->Smoking<2.8f){
  if(!Vapor){
   TArray64<uint8> Pixels;
   for(int Y=0;Y<128;Y++)for(int X=0;X<128;X++){
    FVector2D V((X-63.5)/64.,(Y-63.5)/64.);
    double Edge=FMath::Max(0.,1.-V.SizeSquared());
    double Detail=.55+.34*FMath::PerlinNoise2D(V*5)+.2*FMath::PerlinNoise2D(V*13);
    Pixels.Append({255,255,255,uint8(245*Edge*Edge*Detail)});
   }
   Vapor=UTexture2D::CreateTransient(128,128,PF_B8G8R8A8,NAME_None,Pixels);
   Vapor->UpdateResource();
  }
  for(int I=0;I<28;I++){
   float A=(2.8f-P->Smoking)-I*.04f;
   if(A<=0||A>=1.55f)continue;
   float X=W*(.48f+.08f*A+.023f*FMath::Sin(A*6+I*.39f));
   float Y=H*(.8f-.41f*A);
   float Radius=H*(.032f+A*.095f);
   DrawTexture(Vapor,X-Radius,Y-Radius,2*Radius,2*Radius,0,0,1,1,
    FLinearColor(.72f,.81f,.87f,.11f*FMath::Sin(A*2)),BLEND_Translucent,1,false,I*79+A*61,FVector2D(.5,.5));
  }
 }
 if(P->Hit>0)DrawRect(FLinearColor(.62f,.01f,.012f,P->Hit*.55f),0,0,W,H);
 if(G.Frost>0)DrawRect(FLinearColor(.55f,.78f,1,G.Frost*.002f),0,0,W,H);
 if(P->VHS>0){
  for(int Y=0;Y<H;Y+=4)DrawRect(FLinearColor(0,0,.03f,P->VHS*.075f),0,Y,W,1);
  Text(TEXT("PLAY  >   SP"),W-142*S,26,1.15f,White);
 }
 DrawRect(Ink,18,18,400*S,128*S);
 Text(FString::Printf(TEXT("Обморожение %.0f%%   %s   %s"),G.Frost,P->Low?TEXT("Тихий шаг"):TEXT(""),G.WhiteDeath?TEXT("Белая смерть"):TEXT("")),30,25+93*S,1.f,White);
 if(P->NoticeTime>0)Text(P->Notice,W/2-170*S,H*.69f,1.3f,Gold);
 Text(P->Friendly?TEXT("MINUS 37   ·   Мирные мобы   ·   ESC"):TEXT("MINUS 37    /    −37 °C    ·    ESC"),30,25,1.2f,Gold);
 Text(FString::Printf(TEXT("Здоровье %.0f     Тепло %.0f     Еда %.0f"),FMath::Max(0.f,G.Hp),G.Heat,G.Full),30,25+26*S,1.1f,White);
 Text(FString::Printf(TEXT("Вирус %.0f%%     Тяга %.0f%%     Запас %d"),G.Virus,G.Urge,G.Pistol?G.Mags:G.ScopedGun?G.Rounds:G.Ammo),30,25+49*S,1.1f,White);
 Text(P->Frames.Num()?P->Hint:FString(TEXT("Нет walk.m37")),30,25+71*S,1.05f,Gold);
 int ClockMinutes=(960+int(G.Time))%1440;
 Text(FString::Printf(TEXT("%02d:%02d    %s"),ClockMinutes/60,ClockMinutes%60,G.Withdrawal?TEXT("Ломка • раздражение"):G.Urge>0?TEXT("Тяга"):TEXT("")),29,30+127*S,1.05f,G.Withdrawal?Gold:White);
 DrawRect(White,W/2-2,H/2-2,4,4);
 if(G.Reload>0)Text(TEXT("Перезарядка…"),W/2-64*S,H-128*S,1.3f,Gold);
 if(G.Pistol){
  DrawRect(Ink,W/2-210*S,H-74*S,420*S,46*S);
  Text(FString::Printf(TEXT("Пистолет  %d / 8    Магазины %d    R  Зарядить"),G.Magazine,G.Mags),W/2-197*S,H-62*S,1.12f,White);
 }else if(G.ScopedGun){
  DrawRect(Ink,W/2-200*S,H-74*S,400*S,46*S);
  Text(FString::Printf(TEXT("Винтовка  %d / 1    Запас %d    R  Зарядить"),G.RifleLoaded,G.Rounds),W/2-180*S,H-62*S,1.25f,White);
 }else{
 for(int I=0;I<2;I++)DrawRect(G.Ready(I)?White:Ink,W/2-44+I*48,H-95*S,40,5);
 DrawRect(Ink,W/2-310*S,H-82*S,620*S,69*S);
 Text(FString::Printf(TEXT("Двустволка    %d / 2      Запас %d"),int(G.Barrel[0]==1)+int(G.Barrel[1]==1),G.Ammo),W/2-290*S,H-72*S,1.1f,White);
 Text(TEXT("R  Перезарядить    ·    G  Огонь    ·    Tab  Карманы"),W/2-290*S,H-43*S,1.05f,Gold);
 }
 if(G.Bag){
  DrawRect(Ink,W/2-248*S,H/2-94*S,496*S,188*S);
  Text(TEXT("КАРМАНЫ    /    TAB"),W/2-220*S,H/2-78*S,1.55f,Gold);
  Text(FString::Printf(TEXT("Дрова %d     Зажигалки %d     Патроны %d"),G.Wood,G.Lighters,G.Ammo),W/2-220*S,H/2-32*S,1.2f,White);
  Text(FString::Printf(TEXT("Еда %d [Q]    Вакцины %d [V]    Сигареты %d [C]"),G.Food,G.Med,G.Cigs),W/2-220*S,H/2,1.1f,White);
  Text(FString::Printf(TEXT("B  Вакцина   •   набор %d   сыворотка %d    /    винт. %d"),G.Kit,G.Serum,G.Rounds),W/2-220*S,H/2+23*S,1.f,Gold);
  Text(FString::Printf(TEXT("Магазины пистолета %d   ·   Tab  Закрыть"),G.Mags),W/2-220*S,H/2+45*S,1.2f,Gold);
 }
 if(P->Menu||G.Hp<=0){
  DrawRect(Ink,0,0,W,H);float X=W/2-212*S,Y=H/2-110*S;
  Text(P->Menu?TEXT("MINUS 37    /    ПАУЗА"):TEXT("ВЫ ПОГИБЛИ"),X,Y,2,Gold);
  if(P->Menu){
   Text(FString::Printf(TEXT("Громкость     ←  %d%%  →"),FMath::RoundToInt(P->Volume*100)),X,Y+66*S,1.4f,White);
   Text(FString::Printf(TEXT("Мышь              ↓  %d%%  ↑"),FMath::RoundToInt(P->Sensitivity*100)),X,Y+105*S,1.4f,White);
   Text(FString::Printf(TEXT("VHS   PgUp / PgDn   %d%%"),FMath::RoundToInt(P->VHS*100)),X,Y+137*S,1.1f,White);
   Text(TEXT("Esc / P    Продолжить      Alt+F4    Выход"),X,Y+167*S,1.1f,Gold);
  }else Text(TEXT("R    Начать заново"),X,Y+68*S,1.4f,White);
 }
}
