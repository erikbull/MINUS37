#include "Frost.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "InputKeyEventArgs.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "UnrealClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void AFrostPawn::Car(FVector A,uint32 Color){
 Blocks.Add(FBox(A-FVector(206,92,0),A+FVector(206,92,95)));
 Blocks.Add(FBox(A+FVector(-130,-76,95),A+FVector(106,76,151)));
 auto* Body=Node(WorldRoot,A);
 const FName Paint(TEXT("Parker")),Snow(TEXT("Snowpack"));
 Loft(Body,{{-209,0,68,71,22},{-201,0,68,82,30},{-175,0,68,89,34},{-120,0,66,92,34},{93,0,64,92,34},{177,0,62,88,31},{201,0,61,83,27},{209,0,62,70,21}},Color,Paint,.31,.37f);
 Loft(Body,{{-158,0,98,72,5},{-129,0,109,79,22},{-95,0,119,78,32},{-65,0,121,76,34},{35,0,121,76,33},{52,0,116,76,31},{105,0,97,77,6}},0x48677a,Paint,.44,.17f);
 Loft(Body,{{-177,0,102,69,4},{-136,0,124,75,7},{-100,0,149,74,7},{-70,0,155,73,9},{27,0,155,73,9},{52,0,144,72,6},{61,0,138,69,4}},0xe5eff8,Snow,.58);
 Loft(Body,{{83,0,106,65,6},{109,0,102,78,9},{165,0,96,79,7},{198,0,90,73,5}},0xc9d8e6,Snow);
 Loft(Body,{{-210,0,94,68,4},{-199,0,100,81,8},{-153,0,107,79,8},{-143,0,109,65,4}},0xe5eef3,Snow);
 Piece(Body,{-210,0,67},{4,49,15},0xb0a491);
 for(int Z=52;Z<=70;Z+=5)Piece(Body,{209,0,double(Z)},{4,80,2},0x242a31);
 for(int S:{-1,1}){
  Piece(Body,{S*198.,0,45},{19,173,19},0x32383d);
  Piece(Body,{-33,S*80.,119},{12,8,60},Color);
  Piece(Body,{73,S*76.,122},{9,7,68},Color)->SetRelativeRotation({45,0,0});
  Piece(Body,{-124,S*76.,120},{9,8,66},Color)->SetRelativeRotation({-41,0,0});
  Piece(Body,{67,S*95.,109},{25,32,14},Color,1);
  Piece(Body,{67,S*95.,115},{21,30,9},0xdbecfa,1);
  Piece(Body,{0,S*92.,59},{337,3,7},0x393e40);
  for(int X:{-91,-28,71}){
   Piece(Body,{double(X),S*92.,69},{1.4,1.1,56},0x2d2828);
   if(X!=71)Piece(Body,{X+14.,S*94.,87},{17,5,4},0x999890,1);
  }
  Piece(Body,{0,S*91.,3},{258,57,38},0xdce9ee,1);
  for(int Side:{-1,1}){
   Piece(Body,{S*205.,Side*59.,72},{12,42,19},S==1?0xe7dcb9:0x95222a,1);
   Piece(Body,{S*209.,Side*65.,77},{6,25,7},S==1?0xb5c3c6:0xec6736,1);
   Piece(Body,{S*211.,Side*59.,71},{4,37,2},0x252631);
   Piece(Body,{S*133.,Side*87.,38},{76,76,24},0x202327,2)->SetRelativeRotation({0,0,90});
   Piece(Body,{S*133.,Side*99.,38},{44,44,5},0x898886,2)->SetRelativeRotation({0,0,90});
   Piece(Body,{S*133.,Side*102.,38},{14,14,4},0x414042,2)->SetRelativeRotation({0,0,90});
   Piece(Body,{S*142.,Side*88.,3},{104,85,24},0xd8e5ea,1);
   for(int K=0;K<6;K++){
    double Angle=K*UE_DOUBLE_PI/3.;
    Piece(Body,{S*133+14*FMath::Cos(Angle),Side*101.,38+14*FMath::Sin(Angle)},FVector(8),0x212329,1);
   }
  }
 }
}

