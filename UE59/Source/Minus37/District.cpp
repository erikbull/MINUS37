#include "Frost.h"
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
 return FMath::Abs(P.X)<4800&&FMath::Abs(P.Y)<4800&&
  FMath::Abs(FMath::Fmod(FMath::Abs(P.X),2400.)-1200)<700&&
  FMath::Abs(FMath::Fmod(FMath::Abs(P.Y),2400.)-1200)<700;
}
void AFrostPawn::Cabin(FVector A,int H,uint32 Color,int Type){
 auto Lamp=[&](FVector Offset,float Power,float Radius,FLinearColor Tint){
  auto* Light=NewObject<UPointLightComponent>(this);
  Light->SetupAttachment(WorldRoot);Light->SetRelativeLocation(A+Offset);
  Light->SetLightColor(Tint);Light->SetIntensity(Power);
  Light->SetAttenuationRadius(Radius);Light->SetCastShadows(false);Light->RegisterComponent();
 };
 Lamp({0,0,222},2450,975,{1,.74f,.51f});
 Piece(WorldRoot,A+FVector(0,0,268),{5,5,64},0x302b26,2);
 Piece(WorldRoot,A+FVector(0,0,240),{64,64,22},0x394347,3);
 Piece(WorldRoot,A+FVector(0,0,230),{32,32,20},0xffd69a,1);
 Lamp({320,-822,270},4850,975,{1,.48f,.21f});
 Lamp({-370,-872,255},1760,900,{.61f,.75f,1});
 for(int S:{-1,1}){
  Piece(WorldRoot,A+FVector(S*111,-707,290),{11,24,71},0x4c4945);
 }
 Piece(WorldRoot,A+FVector(0,-721,283),{289,19,64},0x293f45);
 for(int Z:{255,311})Piece(WorldRoot,A+FVector(0,-734,Z),{287,6,3},0xb9975d);
 if(Type%4==0){
  Piece(WorldRoot,A+FVector(0,-737,282),{46,8,14},0x9dcaa3);
  Piece(WorldRoot,A+FVector(0,-737,282),{14,8,46},0x9dcaa3);
 }
 Piece(WorldRoot,A+FVector(320,-758,305),{10,132,9},0x242525);
 Piece(WorldRoot,A+FVector(320,-810,281),{29,29,44},0xffcb74,2);
 Piece(WorldRoot,A+FVector(320,-810,305),{64,64,25},0x263336,3);
 for(int S:{-1,1})Lamp({S*582.,0,205},420,460,{.53f,.7f,1});
 auto Solid=[&](FVector Offset,FVector Size,uint32 Tint){
  Blocks.Add(FBox(A+Offset-Size*.5,A+Offset+Size*.5));
  auto* Face=Piece(WorldRoot,A+Offset,Size,Tint);
  if(Tint==Color){
   Face->SetMaterial(0,Finish(Face,Color,TEXT("Brick"),.86f,float(FMath::Max(Size.X,Size.Y)/485.),float(Size.Z/300.)));
  }
 };
 Solid({0,0,(H+300)*.5},{1400,1400,H-300.},Color);
 Piece(WorldRoot,A+FVector(0,0,298),{1380,1380,5},0x867969);
 Piece(WorldRoot,A+FVector(0,0,1),{1370,1370,2},0x785641);
 for(int S:{-1,1}){
  Piece(WorldRoot,A+FVector(0,S*730,0),{1230,170,102},0xdce7f1,1);
  Solid({0,S*688.,150},{1400,24,300},Color);
  FVector Center=A+FVector(S*688,0,0);
  auto* Pivot=Node(WorldRoot,Center-FVector(0,86,0));
  Doors.Add({Pivot,Center,S});
  Piece(Pivot,{0,86,118},{10,172,236},0x785641);
  for(int Y:{9,163})Piece(Pivot,{0,double(Y),118},{14,11,236},0x48342c);
  for(int Z:{15,106,223})Piece(Pivot,{0,86,double(Z)},{14,172,11},0x47312a);
  for(int Face:{-1,1}){
   Piece(Pivot,{Face*9.,148,101},{9,23,5},0xb59a69,1);
   Piece(Pivot,{Face*6.,86,164},{4,101,70},0x294253);
   Piece(Pivot,{Face*9.,86,164},{4,6,74},0x503b30);
  }
  Solid({S*688.,0,268},{24,184,64},Color);
  for(int Side:{-1,1}){
   Solid({S*688.,Side*396.,150},{24,608,300},Color);
   Piece(WorldRoot,A+FVector(S*700,Side*94,120),{32,13,240},0x49332b);
   Piece(WorldRoot,A+FVector(S*707,Side*398,33),{18,602,66},0x48535a);
   for(int W:{180,480}){
    Piece(WorldRoot,A+FVector(S*711,Side*W,180),{10,7,140},0x756252);
    Piece(WorldRoot,A+FVector(S*715,Side*W,111),{32,170,9},0xd2e1ea,1);
   }
   Piece(WorldRoot,A+FVector(S*724,Side*452,3),{162,460,74},0xd8e7f2,1);
  }
  Piece(WorldRoot,A+FVector(S*754,0,252),{164,272,18},0x453731);
  Piece(WorldRoot,A+FVector(S*760,0,265),{192,311,34},0xe4eff7,1);
  Piece(WorldRoot,A+FVector(S*706,0,310),{31,1440,23},0x4c4945);
  Solid({S*330.,S*320.,44},{196,85,88},0x6a4832);
  Piece(WorldRoot,A+FVector(S*330,S*320,92),{210,98,10},0x996c49);
  Solid({S*505.,-S*540.,84},{82,213,168},0x49372c);
  for(int Z:{55,108,160})Piece(WorldRoot,A+FVector(S*455,-S*540,Z),{26,215,7},0xaa7b50);
  Solid({0,S*480.,150},{19,390,300},0x66564c);
  int K=Type%4==0?(S>0?9:10):Type==9&&S>0?8:S>0?4:2;
  auto* Obj=Piece(WorldRoot,A+FVector(S*330,S*320,110),{19,19,27},K==9?0xdc5541:K==10?0x50c4b8:0xb29051,2);
  Items.Add({Obj,K,0});
 }
 FirePit(A+FVector(-252,216,0),true);
}

void AFrostPawn::VerifyWorld(){
 auto ReloadKey=[this](EInputEvent Event){
  CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::R,Event,FPlatformTime::Cycles64()));
 };
 if(CheckStage==0){
  int Passed=0,Closed=0;
  for(auto& Door:Doors){
   FVector V(120,0,120),C=Door.Center+FVector(0,0,120);
   if(!Clear(C-V,C+V)&&!Clear(C-FVector(120,0,0),C+FVector(120,0,0)))Closed++;
   Door.Open=true;
  }
  DoorStep(1);
  for(int I=-2;I<2;I++)for(int J=-2;J<2;J++)for(int S:{-1,1}){
   FVector A(I*2400+1200,J*2400+1200,0),B=A+FVector(S*860,0,0);
   bool OK=Clear(B,A,36)&&Clear(B,A,32)&&Indoors(A)&&!Indoors(B);
   for(int Y:{0,160}){
    FVector V(0,Y,140);
    OK&=Clear(B+V,A+V)==(Y==0);
   }
   if(OK&&!Clear(B+FVector(0,160,0),A+FVector(0,160,0),36))Passed++;
  }
  UE_LOG(LogTemp,Display,TEXT("M37 doors + walls + shots: %d/32"),Passed);
  UE_LOG(LogTemp,Display,TEXT("M37 closed doors: %d/32"),Closed);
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
