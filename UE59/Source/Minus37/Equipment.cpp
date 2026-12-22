#include "Frost.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"

bool AFrostPawn::UseDoor(bool Tap){
 FVector P=GetActorLocation();
 if(DistrictOwner().PassArm&&FMath::Abs(P.X+32800)<230&&FMath::Abs(P.Y)<245){
  Hint=DistrictOwner().PassOpen?TEXT("E   Опустить шлагбаум"):TEXT("E   Поднять шлагбаум");
  if(Tap){DistrictOwner().PassOpen=!DistrictOwner().PassOpen;if(Coop && DistrictOwner().PassOpen)DistrictOwner().Session.Flags.AddUnique(TEXT("CheckpointOpened"));Sound(120,.6f);Noise(900);}
  return true;
 }
 for(auto& Gate:DistrictOwner().MillGates){
  const FVector Offset=Gate.Center-P;
  if(FMath::Abs(Offset.X)>180 || FMath::Abs(Offset.Y)>220)continue;
  Hint=Gate.Open?TEXT("E   Закрыть ворота"):TEXT("E   Открыть ворота");
  if(Tap){
   Gate.Open=!Gate.Open;
   Sound(95,.65f);
   Noise(1800);
  }
  return true;
 }
 for(auto& Door:DistrictOwner().Doors){
  FVector Offset=Door.Center-P;
  if(Offset.Size2D()>210||FMath::Abs(Offset.Y)>118)continue;
  if(Offset.Size2D()>75&&FVector::DotProduct(GetActorForwardVector(),Offset.GetSafeNormal())<.35)continue;
  Hint=Door.Open?TEXT("E   Закрыть дверь"):TEXT("E   Открыть дверь");
  if(Tap){
   Door.Open=!Door.Open;
   if(Coop && Door.Open)DistrictOwner().Session.Flags.AddUnique(TEXT("FirstDoorOpened"));
   Sound(155,.32f);Noise(900);
  }
  return true;
 }
 return false;
}
void AFrostPawn::DoorStep(float D){
 if(PassArm){
  const FVector Pos=GetActorLocation();
  if(PassOpen||FMath::Abs(Pos.X+32800)>66||FMath::Abs(Pos.Y)>200)
   PassLift=FMath::FInterpConstantTo(PassLift,PassOpen?1.f:0.f,D,.68f);
  PassArm->SetRelativeRotation({0,0,-85.*FMath::SmoothStep(0.f,1.f,PassLift)});
 }
 for(auto& Gate:MillGates){
  const float Next=FMath::FInterpConstantTo(Gate.Slide,Gate.Open?380.f:0.f,D,215.f);
  if(Next==Gate.Slide)continue;
  auto Occupied=[&](FVector P){
   FVector Offset=P-Gate.Center;
   return FMath::Abs(Offset.Y)<48 && FMath::Abs(Offset.X-Next)<218;
  };
  if(Occupied(GetActorLocation()) || Enemies.ContainsByPredicate([&](const auto& Mob){
   return Mob.Health>0 && Occupied(Mob.Root->GetComponentLocation());
  }))continue;
  Gate.Slide=Next;
  Gate.Panel->SetWorldLocation(Gate.Center+FVector(Next,0,0));
 }
 for(auto& Door:Doors){
  float Next=FMath::FInterpConstantTo(Door.Fraction,Door.Open?1.f:0.f,D,1.9f);
  if(Next==Door.Fraction)continue;
  FRotator Rotation(0,Door.Side*90*Next,0);
  auto Blocked=[&](FVector P){
   FVector V=Rotation.UnrotateVector(P-Door.Pivot->GetComponentLocation());
     return FMath::Abs(V.X)<43&&V.Y>-38&&V.Y<Door.Width+38;
  };
  if(Blocked(GetActorLocation()))continue;
  bool Occupied=false;
  for(auto& E:Enemies)if(E.Health>0&&Blocked(E.Root->GetComponentLocation())){Occupied=true;break;}
  if(Occupied)continue;
  Door.Fraction=Next;
  Door.Pivot->SetRelativeRotation(Rotation);
 }
}