bool AFrostPawn::Indoors(FVector P)const{
 for(const FVector& A:Ruins){
  FVector Q=P-A;
  if(Q.X>0&&Q.X<830&&Q.Y> -225&&Q.Y<465)return true;
 }
 return FMath::Abs(P.X)<4800&&FMath::Abs(P.Y)<4800&&
  FMath::Abs(FMath::Fmod(FMath::Abs(P.X),2400.)-1200)<700&&
  FMath::Abs(FMath::Fmod(FMath::Abs(P.Y),2400.)-1200)<700;
}
void AFrostPawn::Cabin(FVector A,int H,uint32 Color,int Type){
 auto Lamp=[&](FVector Offset,float Power,float Radius,FLinearColor Tint){
  auto* Light=NewObject<UPointLightComponent>(this);Light->SetMobility(EComponentMobility::Movable);
  Light->SetupAttachment(WorldRoot);Light->SetRelativeLocation(A+Offset);
  Light->SetLightColor(Tint);Light->SetIntensity(Power);
  Light->SetAttenuationRadius(Radius);Light->SetCastShadows(false);Light->RegisterComponent();
 };
 Lamp({0,0,222},2450,975,{1,.74f,.51f});
 Piece(WorldRoot,A+FVector(0,0,268),{5,5,64},0x302b26,2);
 Piece(WorldRoot,A+FVector(0,0,240),{64,64,22},0x394347,3);
 Piece(WorldRoot,A+FVector(0,0,230),{32,32,20},0xffd69a,1);
 Lamp({320,-822,235},Type%3?2800:580,875,{1,.48f,.21f});
 Piece(WorldRoot,A+FVector(320,-754,258),{9,128,8},0x302b26);
 Piece(WorldRoot,A+FVector(320,-808,241),{23,23,30},Type%3?0xffcb74:0x736554,2);
 Piece(WorldRoot,A+FVector(320,-808,258),{52,52,21},0x263336,3);
 Lamp({-370,-872,255},1760,900,{.61f,.75f,1});
 auto* House=Node(WorldRoot,A);
 auto Part=[&](const TCHAR* Name,FVector P,FRotator R,FVector Scale,USceneComponent* Parent=nullptr){
  FString Path=FString::Printf(TEXT("/Game/Modular_Rural_Cabin/Meshes/%s"),Name);
  auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
  checkf(Asset,TEXT("Missing cabin module %s"),Name);
  auto* M=NewObject<UStaticMeshComponent>(this);
  M->SetupAttachment(Parent?Parent:House);
  M->SetStaticMesh(Asset);
  M->SetRelativeTransform(FTransform(R,P,Scale));
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Movement and shots use Clear().
  M->RegisterComponent();
  return M;
 };
 auto Block=[&](FVector Offset,FVector Size){Blocks.Add(FBox(A+Offset-Size*.5,A+Offset+Size*.5));};
 auto Timber=[&](FVector P,FVector Size){
  auto* M=Piece(House,P,Size,Color);
  M->SetMaterial(0,Finish(M,0x92755c,TEXT("Walnut"),.82f,4,4));
 };
 Timber({0,0,0},{1380,1380,3});
 Timber({0,0,299},{1380,1380,6});
 Block({0,0,300},{1400,1400,10});
 const TCHAR* Paint[]={TEXT("Wood_Planks_Painted_Red"),TEXT("Wood_Planks_Painted_Blue"),TEXT("Wood_Planks_Painted_Green"),TEXT("Wood_Planks_Painted")};
 auto* Siding=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Modular_Rural_Cabin/Materials/Instances/%s"),Paint[(Type+Type/4)%4]));
 const double Rise=H>=1200?1.82:1.55;
 const double Peak=300+174*Rise;
 double FlueX=Type%2?354.:-354.;
 Part(TEXT("Props/Metal_Chimney_1"),{FlueX,-264,Peak-76},{0,0,0},{1.6,1.6,1.65});
 Piece(House,{FlueX,-264,Peak+140},{57,54,10},0xe3ecf2,1);
 for(int I=-1;I<=1;I++){
  Part(I<0?TEXT("Modular/Roof_End_Left_4m"):I>0?TEXT("Modular/Roof_End_Right_4m"):TEXT("Modular/Roof_4m"),{I*460.,0,300},{0,0,0},{1.15,3.45,Rise});
 }
 for(int S:{-1,1}){
  for(int I=-1;I<=1;I++){
   auto Wall=[&](const TCHAR* Name,FVector P,double Yaw){
    auto* M=Part(Name,P,{0,Yaw,0},{1,1.15,1});
    for(int Slot=0;Slot<M->GetNumMaterials();Slot++){
     auto* Mat=M->GetMaterial(Slot);
     if(Mat&&Siding&&Mat->GetName()==TEXT("Wood_Planks_Painted"))M->SetMaterial(Slot,Siding);
    }
   };
   Wall(I?TEXT("Modular/Wall_Window_4m"):TEXT("Modular/Wall_Door_4m"),{S*688.,I*460.,0},S>0?0:180);
   Wall((Type+I+S)%3?TEXT("Modular/Wall_Window_4m"):TEXT("Modular/Wall_4m"),{I*460.,S*688.,0},S*90.);
   if(I&&(Type+I+S)%3){
    Piece(House,{I*460.,S*703.,96},{142,32,12},0xe1eaf2,1);
    if((Type/2+I+S)%2)for(int J:{-1,1})
     Part(TEXT("Props/Old_Planks_Plank_1"),{I*460.,S*714.,171+J*23.},{J*14.,90,90},{1.13,3,1});
   }
  }
  Block({0,S*688.,150},{1400,24,300});
  // The roof end modules have exposed rafters. Close the attic with weathered boards.
  constexpr int Courses=14;
  const double Course=(Peak-300)/Courses;
  for(int Row=0;Row<Courses;Row++){
   double Width=688.*(Courses-Row)/Courses;
   double Z=300+Course*(Row+.5);
   for(int Half:{-1,1})
    Part(TEXT("Props/Old_Planks_Plank_1"),{S*686.,Half*Width*.5,Z},
     {0,90,90},{(Width+4)/151.,(Course+4)/7.4,2});
   Block({S*686.,0,Z},{12,Width*2,Course});
  }
  Part(TEXT("Props/Old_Planks_Plank_1"),{S*694.,0,(Peak+300)*.5},{90,0,0},{(Peak-300)/152.,2.2,2});
  for(int T:{-1,1}){
   Block({S*688.,T*379.,150},{24,642,300});
   Piece(House,{S*720.,T*450.,0},{144,454,76},0xd8e7f2,1);
   Piece(House,{S*703.,T*460.,96},{32,142,12},0xdce9ee,1);
  }
  Block({S*688.,0,264},{24,116,72});
  FVector Center=A+FVector(S*688.,0,0);
  auto* Pivot=Node(WorldRoot,Center-FVector(0,58,0));
  Doors.Add({Pivot,Center,S,0,false,116,232});
  Part(TEXT("Modular/Door_01"),{0,1,107},{0,180,0},{1,1.19,1.03},Pivot);
  Lamp({S*582.,0,205},420,460,{.53f,.7f,1});
  Piece(House,{S*702.,101,197},{15,15,32},Type%4==0?0xfaac68:0xccbf91,2);
  if((Type+S)%3){
   int Side=Type%2?1:-1;
   for(int J:{-1,1})
    Part(TEXT("Props/Old_Planks_Plank_1"),{S*714.,Side*460.,167.+J*26.},{J*18.,0,90},{1.14,2.7,1});
  }
  if(Type%4==0){
   Piece(House,{S*704.,-104,196},{8,47,13},0xb53628);
   Piece(House,{S*704.,-104,196},{8,13,47},0xb53628);
  }
  // Taper the snow at the eaves and leave a lip over the metal roof.
  auto* Slope=Node(House,{0,0,Peak+6});
  double Drop=203*Rise;
  double Span=FMath::Sqrt(822.*822.+Drop*Drop);
  Slope->SetRelativeRotation({-FMath::RadiansToDegrees(FMath::Atan2(Drop,822.)),S*90.,0});
  Loft(Slope,{{-12,0,0,768,9},{12,0,0,785,24},{258,0,2,782,21},{Span-93,0,0,779,30},{Span-8,0,0,787,24},{Span+9,0,-6,775,9}},0xe5edf6,TEXT("Snowpack"),.076,.93f);
  for(int K=0;K<17;K++){
   double L=17.+(Type*41+K*73)%52;
   Piece(House,{-669.+K*81+16*FMath::Sin(double(Type+K)),S*819.,Peak-Drop-L*.5},{8,8,L},0x9caec0,3)->SetRelativeRotation({180,0,0});
  }
  Piece(House,{0,S*708.,0},{1210,156,91},0xdce7f1,1);
  Part(TEXT("Props/Wooden_Table_Small"),{S*330.,S*320.,0},{0,90,0},{1.2,1.7,1.15});
  Block({S*330.,S*320.,48},{196,85,96});
  Part(TEXT("Props/Refrigerator_Old"),{S*505.,-S*540.,0},{0,S>0?180.:0.,0},{1,1,1});
  Block({S*505.,-S*540.,93},{82,82,186});
  Part(TEXT("Modular/Wall_4m"),{0,S*480.,0},{0,0,0},{1,.975,1});
  Block({0,S*480.,150},{22,390,300});
  int K=Type%4==0?(S>0?9:10):Type==9&&S>0?8:S>0?4:2;
  auto* Obj=Piece(WorldRoot,A+FVector(S*330,S*320,110),{19,19,27},K==9?0xdc5541:K==10?0x50c4b8:0xb29051,2);
  Items.Add({Obj,K,0});
 }
 FirePit(A+FVector(-252,216,0),true);
}

