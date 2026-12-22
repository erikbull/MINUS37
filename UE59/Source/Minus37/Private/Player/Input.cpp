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
void AFrostPawn::InputStep(float D,APlayerController* PC){
 auto Tap=[this,PC](FKey K){return Leader.IsValid()?RemoteKey(K,true):PC->WasInputKeyJustPressed(K);};
 if(Coop && Tap(EKeys::F5) && IsLocallyControlled()){
  if(FreeFlight||JumpMotion.Airborne)Notify(TEXT("Сначала приземлитесь"));
  else Notify(SaveSession()?TEXT("Мир сохранён"):TEXT("Ошибка сохранения"));
 }
 auto Down=[this,PC](FKey K){return Leader.IsValid()?RemoteKey(K,false):PC->IsInputKeyDown(K);};
 if(Tap(EKeys::F6))UseFrostline=!UseFrostline;
 if(Tap(EKeys::F8)){
  ShowFPS=!ShowFPS;
  GConfig->SetBool(TEXT("Minus37"),TEXT("FPS"),ShowFPS,GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);
 }
 if(Tap(EKeys::Escape)||Tap(EKeys::P)){
  Menu=!Menu;
  GConfig->SetFloat(TEXT("Minus37"),TEXT("HudScale"),HudScale,GGameUserSettingsIni);
  GConfig->SetBool(TEXT("Minus37"),TEXT("PinCritical"),PinCritical,GGameUserSettingsIni);
  GConfig->SetFloat(TEXT("Minus37"),TEXT("TapeMix"),VHS,GGameUserSettingsIni);
  GConfig->SetFloat(TEXT("Minus37"),TEXT("Volume"),Volume,GGameUserSettingsIni);
  GConfig->SetFloat(TEXT("Minus37"),TEXT("Mouse"),Sensitivity,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);
 }
 if(Menu){
  if(Tap(EKeys::H))PinCritical=!PinCritical;
  HudScale=FMath::Clamp(HudScale+D*(int(Down(EKeys::Equals))-int(Down(EKeys::Hyphen))),.8f,1.8f);
  VHS=FMath::Clamp(VHS+D*(int(Down(EKeys::PageUp))-int(Down(EKeys::PageDown))),0.f,1.f);
  Volume=FMath::Clamp(Volume+D*(int(Down(EKeys::Right))-int(Down(EKeys::Left))),0.f,1.f);
  Sensitivity=FMath::Clamp(Sensitivity+D*(int(Down(EKeys::Up))-int(Down(EKeys::Down))),.15f,2.f);return;
 }
 if(Game.Hp<=0){if(!Coop && Tap(EKeys::R))UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("M37Respawn"));return;}
 float DX=0,DY=0;if(!Leader.IsValid())PC->GetInputMouseDelta(DX,DY);
 if(Game.Bag){
  ViewAngle=FMath::UnwindDegrees(ViewAngle+DX*.55f);
  DX=DY=0;
 }
 const float Scale=.145f*Sensitivity*FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView*.5f)) / .9004f;
 Yaw=FMath::UnwindDegrees(Yaw+DX*Scale);Pitch=FMath::Clamp(Pitch+DY*Scale,-81.f,81.f);
 SetActorRotation(FRotator(0,Yaw,0));Eye->SetRelativeRotation(FRotator(Pitch,0,Game.Urge*(Game.Withdrawal?.014:.004)*FMath::Sin(Game.Time*6)));
 FVector P=GetActorLocation();
 FVector Move=GetActorForwardVector()*(int(Down(EKeys::W))-int(Down(EKeys::S)))+GetActorRightVector()*(int(Down(EKeys::D))-int(Down(EKeys::A)));
 const bool Descend=Down(EKeys::LeftControl)||Down(EKeys::RightControl);
 Low=!FreeFlight&&Descend;
 Eye->SetRelativeLocation({0,0,FMath::FInterpTo(Eye->GetRelativeLocation().Z,Low?105.:170.,D,10.)});
 bool Sprint=!Low&&Down(EKeys::LeftShift)&&!Down(EKeys::RightMouseButton)&&Down(EKeys::W);
 if(Game.Bag)Move=FVector::ZeroVector;
 const FVector Desired=Move.GetSafeNormal()*Game.Speed(Low,Sprint)*(1-.4*Sight);
 auto WalkSurface=[this](FVector Point,double Feet){
  for(int I=0;I<UE_ARRAY_COUNT(TimberLots::Centers);I++){
   const auto& Lot=TimberLots::Centers[I];
   if(!TimberLots::Upstairs(I) || FMath::Abs(Point.X-Lot.X)>690 || FMath::Abs(Point.Y-Lot.Y)>690)continue;
   const float Base=DistrictOwner().Terrain(Lot.X,Lot.Y);
   if(FMath::Abs(Point.Y-Lot.Y-200)<85){
    const double Step=FMath::Clamp((Point.X-Lot.X+300)*.5,0.,300.);
    if(Feet>=Base+Step-30 && (Step>0 || Feet<Base+150))return float(Base+Step);
   }
   if(Feet>Base+220)return Base+300;
  }
  const double Run=3360.-FMath::Abs(Point.X-91000.);
  if(Run>0 && FMath::Abs(FMath::Abs(Point.Y+119000.)-2450.)<80){
   const double Deck=FMath::Min(256.,Run*256./480.);
   if(Feet+32>=Deck)return float(Deck);
  }
  for(const FVector& Base:DistrictOwner().CabinBases){
   const double Edge=FMath::Max(FMath::Abs(Point.X-Base.X),FMath::Abs(Point.Y-Base.Y));
   if(Edge<690)return float(Base.Z);
   if(Edge<850)return float(FMath::Lerp(Base.Z,double(DistrictOwner().Terrain(Point.X,Point.Y)),(Edge-690)/160.));
  }
  return DistrictOwner().Terrain(Point.X,Point.Y);
 };
 if(!Game.Bag&&Tap(EKeys::J)){
  if(FreeFlight){
   FVector Ground(P.X,P.Y,WalkSurface(P,P.Z));
   bool Safe=Crossing(P.X,P.Y);
   for(int Height:{0,72,144}){
    FVector At=Ground+FVector(0,0,Height);
    Safe&=Clear(At,At+FVector(0,0,1),36);
   }
   if(Safe){P=Ground;FreeFlight=false;Notify(TEXT("Полёт выключен"));}
   else Notify(TEXT("Нет места для посадки"));
  }else{
   FreeFlight=true;Low=false;Notify(TEXT("Полёт  •  J — посадка"));
  }
  Travel=FVector::ZeroVector;JumpMotion={};Stride=0;
 }
 if(FreeFlight){
  if(!Game.Bag){
   FVector Fly=FRotator(Pitch,Yaw,0).Vector()*(int(Down(EKeys::W))-int(Down(EKeys::S)))+
    GetActorRightVector()*(int(Down(EKeys::D))-int(Down(EKeys::A)))+
    FVector::UpVector*(int(Down(EKeys::SpaceBar))-int(Descend));
   P+=Fly.GetSafeNormal()*D*((Down(EKeys::LeftShift)||Down(EKeys::RightShift))?8500.:1600.);
   P.X=FMath::Clamp(P.X,-199900.,199900.);P.Y=FMath::Clamp(P.Y,-199900.,199900.);
   P.Z=FMath::Clamp(P.Z,double(Terrain(P.X,P.Y)),80000.);
   SetActorLocation(P);
  }
  Hint.Empty();Inspect=false;return;
 }
 if(!Game.Bag&&!Low&&Tap(EKeys::SpaceBar))JumpMotion.Launch();
 const bool InFlight=JumpMotion.Airborne;
 const float GroundZ=WalkSurface(P,P.Z);
 P.Z=FMath::Max(P.Z,double(GroundZ));
 if(InFlight){
  // Keep the standing clearance even when crouch is pressed mid-flight.
  float Limit=1000;
  for(const FBox& Box:DistrictOwner().Blocks){
   if(Box.Min.Z>=GroundZ+180&&P.X>=Box.Min.X-36&&P.X<=Box.Max.X+36&&
      P.Y>=Box.Min.Y-36&&P.Y<=Box.Max.Y+36)
    Limit=FMath::Min(Limit,float(Box.Min.Z-181));
  }
  P.Z=GroundZ+JumpMotion.Step(P.Z-GroundZ,D,Limit-GroundZ);
 }
 Travel=FMath::VInterpConstantTo(Travel,Desired,D,InFlight?850.:(Move.IsNearlyZero()?6800.:4900.));
 FVector Delta=Travel*D;
 FVector Start=P;
 for(int I=0;I<2;I++){
  FVector Q=P;Q[I]+=Delta[I];
  const FVector Head(0,0,144);
  const float Rise=WalkSurface(Q,P.Z)-WalkSurface(P,P.Z);
  Q.Z+=Rise;
  const FVector Waist(0,0,72);
  if(Delta[I]==0)continue;
  if(DistrictOwner().Crossing(Q.X,Q.Y)&&Rise<2+FMath::Abs(Delta[I])*.95 &&
     Clear(P,Q,36) && Clear(P+Waist,Q+Waist,36) &&
     ((Low&&!InFlight) || Clear(P+Head,Q+Head,36)))P=Q;else Travel[I]=0;
 }
 SetActorLocation(P);
 float Distance=float((P-Start).Size2D());
 Stride=FMath::FInterpTo(Stride,InFlight?0.f:FMath::Min(1.25f,float(Travel.Size2D()/570.)),D,12.f);
 if(!InFlight)Gait+=Distance*(Low?.018f:.0149f);
 if(InFlight&&!JumpMotion.Airborne){Noise(1450);Foot=Game.Time+.22f;}
 else if(!InFlight&&Distance>.001&&Game.Time>=Foot){Foot=Game.Time+(Sprint?.31f:.51f);Noise(Winter::StepNoise(Low,Sprint));}
 if(Smoking>0||MovingItem||Game.Reload>0){Inspect=false;Hint.Empty();return;}
 if(!Game.Bag&&Tap(EKeys::T))CheckUntil=Game.Time+2.6f;
 Inspect=!Game.Bag&&(Down(EKeys::T)||Game.Time<CheckUntil);
 if(Inspect&&(Tap(EKeys::R)||Tap(EKeys::Tab)||Tap(EKeys::E)||Tap(EKeys::C)||Down(EKeys::RightMouseButton)||Tap(EKeys::LeftMouseButton))){
  Inspect=false;CheckUntil=-1;
 }
 if(Inspect){Hint.Empty();return;}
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
 if(Coop && RescueAction(Tap(EKeys::E)))return;
 FFrostItem* Pick=nullptr;FFrostItem* Fire=nullptr;double Best=260;Hint.Empty();
 static const TCHAR* Names[]={TEXT("Дрова"),TEXT("Зажигалка"),TEXT("Патроны"),TEXT("Вакцина"),TEXT("Консервы"),TEXT("Сигареты"),TEXT("Огонь"),TEXT("Винтовка"),TEXT("Винтовочный патрон"),TEXT("Набор"),TEXT("Сыворотка"),TEXT("Магазин пистолета")};
 for(auto& Item:DistrictOwner().Items){
  if(Item.Kind<0)continue;
  double Dist=FVector::Dist2D(P,Item.Root->GetComponentLocation());
  const double ReachHeight=Item.Root->GetComponentLocation().Z-P.Z;
  if(Dist>=260||ReachHeight< -45||ReachHeight>210||!Clear(P+FVector(0,0,110),Item.Root->GetComponentLocation()+FVector(0,0,15)))continue;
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
   if(Leader.IsValid()){Pick->Root->SetVisibility(false,true);Pick->Kind=-1;return;}
   Pickup=.72f;MovingItem=Pick->Root;PickupStart=MovingItem->GetComponentLocation();
   PickupSize=MovingItem->GetRelativeScale3D();Pick->Kind=-1;Sound(520,.16f);
  }
 }
 if(Fire)Hint+=FString::Printf(TEXT("    G   +40 с    Осталось %.0f с"),Fire->Fuel);
 if(Tap(EKeys::G)&&Game.Lighters>0){
  if(Fire&&Game.Wood){Game.Wood--;Fire->Fuel+=40;}
  else if(!Fire&&!JumpMotion.Airborne&&Game.Wood>=3&&Clear(P,P+GetActorForwardVector()*160,45)){Game.Wood-=3;DistrictOwner().FirePit(P+GetActorForwardVector()*160,false);}
 }
}
void AFrostPawn::ApplyPreferences(float Master, float Mouse, float Tape)
{
    Volume = Master;
    Sensitivity = Mouse;
    VHS = Tape;
    GConfig->SetFloat(TEXT("Minus37"), TEXT("TapeMix"), VHS, GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("Minus37"), TEXT("Volume"), Volume, GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("Minus37"), TEXT("Mouse"), Sensitivity, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
}