void AFrostPawn::Equipment(){
 auto* Fill=NewObject<UPointLightComponent>(this);Fill->SetMobility(EComponentMobility::Movable);
 Fill->SetupAttachment(Eye);Fill->SetRelativeLocation({9,-26,24});
 Fill->SetLightColor(FLinearColor(.71f,.82f,1));Fill->SetAttenuationRadius(155);
 Fill->SetIntensity(115);Fill->SetCastShadows(false);Fill->RegisterComponent();
 Sidearm=Node(Eye,{38,11,-11});
 Slide=Node(Sidearm,{0,0,0});
 Piece(Sidearm,{-3,0,-6},{6,3.8,13},0x302a27)->SetRelativeRotation({-15,0,0});
 Piece(Sidearm,{3,0,-1},{19,3.7,3},0x333b43);
 Loft(Slide,{{-7,0,1,1.5,1.32},{-6.7,0,1,1.8,1.71},{-2,0,1,1.8,1.73},{9.5,0,1,1.8,1.73},{12.7,0,1,1.71,1.52},{13,0,1,1.5,1.4}},0x687785,TEXT("Parker"),.31,.29f);
 Piece(Slide,{3.4,0,2.71},{5,2,.13},0x242b2e);
 Piece(Slide,{3.7,0,2.79},{4.25,1.75,.11},0x9c9b8c);
 Piece(Slide,{-7.06,0,1.25},{.28,2.1,1.97},0x262a2e);
 Piece(Slide,{-7.23,0,1.25},{.18,.66,.66},0xb19565,1);
 Piece(Slide,{12,0,3.2},{1,.5,.9},0xdbac71);
 Piece(Slide,{13,0,1},{2,2,2},0x141519,2)->SetRelativeRotation({90,0,0});
 for(int S:{-1,1}){
  Piece(Slide,{-6,S*1.,3.2},{1,.65,1},0x17181a);
  Piece(Slide,{-6.56,S*1.,3.2},FVector(.29),0xebe4bd,1);
  for(int I=0;I<6;I++)Piece(Slide,{-5.+I*.65,S*1.77,1},{.26,.14,2.5},0x212730)->SetRelativeRotation({-12,0,0});
  Piece(Sidearm,{-4,S*1.91,-7},{5,.5,9},0x533d32,1);
 }
 Mag=Piece(Sidearm,{-5,0,-9},{5,3.4,10},0x161b22);
 Mag->SetRelativeRotation({-15,0,0});
 Piece(Sidearm,{3,0,-5},{7,.75,.7},0x383c3e);
 Piece(Sidearm,{6,0,-3.6},{.7,.75,3},0x383c3e);
 Loft(Sidearm,{{-24,4,-21,6.6,7},{-18,3,-17,6.9,6.4},{-15,2,-14,5,4.7},{-14,2,-13,5.6,4.9},{-12,1,-12,4.7,4.7}},0x443f3c,TEXT("Hide"));
 Loft(Sidearm,{{-15,2,-13,4.8,4.9},{-12,1,-10,5.6,4.6},{-9,1,-8,4.7,5.2},{-5,1,-7,4.3,5.3},{-3,1,-7,3.6,4.7}},0x403b37,TEXT("Hide"));
 for(int I=0;I<3;I++)Loft(Sidearm,{{-5,2,-6.5-I*2,1.7,1.22},{-1,2,-6.5-I*2,1.5,1.1},{1,0,-6.5-I*2,1.42,1.15},{2,-2,-6.5-I*2,.87,.94}},0x393634,TEXT("Hide"));
 Sidearm->SetVisibility(false,true);
 Handset();
 SmokeStick=Node(Glove,{6,5.5,5.8});
 Piece(SmokeStick,{-3,1.15,-.7},{5.4,2.4,2.6},0x513b33,1)->SetRelativeRotation({-17,8,0});
 SmokeStick->SetRelativeRotation({8,54,0});
 Piece(SmokeStick,{0,0,0},{1,1,10},0xf6e8d1,2)->SetRelativeRotation({90,0,0});
 Piece(SmokeStick,{-4,0,0},{1.04,1.04,2.2},0xb57c40,2)->SetRelativeRotation({90,0,0});
 Piece(SmokeStick,{5,0,0},{1.1,1.1,1.4},0xff6123,1);
 auto* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);
 L->SetupAttachment(SmokeStick);L->SetRelativeLocation({5,0,1});
 L->SetLightColor(FLinearColor(1,.18f,.035f));L->SetAttenuationRadius(24);L->SetIntensity(12);
 L->SetCastShadows(false);L->RegisterComponent();Spark=L;
 SmokeStick->SetVisibility(false,true);
}
void AFrostPawn::Animate(float D,bool Aim,float Kick){
 if(Gun->IsVisible()!=Game.Shotgun())Gun->SetVisibility(Game.Shotgun(),true);
 if(Sidearm->IsVisible()!=Game.Pistol)Sidearm->SetVisibility(Game.Pistol,true);
 if(LongGun->IsVisible()!=Game.ScopedGun)LongGun->SetVisibility(Game.ScopedGun,true);
 for(int I=0;I<2;I++)Hammers[I]->SetRelativeRotation({FMath::FInterpTo(Hammers[I]->GetRelativeRotation().Pitch,Game.Cocked[I]?14.:-10.,D,23.),0,0});
 auto Ease=[](double V){V=FMath::Clamp(V,0.,1.);return V*V*(3-2*V);};
 float Swap=Game.Pistol?FMath::Sin(PI*Game.Reload/1.25f):0.f;
 double Bolt=Game.ScopedGun?FMath::Sin(PI*Game.Reload/1.15f):0.;
 LongGun->SetRelativeRotation({-12*Bolt,0,-29*Bolt});
 Slide->SetRelativeLocation({Game.Magazine?Kick*-3.:-3.,0,0});
 Mag->SetRelativeLocation({-5.-Swap*4,0,-9.-Swap*18});
 Smoking=FMath::Max(0.f,Smoking-D);
 Pickup=FMath::Max(0.f,Pickup-D);
 const float Insert=Game.Insert;
 const int Chamber=Game.Chamber;
 double T=4.8-Smoking;
 double Lift=Ease(T/.9)*Ease((4.8-T)/1.1);
 double Inhale=Ease((T-.8)/.8)*Ease((3.1-T)/.85);
 double Reach=Ease((.72-Pickup)/.34)*Ease(Pickup/.38);
 double Read=Ease(WatchBlend);
 double Drop=Lift*24+Reach*12+Read*28;
 Gun->AddLocalOffset({0,0,-Drop});
 LongGun->AddLocalOffset({0,0,-Drop});
 Sidearm->SetRelativeLocation({39.-Kick*3,11.*(1-Sight),-10.+6.2*Sight-Drop+.27*Stride*FMath::Sin(Gait*2)});
 Sidearm->SetRelativeRotation({Kick*17,-9.*(1-Sight),-Swap*36-5*(1-Sight)});
 FVector Rest=Game.Pistol?FVector(32,10-11*Sight,-20+6*Sight):FVector(53,Aim?-3.:8.,-18);
 if(Game.Shotgun()){
   FVector Hold=Barrels->GetRelativeTransform().TransformPosition({9,-3.05,-4.05});
  Rest=Gun->GetRelativeTransform().TransformPosition(Hold);
 }
 FVector Hand=Rest;
 if(Game.Open){
  Hand={37.,-15.,-12.};
  if(Insert>0){
   auto Target=Eye->GetComponentTransform().InverseTransformPosition(Cases[Chamber]->GetComponentLocation());
   Hand=FMath::Lerp(Hand,Target-FVector(5.5,7.5,5),Ease((.38-Insert)/.18)*Ease(Insert/.14));
  }
 }else if(Game.Reload>0)Hand=FMath::Lerp(Rest,FVector(28,0,-23),Swap+Bolt);
 else if(Smoking>0)Hand=FMath::Lerp(Rest,FVector(35-Inhale*11,-14+Inhale*6,-10+Inhale*2+FMath::Sin(T*4)*.5),Lift);
 else if(MovingItem){
  Hand=FMath::Lerp(Rest,FVector(51,-4,-12),Reach);
  double Progress=Ease((.72-Pickup)/.44);
  FVector Target=Eye->GetComponentTransform().TransformPosition(Hand+FVector(9,0,6.-Ease((.34-Pickup)/.34)*26));
  MovingItem->SetWorldLocation(FMath::Lerp(PickupStart,Target,Progress));
  MovingItem->SetRelativeScale3D(PickupSize*(1-.56*Progress));
  if(!Pickup){MovingItem->SetVisibility(false,true);MovingItem=nullptr;}
 }
 Hand=FMath::Lerp(Hand,FVector(39,7,-7+.15*FMath::Sin(Game.Time*2)),Read);
 Glove->SetRelativeLocation(FMath::VInterpTo(Glove->GetRelativeLocation(),Hand,D,20));
 double Hold=Game.Open||MovingItem||Smoking>0||!Game.Shotgun()?0.:1.;
 double Support=Game.Pistol&&!MovingItem&&Smoking<=0?1.-Swap:0.;
 const FRotator GripPose(Lift*4+Reach*18+Hold*13,(Game.Open?24.:0.)+Lift*12+Swap*15+Hold*23+Support*53,Reach*36-Lift*4-Hold*25-Support*24);
 Glove->SetRelativeRotation(FMath::RInterpTo(Glove->GetRelativeRotation(),FMath::Lerp(GripPose,FRotator(-3,87,72),Read),D,20));
 Grip(D,Reach,Lift);
 Shell->SetRelativeLocation({8,0,4});Shell->SetRelativeRotation({90,0,0});
 if(Insert>.16f){
  auto* Case=Cases[Chamber];
  double Blend=Ease((.38-Insert)/.212);
  FQuat Axis=Case->GetComponentQuat();
  FVector Target=Case->GetComponentLocation()+Axis.GetForwardVector()*3.4;
  Shell->SetWorldLocationAndRotation(FMath::Lerp(Shell->GetComponentLocation(),Target,Blend),
    FQuat::Slerp(Shell->GetComponentQuat(),Axis*FRotator(90,0,0).Quaternion(),Blend));
 }
 Shell->SetVisibility(Insert>.16f,true);
 SmokeStick->SetVisibility(Smoking>0,true);
 Spark->SetVisibility(Inhale>.1);
}

void AFrostPawn::Splat(FVector Point,FVector Direction){
 FVector Center=Point+Direction*42;Center.Z=3.1;
 for(int I=0;I<10;I++){
  FVector V=FMath::VRand();V.Z=0;
  double Size=I<3?12.:FMath::FRandRange(1.f,5.f);
  FVector P=Center+V*(I<3?8.:FMath::FRandRange(12.f,65.f));
  auto* Patch=Piece(WorldRoot,P,{Size*2,Size,.32},I%2?0x5c1017:0x811527,1);
  Patch->SetRelativeRotation({0,V.Rotation().Yaw,0});Patch->SetCastShadow(false);
  FVector Velocity=(V+Direction)*190+FVector(0,0,FMath::FRandRange(20.f,210.f));
  Spray.Add({Point,Velocity,.32f});
 }
}