void AFrostPawn::VerifyWorld(){
 if(HudCheck){
  auto Snap=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(Name,true,false);CheckStage++;};
  auto KeyT=[&](EInputEvent Event){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::T,Event,FPlatformTime::Cycles64()));CheckStage++;
  };
  if(CheckStage==0){SetActorLocation({0,-780,0});Yaw=90;CheckStage++;}
  else if(CheckStage==1&&Game.Time>2)Snap(TEXT("FrostCalm.png"));
  else if(CheckStage==2&&Game.Time>2.4f){Game.Heat=31;Game.Hp=79;Game.Fire();CheckStage++;}
  else if(CheckStage==3&&Game.Time>3.1f)Snap(TEXT("FrostCold.png"));
  else if(CheckStage==4&&Game.Time>3.5f){Game.Hp=24;Game.Virus=20;Game.StartReload();CheckStage++;}
  else if(CheckStage==5&&Game.Time>4)Snap(TEXT("FrostCritical.png"));
  else if(CheckStage==6&&Game.Time>5.1f)KeyT(IE_Pressed);
  else if(CheckStage==7&&Game.Time>5.3f)KeyT(IE_Released);
  else if(CheckStage==8&&Game.Time>6.5f){
   UE_LOG(LogTemp,Display,TEXT("M37 watch=%.2f HP=%.0f cold=%.0f virus=%.0f chambers=%d/%d"),WatchBlend,Game.Hp,Game.Heat,Game.Virus,Game.Barrel[0],Game.Barrel[1]);
   Snap(TEXT("FrostWatch.png"));
  }else if(CheckStage==9&&Game.Time>8.6f){SetActorLocation({710,1200,0});CheckStage++;}
  else if(CheckStage==10&&Game.Time>9.6f)Snap(TEXT("FrostInside.png"));
  else if(CheckStage==11&&Game.Time>10.2f){SetActorLocation({0,-780,0});Yaw=90;Shoot();CheckStage++;}
  else if(CheckStage==12&&ShotAge>.035f)Snap(TEXT("RomeroFire.png"));
  else if(CheckStage==13&&Game.Time>11.1f){Shoot();CheckStage++;}
  else if(CheckStage==14&&Game.Time>11.7f){ensureAlways(Game.Barrel[0]==2&&Game.Barrel[1]==2);Game.StartReload();CheckStage++;}
  else if(CheckStage==15&&Game.Time>12.17f)Snap(TEXT("RomeroFirst.png"));
  else if(CheckStage==16&&Game.Time>12.76f)Snap(TEXT("RomeroSecond.png"));
  else if(CheckStage==17&&Game.Time>13.7f){
   UE_LOG(LogTemp,Display,TEXT("M37 Romero both ready=%d/%d reserve=%d"),Game.Ready(0),Game.Ready(1),Game.Ammo);
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::F6,IE_Pressed,FPlatformTime::Cycles64()));
   CheckStage++;
  }else if(CheckStage==18&&Game.Time>14.1f){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::F6,IE_Released,FPlatformTime::Cycles64()));
   ensureAlways(UseFrostline);
   Snap(TEXT("FrostlineAlternate.png"));
  }else if(CheckStage==19&&Game.Time>14.7f){
   CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));CheckStage++;
  }
  return;
 }
 auto ReloadKey=[this](EInputEvent Event){
  CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::R,Event,FPlatformTime::Cycles64()));
 };
 if(CheckStage==0){
  int Passed=0,Closed=0,LootRoutes=0,WalkerRoutes=0;
  for(auto& Door:Doors){
   FVector V(120,0,120),C=Door.Center+FVector(0,0,120);
   if(!Clear(C-V,C+V)&&!Clear(C-FVector(120,0,0),C+FVector(120,0,0)))Closed++;
   Door.Open=true;
  }
  DoorStep(1);
  for(int I=-2;I<2;I++)for(int J=-2;J<2;J++)for(int S:{-1,1}){
   FVector A(I*2400+1200,J*2400+1200,0),B=A+FVector(S*860,0,0);
   bool OK=Clear(B,A,36)&&Clear(B,A,32)&&Indoors(A)&&!Indoors(B);
   for(float Radius:{32.f,32.f*1.12f}){
    FVector From=B;
    for(int Step=1;Step<=43;Step++){
     FVector To=B-FVector(S*20*Step,0,0);
     if(!Clear(From,To,Radius))break;
     From=To;
    }
    if(From.Equals(A))WalkerRoutes++;
   }
   FVector Reach=A+FVector(S*330,S*185,0);
   FVector Target=A+FVector(S*330,S*320,110);
   for(const auto& Item:Items){
    if(Item.Root->GetComponentLocation().Equals(Target,1.)&&Clear(A,Reach,36)
       &&Clear(Reach+FVector(0,0,110),Target+FVector(0,0,15))
       &&FVector::Dist(Reach,Target)<260){LootRoutes++;break;}
   }
   for(int Y:{0,160}){
    FVector V(0,Y,140);
    OK&=Clear(B+V,A+V)==(Y==0);
   }
   if(OK&&!Clear(B+FVector(0,160,0),A+FVector(0,160,0),36))Passed++;
  }
  UE_LOG(LogTemp,Display,TEXT("M37 doors + walls + shots: %d/32"),Passed);
  UE_LOG(LogTemp,Display,TEXT("M37 cabin loot=%d/32 walker paths=%d/64"),LootRoutes,WalkerRoutes);
  ensureAlways(LootRoutes==32&&WalkerRoutes==64);
  int Entered=0;
  for(auto A:Ruins){
   FVector B=A-FVector(175,0,0),C=A+FVector(210,0,0);
   if(Clear(B,C,36)&&Clear(C,C+FVector(0,200,0),36)&&Indoors(C)&&!Indoors(B)
      &&!Clear(B+FVector(0,-95,120),C+FVector(0,-95,120)))Entered++;
  }
  UE_LOG(LogTemp,Display,TEXT("M37 closed doors: %d/%d ruins=%d/%d"),Closed,Doors.Num(),Entered,Ruins.Num());
  ensureAlways(Closed==40&&Entered==8&&Passed==32);
  ensureAlways(Clear({4900,0,0},{11950,0,0},36)&&!Clear({11950,0,0},{12001,0,0},36));
  for(auto& Door:Doors)Door.Open=Door.Center.Y==1200&&Door.Center.X>0&&Door.Center.X<2000;
  DoorStep(1);
  CheckStage++;
 }else if(CheckStage==1&&Game.Time>2){
  FScreenshotRequest::RequestScreenshot(TEXT("Street.png"),true,false);
  CheckStage++;
 }else if(CheckStage==2&&Game.Time>3){
  SetActorLocation({710,1200,0});Yaw=-17;CheckStage++;
 }else if(CheckStage==3&&Game.Time>5){
  FScreenshotRequest::RequestScreenshot(TEXT("Inside.png"),true,false);CheckStage++;
 }else if(CheckStage==4&&Game.Time>6){
  int Models=0,IcyCount=0;
  for(const auto& E:Enemies){
   if(E.Model)Models++;
   if(E.Icy)IcyCount++;
  }
  UE_LOG(LogTemp,Display,TEXT("M37 zombies=%d rimewalker=%d models=%d"),Enemies.Num()-IcyCount,IcyCount,Models);
  ensureAlways(IcyCount==2&&Enemies.Num()-IcyCount==7*IcyCount&&Models==Enemies.Num());
  SetActorLocation({-2400,0,0});Yaw=0;Pitch=0;
  if(Enemies.Num()){
   auto& Walker=Enemies.Last();
   Walker.Root->SetWorldLocation({-2260,0,0});Walker.Attack=0;
   Noise(500);
  }
  CheckStage++;
 }else if(CheckStage==5&&Game.Time>9.6){
  UE_LOG(LogTemp,Display,TEXT("M37 friendly=%d health=%.1f infection=%.1f"),Friendly,Game.Hp,Game.Virus);
  Game.Delay=0;Shoot();CheckStage=7;
 }else if(CheckStage==100&&Game.Time>14.6f){
  FScreenshotRequest::RequestScreenshot(TEXT("Smoke.png"),true,false);CheckStage++;
 }else if(CheckStage==101&&Game.Time>16.2f){
  FScreenshotRequest::RequestScreenshot(TEXT("Exhale.png"),true,false);CheckStage=110;
 }else if(CheckStage==110&&Game.Time>18.3f){
  CheckStage=101;
  Game.Switch(3);CheckStage++;
 }else if(CheckStage==102&&Game.Time>19){
  FScreenshotRequest::RequestScreenshot(TEXT("Pistol.png"),true,false);CheckStage++;
 }else if(CheckStage==103&&Game.Time>20){
  SetActorLocation({0,0,0});Yaw=0;Pitch=0;Game.Hp=100;
  CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::E,IE_Pressed,FPlatformTime::Cycles64()));
  CheckStage++;
 }else if(CheckStage==104&&Game.Time>20.35f){
  CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::E,IE_Released,FPlatformTime::Cycles64()));
  UE_LOG(LogTemp,Display,TEXT("M37 pickup=%d pistol=%d"),MovingItem!=nullptr,Game.Pistol);
  FScreenshotRequest::RequestScreenshot(TEXT("Pickup.png"),true,false);CheckStage++;
 }else if(CheckStage==105&&Game.Time>21){
  Game.Switch(1);Game.Hp=100;
  CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::RightMouseButton,IE_Pressed,FPlatformTime::Cycles64()));
  CheckStage++;
 }else if(CheckStage==106&&Game.Time>21.7f){
  FScreenshotRequest::RequestScreenshot(TEXT("Aim.png"),true,false);CheckStage++;
 }else if(CheckStage==107&&Game.Time>22){
  auto* PC=CastChecked<APlayerController>(GetController());
  PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::RightMouseButton,IE_Released,FPlatformTime::Cycles64()));
  PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::LeftControl,IE_Released,FPlatformTime::Cycles64()));
  Game.Hp=100;SetActorLocation({611,6,0});Yaw=34;Pitch=-8;
  CheckStage++;
 }else if(CheckStage==108&&Game.Time>23){
  FScreenshotRequest::RequestScreenshot(TEXT("Car.png"),true,false);CheckStage++;
 }else if(CheckStage==109&&Game.Time>23.7f){
  SetActorLocation({-125,-50,0});Yaw=0;Pitch=-4;Game.Hp=100;
  for(auto& E:Enemies)if(E.Model&&E.Health>0){E.Root->SetWorldLocation({178,-50,0});E.Goal=GetActorLocation();E.Memory=5;break;}
  CheckStage=111;
 }else if(CheckStage==111&&Game.Time>24.65f){
  FScreenshotRequest::RequestScreenshot(TEXT("Walker.png"),true,false);CheckStage++;
 }else if(CheckStage==112&&Game.Time>25.4f){
  SetActorLocation({710,1200,0});Game.Hp=100;Game.Switch(3);Game.Fire();
  ReloadKey(IE_Pressed);CheckStage++;
 }else if(CheckStage==113&&Game.Time>25.55f){
  ReloadKey(IE_Released);CheckStage++;
 }else if(CheckStage==114&&Game.Time>26.9f){
  UE_LOG(LogTemp,Display,TEXT("M37 R pistol=%d mags=%d"),Game.Magazine,Game.Mags);
  Game.Rifle=true;Game.Rounds=1;Game.Switch(2);
  ReloadKey(IE_Pressed);CheckStage++;
 }else if(CheckStage==115&&Game.Time>27.05f){
  ReloadKey(IE_Released);CheckStage++;
 }else if(CheckStage==116&&Game.Time>28.35f){
  UE_LOG(LogTemp,Display,TEXT("M37 R rifle=%d reserve=%d"),Game.RifleLoaded,Game.Rounds);

  SetActorLocation({0,0,0});Yaw=0;Pitch=0;Game.Bag=true;CheckStage++;
 }else if(CheckStage==117&&Game.Time>29.15f){
  FScreenshotRequest::RequestScreenshot(TEXT("Survivor.png"),true,false);CheckStage++;
 }else if(CheckStage==118&&Game.Time>29.65f){
  Game.Bag=false;
  CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::W,IE_Pressed,FPlatformTime::Cycles64()));CheckStage++;
 }else if(CheckStage==119&&Game.Time>30.1f){
  UE_LOG(LogTemp,Display,TEXT("M37 walk speed=%.1f"),Travel.Size());
  CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::W,IE_Released,FPlatformTime::Cycles64()));CheckStage++;
 }else if(CheckStage==120&&Game.Time>30.45f){
  UE_LOG(LogTemp,Display,TEXT("M37 stopped=%.1f"),Travel.Size());
  SetActorLocation({0,0,0});Yaw=0;Pitch=-3;Game.Switch(1);
  for(auto& E:Enemies)if(E.Health>0){E.Root->SetWorldLocation({140,0,0});E.Goal=GetActorLocation();E.Memory=4;break;}
  CheckStage++;
 }else if(CheckStage==121&&Game.Time>31.5f){
  FScreenshotRequest::RequestScreenshot(TEXT("Infected.png"),true,false);CheckStage++;
 }else if(CheckStage==122&&Game.Time>32.f){
  SetActorLocation({0,2400,0});Yaw=0;Pitch=-10;
  bool Selected=false;
  for(auto& E:Enemies){
   if(!E.Icy||Selected){E.Root->SetWorldLocation({-3200,-3200,0});continue;}
   Selected=true;
   E.Root->SetWorldLocation({425,2400,0});E.Goal=GetActorLocation();E.Memory=8;
   UE_LOG(LogTemp,Display,TEXT("M37 rimewalker health=%.0f scale=%.2f"),E.Health,E.Scale());
  }
  CheckStage++;
 }else if(CheckStage==123&&Game.Time>33.4f){
  FScreenshotRequest::RequestScreenshot(TEXT("Rimewalker.png"),true,false);CheckStage++;
 }else if(CheckStage==124&&Game.Time>34.f){
  Pitch=6;
  for(auto& E:Enemies)if(E.Icy){E.Root->SetWorldLocation({150,2400,0});E.Attack=0;break;}
  CheckStage++;
 }else if(CheckStage==125&&Game.Time>35.8f){
  UE_LOG(LogTemp,Display,TEXT("M37 contact friendly=%d hp=%.0f frost=%.0f"),Friendly,Game.Hp,Game.Frostbite);
  FScreenshotRequest::RequestScreenshot(TEXT("RimeClose.png"),true,false);CheckStage++;
 }else if(CheckStage==126&&Game.Time>36.3f){
  // Only the automated session enables combat for one hit.
  Friendly=false;
  for(auto& E:Enemies)if(E.Icy)E.Attack=0;
  CheckStage++;
 }else if(CheckStage==127){
  UE_LOG(LogTemp,Display,TEXT("M37 test strike hp=%.0f frost=%.0f virus=%.0f speed=%.1f"),Game.Hp,Game.Frostbite,Game.Virus,Game.Speed(false,false));
  Friendly=true;CheckStage++;
 }else if(CheckStage==128&&Game.Time>36.9f){
  if(Ruins.Num()){
   Game.Frostbite=0;Game.Hp=100;NoticeTime=0;
   SetActorLocation(Ruins[0]+FVector(-1340,-780,0));Yaw=24;Pitch=6;CheckStage++;
  }else CheckStage=132;
 }else if(CheckStage==129&&Game.Time>38.6f){
  FScreenshotRequest::RequestScreenshot(TEXT("Abandoned.png"),true,false);CheckStage++;
 }else if(CheckStage==130&&Game.Time>39.2f){
  SetActorLocation(Ruins[0]-FVector(155,0,0));Yaw=0;Pitch=0;UseDoor(true);CheckStage++;
 }else if(CheckStage==131&&Game.Time>40.5f){
  UE_LOG(LogTemp,Display,TEXT("M37 entry E open=%d"),Clear(GetActorLocation(),Ruins[0]+FVector(205,0,0),36));
  SetActorLocation(Ruins[0]+FVector(90,-85,0));Yaw=10;Pitch=-6;CheckStage++;
 }else if(CheckStage==132&&Game.Time>42.f){
  FScreenshotRequest::RequestScreenshot(TEXT("RuinInterior.png"),true,false);CheckStage++;
 }else if(CheckStage==133&&Game.Time>42.6f){
  SetActorLocation({-235,170,0});Yaw=36;Pitch=7;CheckStage++;
 }else if(CheckStage==134&&Game.Time>44.6f){
  FScreenshotRequest::RequestScreenshot(TEXT("CabinFront.png"),true,false);CheckStage++;
 }else if(CheckStage==135&&Game.Time>45.2f){
  SetActorLocation({0,1200,0});Yaw=0;Pitch=6;CheckStage++;
 }else if(CheckStage==136&&Game.Time>47.2f){
  FScreenshotRequest::RequestScreenshot(TEXT("CabinDoor.png"),true,false);CheckStage++;
 }else if(CheckStage==137&&Game.Time>47.9f){
  // Isolate one real actor of each size for the final automated pursuit test.
  auto Crowd=MoveTemp(Enemies);
  const bool Passive=Friendly;
  Friendly=false;
  SetActorLocation({985,1200,0});
  int Entered=0;
  for(bool Icy:{false,true}){
   auto* Sample=Crowd.FindByPredicate([Icy](const FFrostEnemy& E){return E.Icy==Icy&&E.Health>0;});
   if(!Sample)continue;
   auto Start=Sample->Root->GetComponentTransform();
   auto& Walker=Enemies.Add_GetRef(*Sample);
   Walker.Root->SetWorldLocation({285,1200,0});
   Walker.Attack=30;
   Walker.Memory=0;
   for(int Step=0;Step<180;Step++)UpdateEnemies(1.f/30);
   FVector End=Walker.Root->GetComponentLocation();
   if(Indoors(End)&&End.X>740&&End.X<900)Entered++;
   Walker.Root->SetWorldTransform(Start);
   Enemies.Reset();
  }
  Friendly=Passive;
  Enemies=MoveTemp(Crowd);
  UE_LOG(LogTemp,Display,TEXT("M37 cabin pursuit through doorway=%d/2"),Entered);
  ensureAlways(Entered==2);
  CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));CheckStage++;
 }else if(CheckStage>=7&&CheckStage<100&&Game.Time>10){
  struct FStroke{float At;FKey Key;bool Down;};
  static const FStroke Sequence[]={
   {10.1f,EKeys::LeftControl,true},{10.5f,EKeys::R,true},{10.62f,EKeys::R,false},
   {11.02f,EKeys::LeftControl,true}
  };
  auto* PC=CastChecked<APlayerController>(GetController());
  if(CheckStage==7){
   Game.Hp=100;SetActorLocation({710,1200,0});Yaw=0;Pitch=0;
  }
  int Index=CheckStage-7;
  if(Index<UE_ARRAY_COUNT(Sequence)){
   auto& Key=Sequence[Index];
   if(Game.Time>Key.At){
    if(Index==3)FScreenshotRequest::RequestScreenshot(TEXT("Reload.png"),true,false);
    PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key.Key,Key.Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    CheckStage++;
   }
  }else if(Game.Time>13.3f){
   UE_LOG(LogTemp,Display,TEXT("M37 key test: Ctrl=%d height=%.0f ready=%d/%d ammo=%d"),Low,Eye->GetRelativeLocation().Z,Game.Ready(0),Game.Ready(1),Game.Ammo);
   CheckStage=100;Game.Cigs=1;Game.Smoke();Smoking=4.8f;
  }
 }
}
