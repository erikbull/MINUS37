#include "Frost.h"
#include "Private/World/Routes.h"
#include "Private/World/Furniture.h"
#include "Private/World/HouseFloor.h"
#include "TimberLots.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "InputKeyEventArgs.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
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
 if(FMath::Abs(P.X+32800)<158&&FMath::Abs(P.Y-371)<163&&P.Z<1128)return true;
 if(FMath::Abs(P.X+32795)<147&&FMath::Abs(P.Y+385)<144&&P.Z<1120)return true;
 for(const FVector& C:CabinBases)
  if(FMath::Abs(P.X-C.X)<686&&FMath::Abs(P.Y-C.Y)<686)return true;
 if(TimberLots::InYard(P.X,P.Y,686))return true;
 if(FMath::Abs(P.X-91000)<6000 && FMath::Abs(P.Y+119000)<3250 && P.Z<600)return true;
 for(const FVector& A:Ruins){
  FVector Q=P-A;
  if(Q.X>0&&Q.X<830&&Q.Y> -225&&Q.Y<465)return true;
 }
 return false;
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
  return M;
 };
 CabinBases.Add(A);
 Timber({0,0,-3},{1380,1380,6});
 const bool Upper=Type>=20 && TimberLots::Upstairs(Type-20);
 LayBoards(this,House,Type,Upper);
 const double Attic=Upper?600.:300.;
 Timber({0,0,Attic-1},{1380,1380,6});
 Block({0,0,Attic},{1400,1400,10});
 auto Furnish=[&](const TCHAR* Name,FVector Offset,double Angle){
  auto* M=Part(Name,Offset,{0,Angle,0},{1,1,1});
  const FBox Bounds=M->GetStaticMesh()->GetBoundingBox().TransformBy(M->GetRelativeTransform());
  Block(Bounds.GetCenter(),Bounds.GetSize());
 };
 FRoomPlacement Place{this,House,A,Blocks};
 auto Bedding=[&](FVector Position,bool Double){
  auto* Bed=Node(House,Position);
  if(!Double)Bed->SetRelativeScale3D({.87,.82,1});
  Loft(Bed,{{-93,0,38,95,2},{-87,0,40,104,8},{-67,0,40,105,9},{64,0,40,105,9},{88,0,39,103,7},{93,0,38,95,2}},0x9a8b75,TEXT("Hide"),.16,.94f);
  Loft(Bed,{{-97,23,33,69,2},{-93,23,45,79,6},{-78,21,51,81,5},{-43,21,52,80,6},{-21,24,51,78,5},{2,25,54,79,5},{43,21,52,81,6},{78,22,51,80,5},{92,24,44,77,5},{97,23,31,72,2}},Type%2?0x513a32:0x434d45,TEXT("Hide"),.18,.97f);
  for(int Side:{-1,1}){
   auto* Pillow=Node(Bed,{Side*44.,-79,54});
   Pillow->SetRelativeRotation({0,Side*7.,0});
   Loft(Pillow,{{-37,0,0,20,1},{-28,0,1,25,7},{-4,0,2,26,10},{26,0,1,25,8},{37,0,0,19,1}},0xb6a994,TEXT("Hide"),.52,.98f);
  }
 };
 const bool Study=Type%3!=1;
 Place(Type%2?TEXT("Carpet_01"):TEXT("Carpet_02"),{65,-52,0},Type%3?0:4,false,.94,false);
 Place(Study?TEXT("Desk_01a"):TEXT("Dresser_01a"),{-205,621,0},180);
 if(Study)Place(Type%2?TEXT("Chair_01"):TEXT("Chair_02"),{-190,519,0},Type%2?-8:13,false);
 Place(TEXT("Sink_01a"),{620,425,0},90);
 Place(Type%2?TEXT("Cabinet_02a"):TEXT("Dresser_01a"),{-622,-363,0},-90);
 if(!Upper){
  Place(Type%2?TEXT("Bed_01a"):TEXT("Bed_02a"),{223,-538,0},0);
  Bedding({223,-538,0},Type%2!=0);
  Place(TEXT("Table_Small_01a"),{390,-616,0},0);
 }else{
  Place(TEXT("Couch"),{244,-558,0},0,false,.71);
  Place(TEXT("Table_Small_01a"),{242,-389,0},0);
 }
 if(Type%3==2)Place(TEXT("Couch"),{-318,-566,0},0,false,.74);
 else Furnish(TEXT("Props/Old_Sofa"),{-338,-588,0},0);
 Place(Type%2?TEXT("Chair_02"):TEXT("Chair_01"),{323,435,0},173,false);
 if(Type%2)Furnish(TEXT("Props/Wooden_Crate"),{160,553,0},0);
 if(Upper){
  // Open stairwell with a landing at each end.
  Timber({0,-287.5,294},{1380,805,12});
  Timber({0,487.5,294},{1380,405,12});
  for(int Side:{-1,1}){
   Timber({Side*495.,200,294},{390,170,12});
   for(int Bay=-1;Bay<=1;Bay++){
    Part(TEXT("Modular/Wall_Window_2_4m"),{Side*688.,Bay*460.,300},{0,Side>0?0.:180.,0},{1,1.15,1});
    Part(Bay?TEXT("Modular/Wall_Window_4m"):TEXT("Modular/Wall_4m"),{Bay*460.,Side*688.,300},{0,Side*90.,0},{1,1.15,1});
   }
   Block({Side*688.,0,450},{24,1400,300});
   Block({0,Side*688.,450},{1400,24,300});
   const double RailY=200+Side*85.;
   Timber({0,RailY,397},{612,8,8});
   Block({0,RailY,200},{608,10,400});
   for(int J=0;J<=10;J++)Timber({J*60.-300,RailY,349},{6,6,98});
   Timber({0,RailY,150},{671,9,23})->SetRelativeRotation({26.565,0,0});
  }
  for(int Step=0;Step<20;Step++){
   Timber({Step*30.-285,200,Step*15.+11},{31,170,8});
   Timber({Step*30.-300,200,Step*15.+7.5},{4,170,15});
  }
  Timber({-300,200,395},{8,170,8});
  Block({-300,200,350},{8,170,100});
  Lamp({0,-150,532},5200,1100,{1,.73f,.48f});
  Place(Type%3?TEXT("Bed_01a"):TEXT("Bed_02a"),{-369,-532,300},0);
  Bedding({-369,-532,300},Type%3!=0);
  Part(TEXT("Props/Mug"),{-180,-610,379},{0,25,0},{1,1,1});
  Lamp({-195,-564,435},720,415,{1,.57f,.30f});
  Piece(House,{-207,-619,381},{20,20,4},0x38342b,2);
  Piece(House,{-207,-619,397},{3,3,32},0x76644f,2);
  Piece(House,{-207,-619,415},{33,33,31},0xe9b175,3);
  Furnish(TEXT("Props/Cardboard_Box_Open_1"),{527,529,300},-8);
  Place(TEXT("Table_Small_01a"),{-191,-615,300},0);
  Place(TEXT("Carpet_01"),{-205,-235,300},0,false,1,false);
  Place(TEXT("Dresser_01a"),{600,-319,300},90);
  Place(TEXT("Desk_01a"),{202,-613,300},0);
  Place(TEXT("Chair_01"),{216,-505,300},165,false);
  Place(TEXT("Cabinet_02a"),{42,624,300},180);
  Furnish(TEXT("Props/Wooden_Crate"),{-552,540,300},0);
 }
 const TCHAR* Paint[]={TEXT("Wood_Planks_Painted_Red"),TEXT("Wood_Planks_Painted_Blue"),TEXT("Wood_Planks_Painted_Green"),TEXT("Wood_Planks_Painted")};
 auto* Siding=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Modular_Rural_Cabin/Materials/Instances/%s"),Paint[(Type+Type/4)%4]));
 const double Rise=Type>=20?1.35+.32*(Type%4):(H>=1200?1.82:1.55);
 if(Type>=20){
  const int Face=Type%2?1:-1;
  const double Width=Type%3==0?800:400;
  Part(Width==800?TEXT("Modular/Porch_Roof_8x4m"):TEXT("Modular/Porch_Roof_4x4m"),
       {Face*688.,0,313},{0,Face*90.,0},{1,1,1});
  for(int Post:{-1,1}){
   Block({Face*1060.,Post*(Width*.5-12),139},{16,16,280});
   Piece(House,{Face*1060.,Post*(Width*.5-12),-32},{34,34,142},0x5c5246);
  }
  if(Type%3==2){
   Furnish(TEXT("Props/Caravan"),{0,1370,0},90);
  }
  for(int Panel=0;Panel<3+Type%4;Panel++){
   Furnish(TEXT("Props/Fence_Old_1_2m"),{Panel*198.-510,-1030,-18},0);
  }
 }
 const double Peak=Attic+174*Rise;
 double FlueX=Type%2?354.:-354.;
 Part(TEXT("Props/Metal_Chimney_1"),{FlueX,-264,Peak-76},{0,0,0},{1.6,1.6,1.65});
 Piece(House,{FlueX,-264,Peak+140},{57,54,10},0xe3ecf2,1);
 for(int I=-1;I<=1;I++){
  Part(I<0?TEXT("Modular/Roof_End_Left_4m"):I>0?TEXT("Modular/Roof_End_Right_4m"):TEXT("Modular/Roof_4m"),{I*460.,0,Attic},{0,0,0},{1.15,3.45,Rise});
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
   const TCHAR* Window=Type>=20 && (Type+I+S)%2?TEXT("Modular/Wall_Window_2_4m"):TEXT("Modular/Wall_Window_4m");
   Wall(I?Window:TEXT("Modular/Wall_Door_4m"),{S*688.,I*460.,0},S>0?0:180);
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
  const double Course=(Peak-Attic)/Courses;
  for(int Row=0;Row<Courses;Row++){
   double Width=688.*(Courses-Row)/Courses;
   double Z=Attic+Course*(Row+.5);
   for(int Half:{-1,1})
    Part(TEXT("Props/Old_Planks_Plank_1"),{S*686.,Half*Width*.5,Z},
     {0,90,90},{(Width+4)/151.,(Course+4)/7.4,2});
   Block({S*686.,0,Z},{12,Width*2,Course});
  }
  Part(TEXT("Props/Old_Planks_Plank_1"),{S*694.,0,(Peak+Attic)*.5},{90,0,0},{(Peak-Attic)/152.,2.2,2});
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
  EnableSnow(Piece(House,{0,S*782.,-5},{1170,156,89},0xdce7f1,1));
  Part(TEXT("Props/Wooden_Table_Small"),{S*330.,S*320.,0},{0,90,0},{1.2,1.7,1.15});
  Part(S>0?TEXT("Props/Bowl"):TEXT("Props/Mug"),{S*380.,S*325.,96},{0,Type*13.,0},{1,1,1});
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
 const bool CedarTest=FParse::Param(FCommandLine::Get(),TEXT("M37Cedar"));
 if(HudCheck&&(CedarTest||FParse::Param(FCommandLine::Get(),TEXT("M37Routes")))){
  auto Stand=[&](int Route,double U){
   auto XY=TimberRoad::Axis(Route,U);
   if(Route==3){double Y=-35500.+6000*U;return FVector(Cedar::West(Y),Y,Terrain(Cedar::West(Y),Y)+7);}
   FVector Loc(XY.X,XY.Y,0);
   Loc.Z=SnowHeight(Loc,Terrain(XY.X,XY.Y));return Loc;
  };
  auto Look=[&](int Route,double U,double Angle,double Height){
   FVector Loc=Stand(Route,U);Loc.Z+=Height;FreeFlight=Height>0;SetActorLocation(Loc);
   Yaw=Angle;Pitch=Height>0?-36:-4;
  };
  if(CheckStage==0){
   for(int R=0;R<(CedarTest?4:3);R++){
    int Failed=0;const int Count=R==0?2500:R==1?240:R==3?240:5300;
    FVector A=Stand(R,0);
    for(int I=1;I<=Count;I++){
     FVector B=Stand(R,double(I)/Count);
     bool OK=Crossing(B.X,B.Y)&&FMath::Abs(B.Z-A.Z)<2+.95*FVector::Dist2D(A,B);
     for(int Z:{0,72,144})OK&=Clear(A+FVector(0,0,Z),B+FVector(0,0,Z),36);
     if(!OK&&Failed++<4)UE_LOG(LogTemp,Warning,TEXT("Route obstruction %d %s"),R,*B.ToString());
     A=B;
    }
    UE_LOG(LogTemp,Display,TEXT("Route %d tests=%d failures=%d"),R,Count,Failed);
   }
   if(CedarTest){Look(2,.201,-49,1730);Pitch=-27;}else Look(0,.936,-102,2890);CheckStage++;
  }else if(CheckStage==1&&Game.Time>5){
   FScreenshotRequest::RequestScreenshot(CedarTest?TEXT("CedarBridge.png"):TEXT("RingFork.png"),false,false);CheckStage++;
  }else if(CheckStage==2&&Game.Time>6){if(CedarTest){Look(2,.105,-48,2900);Pitch=-31;}else Look(2,.977,-90,0);CheckStage++;
  }else if(CheckStage==3&&Game.Time>11){
   FScreenshotRequest::RequestScreenshot(CedarTest?TEXT("CedarVillage.png"):TEXT("MillApproach.png"),false,false);CheckStage++;
  }else if(CheckStage==4&&Game.Time>12){if(CedarTest){Look(3,.03,81,480);Pitch=-10;}else Look(2,.32,-42,0);CheckStage++;
  }else if(CheckStage==5&&Game.Time>16){
   FScreenshotRequest::RequestScreenshot(CedarTest?TEXT("CedarWest.png"):TEXT("ForestRoute.png"),false,false);CheckStage++;
  }else if(Game.Time>17)CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
  return;
 }
 if(HudCheck&&FParse::Param(FCommandLine::Get(),TEXT("M37SnowRoad"))){
  if(CheckStage==0){
   int Dry=0;
   for(const auto& Base:CabinBases){
    bool OK=true;
    for(int X=-600;X<=600;X+=100)for(int Y=-600;Y<=600;Y+=100)
     OK&=SnowHeight(Base+FVector(X,Y,0),Base.Z)<=Base.Z+.5;
    Dry+=OK;
    if(!OK)UE_LOG(LogTemp,Error,TEXT("Snow at cabin %s"),*Base.ToString());
   }
   UE_LOG(LogTemp,Display,TEXT("Snow test dry=%d/%d"),Dry,CabinBases.Num());
   SetActorLocation({3060,12000,Terrain(3060,12000)});Yaw=90;Pitch=-15;CheckStage++;
  }else if(CheckStage==1&&Game.Time>3){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::W,IE_Pressed,FPlatformTime::Cycles64()));CheckStage++;
  }else if(CheckStage==2&&(GetActorLocation().Y>12420||Game.Time>5.5)){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::W,IE_Released,FPlatformTime::Cycles64()));
   FVector Here=GetActorLocation();UE_LOG(LogTemp,Display,TEXT("Snow test walk height=%.1f y=%.1f"),Here.Z-Terrain(Here.X,Here.Y),Here.Y);CheckStage++;
  }else if(CheckStage==3&&Game.Time>6){
   SetActorLocation({3400,11930,Terrain(3400,11930)});Yaw=187;Pitch=-5;CheckStage++;
  }else if(CheckStage==4&&Game.Time>9){
   FScreenshotRequest::RequestScreenshot(TEXT("Bypass.png"),false,false);CheckStage++;
  }else if(CheckStage==5&&Game.Time>10){
   const FVector Base=CabinBases[8];SetActorLocation(Base+FVector(447,0,0));Yaw=-129;Pitch=-19;CheckStage++;
  }else if(CheckStage==6&&Game.Time>14){
   FScreenshotRequest::RequestScreenshot(TEXT("DryCabin.png"),false,false);CheckStage++;
  }else if(Game.Time>18)CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
  return;
 }
 if(HudCheck&&FParse::Param(FCommandLine::Get(),TEXT("M37Flight"))){
  auto Key=[this](FKey Button,bool Press){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,Press?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  };
  if(CheckStage==0&&Game.Time>1){Key(EKeys::J,true);CheckStage++;}
  else if(CheckStage==1){Key(EKeys::J,false);Key(EKeys::SpaceBar,true);CheckStage++;}
  else if(CheckStage==2&&Game.Time>2){
   UE_LOG(LogTemp,Display,TEXT("Flight up=%d z=%.1f"),FreeFlight,GetActorLocation().Z);
   Key(EKeys::SpaceBar,false);Key(EKeys::LeftControl,true);CheckStage++;
  }else if(CheckStage==3&&Game.Time>2.4f){
   UE_LOG(LogTemp,Display,TEXT("Flight down z=%.1f"),GetActorLocation().Z);
   Key(EKeys::LeftControl,false);Key(EKeys::J,true);CheckStage++;
  }else if(CheckStage==4&&Game.Time>3){
   UE_LOG(LogTemp,Display,TEXT("Flight landed=%d z=%.1f"),!FreeFlight,GetActorLocation().Z);
   CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));CheckStage++;
  }
  return;
 }
 if(HudCheck&&FParse::Param(FCommandLine::Get(),TEXT("M37Pass"))){
  if(CheckStage==0&&Game.Time>6){
   FScreenshotRequest::RequestScreenshot(TEXT("WinterPass.png"),false,false);CheckStage++;
  }else if(CheckStage==1&&Game.Time>7){
   SetActorLocation({-32630,0,820});Pitch=0;
   UE_LOG(LogTemp,Display,TEXT("Pass blocked=%d"),!Clear(GetActorLocation()+FVector(0,0,72),{-32900,0,892},36));
   UseDoor(true);CheckStage++;
  }else if(CheckStage==2&&Game.Time>10){
   UE_LOG(LogTemp,Display,TEXT("Pass open=%d"),Clear(GetActorLocation()+FVector(0,0,72),{-32900,0,892},36));
   FScreenshotRequest::RequestScreenshot(TEXT("PassGate.png"),false,false);CheckStage++;
  }else if(CheckStage==3&&Game.Time>11)CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
  return;
 }
 if(HudCheck && FParse::Param(FCommandLine::Get(),TEXT("M37Rooms"))){
  const auto& Lot=TimberLots::Centers[0];
  if(CheckStage==0){
   SetActorLocation({Lot.X+435,Lot.Y+180,Terrain(Lot.X,Lot.Y)+300});Yaw=-134;Pitch=-14;CheckStage++;
  }else if(CheckStage==1&&Game.Time>5){
   FScreenshotRequest::RequestScreenshot(TEXT("WinterLoft.png"),false,false);CheckStage++;
  }else if(CheckStage==2&&Game.Time>6){
   SetActorLocation({1200+480,1200-118,0});Yaw=-144;Pitch=-14;CheckStage++;
  }else if(CheckStage==3&&Game.Time>10){
   FScreenshotRequest::RequestScreenshot(TEXT("WinterRooms.png"),false,false);CheckStage++;
  }else if(CheckStage==4&&Game.Time>11){
   TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Groups(this);
   for(auto* Group:Groups){
    if(!Group->GetStaticMesh()||!Group->GetStaticMesh()->GetName().Contains(TEXT("boulder")))continue;
    for(int I=0;I<Group->GetInstanceCount();I++){
     FTransform T;Group->GetInstanceTransform(I,T,true);
     const FVector C=T.TransformPosition(Group->GetStaticMesh()->GetBoundingBox().GetCenter());
     FVector From=C-FVector(487,0,0);From.Z=Terrain(From.X,From.Y);
     if(T.GetScale3D().X<1.17||!Clear(From,From+FVector(280,0,0),36))continue;
     SetActorLocation(From);Yaw=0;Pitch=-12;
     UE_LOG(LogTemp,Display,TEXT("M37 granite blocked=%d"),!Clear(C-FVector(230,0,0),C,36));break;
    }
   }
   CheckStage++;
  }else if(CheckStage==5&&Game.Time>16){
   FScreenshotRequest::RequestScreenshot(TEXT("WinterRocks.png"),false,false);CheckStage++;
  }else if(CheckStage==6&&Game.Time>17)CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
  return;
 }
 if(HudCheck && FParse::Param(FCommandLine::Get(),TEXT("M37People"))){
  if(CheckStage==0){
   SetActorLocation({0,-780,0});Yaw=90;Pitch=-6;
   SpawnMob({-56,-536,0},false);
   SpawnMob({67,-484,0},true);
   for(int I=Enemies.Num()-2;I<Enemies.Num();I++){
    Enemies[I].Root->SetRelativeRotation({0,-90,0});
    Enemies[I].Memory=0;
   }
   CheckStage++;
  }else if(CheckStage==1 && Game.Time>5){
   FScreenshotRequest::RequestScreenshot(TEXT("TimberPeople.png"),true,false);CheckStage++;
  }else if(CheckStage==2 && Game.Time>6){
   Yaw=35;Pitch=-12;CheckStage++;
  }else if(CheckStage==3 && Game.Time>7){
   FScreenshotRequest::RequestScreenshot(TEXT("TimberGrip.png"),true,false);CheckStage++;
  }else if(CheckStage==4 && Game.Time>8){
   Game.Fire();Game.StartReload();CheckStage++;
  }else if(CheckStage==5 && Game.Time>8.6){
   FScreenshotRequest::RequestScreenshot(TEXT("TimberLoading.png"),true,false);CheckStage++;
  }else if(CheckStage==6 && Game.Time>11){
   CheckUntil=Game.Time+2;CheckStage++;
  }else if(CheckStage==7 && Game.Time>12){
   FScreenshotRequest::RequestScreenshot(TEXT("TimberWatch.png"),true,false);CheckStage++;
  }else if(Game.Time>13)CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));
  return;
 }
 if(HudCheck && FParse::Param(FCommandLine::Get(),TEXT("M37Lots"))){
  auto Key=[this](FKey Button,EInputEvent Event){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,Event,FPlatformTime::Cycles64()));
  };
  const int LotIndex=CheckStage/9;
  static float LotDeadline=0;
  if(LotIndex>=UE_ARRAY_COUNT(TimberLots::Centers)){
   CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));return;
  }
  const auto& Lot=TimberLots::Centers[LotIndex];
  const int Side=LotIndex%2?1:-1;
  const FVector Pos=GetActorLocation();
  const float Base=Terrain(Lot.X,Lot.Y);
  switch(CheckStage%9){
   case 0:{
    const double X=Lot.X+Side*2170,Y=Lot.Y+990;
    SetActorLocation({X,Y,Terrain(X,Y)});Travel=FVector::ZeroVector;
    Yaw=Side>0?-155:-25;Pitch=5;
    LotDeadline=Game.Time+(LotIndex==0?5.f:1.6f);CheckStage++;break;
   }
   case 1:
    if(Game.Time>LotDeadline){
     FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("TimberLot%d.png"),LotIndex),true,false);
     CheckStage++;
    }
    break;
   case 2:
    SetActorLocation({Lot.X+Side*840,Lot.Y,Terrain(Lot.X+Side*840,Lot.Y)});
    Yaw=Side>0?180:0;Pitch=0;Key(EKeys::E,IE_Pressed);CheckStage++;break;
   case 3:
    Key(EKeys::E,IE_Released);Key(EKeys::W,IE_Pressed);LotDeadline=Game.Time+2;CheckStage++;break;
   case 4:
    if(FMath::Abs(Pos.X-Lot.X)<420 || Game.Time>LotDeadline){
     Key(EKeys::W,IE_Released);
     UE_LOG(LogTemp,Display,TEXT("TimberLot %d inside=%d offset=%.1f"),LotIndex,Indoors(Pos),Pos.X-Lot.X);
     UE_LOG(LogTemp,Display,TEXT("House %d sofa=%d fence=%d wall=%d"),LotIndex,
      !Clear({Lot.X-340,Lot.Y-300,Base+70},{Lot.X-340,Lot.Y-610,Base+70},36),
      !Clear({Lot.X-582,Lot.Y-900,Base+46},{Lot.X-582,Lot.Y-1130,Base+46},36),
      !Clear({Lot.X+300,Lot.Y+570,Base+72},{Lot.X+300,Lot.Y+850,Base+72},36));
     CheckStage+=TimberLots::Upstairs(LotIndex)?1:5;
    }
    break;
   case 5:
    SetActorLocation({Lot.X-495,Lot.Y+200,Base});Travel=FVector::ZeroVector;Yaw=0;Pitch=8;
    Key(EKeys::W,IE_Pressed);LotDeadline=Game.Time+3;CheckStage++;break;
   case 6:
    if(Pos.X>Lot.X+422 || Game.Time>LotDeadline){
     Key(EKeys::W,IE_Released);Yaw=-132;Pitch=-10;
     UE_LOG(LogTemp,Display,TEXT("House %d upstairs %.1f"),LotIndex,Pos.Z-Base);
     LotDeadline=Game.Time+.6f;CheckStage++;
    }
    break;
   case 7:
    if(Game.Time>LotDeadline){
     FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Loft%d.png"),LotIndex),true,false);
     Yaw=180;Pitch=-12;Key(EKeys::W,IE_Pressed);LotDeadline=Game.Time+3;CheckStage++;
    }
    break;
   case 8:
    if(Pos.X<Lot.X-420 || Game.Time>LotDeadline){
     Key(EKeys::W,IE_Released);Travel=FVector::ZeroVector;
     UE_LOG(LogTemp,Display,TEXT("House %d return %.1f x=%.1f"),LotIndex,Pos.Z-Base,Pos.X-Lot.X);
     CheckStage++;
    }
    break;
  }
  return;
 }
 if(HudCheck && FParse::Param(FCommandLine::Get(),TEXT("M37Hall"))){
  auto Walk=[this](EInputEvent Event){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::W,Event,FPlatformTime::Cycles64()));
  };
  const FVector Pos=GetActorLocation();
  auto Interact=[this](EInputEvent Event){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::E,Event,FPlatformTime::Cycles64()));
  };
  if((CheckStage==2||CheckStage==6) && MillGates.Num()==2){
   auto& Gate=MillGates[CheckStage==2?1:0];
   if(!Gate.Open && FMath::Abs(Pos.Y-Gate.Center.Y)<180){
    UE_LOG(LogTemp,Display,TEXT("Mill gate closed collision=%d"),!Clear(Gate.Center-FVector(0,120,0),Gate.Center+FVector(0,120,0),36));
    Interact(IE_Pressed);
   }else if(Gate.Open && Gate.Slide<10)Interact(IE_Released);
  }
  if(CheckStage==0){
   SetActorLocation({91000,-114300,0});Yaw=-90;Pitch=5;CheckStage++;
  }else if(CheckStage==1 && Game.Time>6){
   FScreenshotRequest::RequestScreenshot(TEXT("MillFront.png"),true,false);
   Walk(IE_Pressed);CheckStage++;
  }else if(CheckStage==2 && Pos.Y<-116600){
   UE_LOG(LogTemp,Display,TEXT("Mill entry indoor=%d"),Indoors(Pos));
   FScreenshotRequest::RequestScreenshot(TEXT("MillInside.png"),true,false);CheckStage++;
  }else if(CheckStage==3 && Pos.Y<-119000){
   Walk(IE_Released);Yaw=172;Pitch=2;CheckStage++;
  }else if(CheckStage==4 && FMath::Abs(Travel.Y)<1){
   FScreenshotRequest::RequestScreenshot(TEXT("MillAisle.png"),true,false);CheckStage++;
  }else if(CheckStage==5){
   Yaw=-90;Walk(IE_Pressed);CheckStage++;
  }else if(CheckStage==6 && Pos.Y<-122600){
   Walk(IE_Released);
   UE_LOG(LogTemp,Display,TEXT("Mill exit outdoor=%d wall=%d column=%d aisle=%d"),
    !Indoors(Pos),!Clear({92000,-115600,0},{92000,-116000,0},36),
    !Clear({91300,-120400,0},{91700,-120400,0},36),
    Clear({85200,-118400,0},{96800,-118400,0},36));
   SetActorLocation({87400,-116550,0});Travel=FVector::ZeroVector;Yaw=0;Pitch=0;CheckStage++;
  }else if(CheckStage==7){
   Walk(IE_Pressed);CheckStage++;
  }else if(CheckStage==8 && Pos.X>88700){
   UE_LOG(LogTemp,Display,TEXT("Mill gallery height=%.1f"),Pos.Z);
   Walk(IE_Released);Yaw=-42;Pitch=-14;CheckStage++;
  }else if(CheckStage==9 && Travel.Size()<1){
   FScreenshotRequest::RequestScreenshot(TEXT("MillGallery.png"),true,false);CheckStage++;
  }else if(CheckStage==10){
   Yaw=0;Walk(IE_Pressed);CheckStage++;
  }else if(CheckStage==11 && Pos.X>94500){
   Walk(IE_Released);
   UE_LOG(LogTemp,Display,TEXT("Mill downstairs height=%.1f"),Pos.Z);
   SetActorLocation({91400,-118990,0});Yaw=39;Pitch=-6;Travel=FVector::ZeroVector;CheckStage++;
  }else if(CheckStage==12){
   FScreenshotRequest::RequestScreenshot(TEXT("MillWorkshop.png"),true,false);CheckStage++;
  }else if(CheckStage==13 && !FScreenshotRequest::IsScreenshotRequested()){
   SetActorLocation({41600,3800,Terrain(41600,3800)});Yaw=81;Pitch=5;CheckStage++;
  }else if(CheckStage>=14 && CheckStage<134){
   CheckStage++;
  }else if(CheckStage==134){
   FScreenshotRequest::RequestScreenshot(TEXT("TimberHouses.png"),true,false);CheckStage++;
  }else if(CheckStage==135 && !FScreenshotRequest::IsScreenshotRequested()){
   CastChecked<APlayerController>(GetController())->ConsoleCommand(TEXT("quit"));CheckStage++;
  }
  if(Game.Time>55){UE_LOG(LogTemp,Error,TEXT("Mill blocked %s"),*Pos.ToString());FPlatformMisc::RequestExit(false);}
  return;
 }
 if(HudCheck && FParse::Param(FCommandLine::Get(),TEXT("M37Perf"))){
  static double Start=0,Last=0;
  static TArray<double> Frames;
  const double Now=FPlatformTime::Seconds();
  if(!Start){
   if(CheckStage==0){SetActorLocation({0,-780,0});Yaw=90;Pitch=0;}
   else if(CheckStage==1){SetActorLocation({-16500,0,5});Yaw=-90;Pitch=-6;}
   else if(CheckStage==2){SetActorLocation({-43000,24500,9200});Yaw=182;Pitch=-7;}
   else {FPlatformMisc::RequestExit(false);return;}
   Start=Now;Frames.Reset();
  }
  if(Last>=Start+4)Frames.Add((Now-Last)*1000);
  Last=Now;
  if(Now>=Start+11 && Frames.Num()){
   Frames.Sort();
   double Sum=0;int Slow=0;
   for(double Ms:Frames){Sum+=Ms;Slow+=Ms>1000./60;}
   UE_LOG(LogTemp,Display,TEXT("M37 PERF scene=%d frames=%d fps=%.2f p99ms=%.2f slow=%d"),CheckStage,Frames.Num(),Frames.Num()*1000./Sum,Frames[(Frames.Num()-1)*99/100],Slow);
   CheckStage++;Start=0;
  }
  return;
 }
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
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::SpaceBar,IE_Pressed,FPlatformTime::Cycles64()));
   CheckStage++;
  }else if(CheckStage==20&&Game.Time>15.04f){
   UE_LOG(LogTemp,Display,TEXT("M37 jump Z=%.1f"),GetActorLocation().Z);
   ensureAlways(GetActorLocation().Z>50);
   Snap(TEXT("Jump.png"));
  }else if(CheckStage==21&&Game.Time>15.65f){
   CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::SpaceBar,IE_Released,FPlatformTime::Cycles64()));
   UE_LOG(LogTemp,Display,TEXT("M37 landed Z=%.1f"),GetActorLocation().Z);
   ensureAlways(!JumpMotion.Airborne&&GetActorLocation().Z==0);
   Game.Hp=100;Game.Virus=0;Game.Heat=99;
   SetActorLocation({-10100,0,0});Yaw=180;Pitch=0;CheckStage++;
  }else if(CheckStage==22&&Game.Time>20){
   Snap(TEXT("Bridge.png"));
  }else if(CheckStage==23&&Game.Time>21){
   SetActorLocation({-16500,0,5});Yaw=-90;Pitch=-6;CheckStage++;
  }else if(CheckStage==24&&Game.Time>24){
   Snap(TEXT("River.png"));
  }else if(CheckStage==25&&Game.Time>25){
   SetActorLocation({-43000,24500,9200});Yaw=182;Pitch=-7;CheckStage++;
  }else if(CheckStage==26&&Game.Time>31){
   Snap(TEXT("TimberValley.png"));
  }else if(CheckStage==27&&Game.Time>32){
   for(int X:{-70000,-60000,-50000,-43000}){
    FHitResult H;
    if(GetWorld()->LineTraceSingleByChannel(H,FVector(X,24500,50000),FVector(X,24500,-3000),ECC_WorldStatic)){
     UE_LOG(LogTemp,Display,TEXT("M37 probe X=%d height=%.1f expected=%.1f actor=%s"),X,H.Location.Z,Terrain(X,24500),*GetNameSafe(H.GetActor()));
    }else UE_LOG(LogTemp,Warning,TEXT("M37 missing terrain X=%d"),X);
   }
   SetActorLocation({-60400,24500,Terrain(-60400,24500)+380.});Yaw=-34;Pitch=-6;CheckStage++;
  }else if(CheckStage==28&&Game.Time>36){
   Snap(TEXT("RidgeTrail.png"));
  }else if(CheckStage==29&&Game.Time>37){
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
  for(int I=0;I<FMath::Min(16,CabinBases.Num());I++)for(int S:{-1,1}){
   FVector A=CabinBases[I],B=A+FVector(S*860,0,0);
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
  ensureAlways(Doors.Num()>=76&&Closed==Doors.Num()&&Entered==8&&Passed==32);
  int Furnished=0;
  for(const FVector& C:CabinBases){
   // Walk down the centre, then probe solid furniture at waist level.
   const auto Path=[&](FVector Start,FVector End){return Clear(C+Start,C+End,36);};
   if(Path({-420,0,72},{420,0,72}) &&
      !Path({-205,365,72},{-205,625,72}) &&
      !Path({610,210,72},{610,430,72}) &&
      !Path({230,-290,52},{230,-565,52}))Furnished++;
  }
  UE_LOG(LogTemp,Display,TEXT("M37 furnished rooms: %d/%d"),Furnished,CabinBases.Num());
  ensureAlways(Furnished==CabinBases.Num());
  ensureAlways(Clear({4900,0,0},{11950,0,0},36)&&!Clear({199900,0,0},{200001,0,0},36));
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
