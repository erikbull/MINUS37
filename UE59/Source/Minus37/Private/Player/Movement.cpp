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
bool AFrostPawn::Clear(FVector A,FVector B,float Pad)const{
 if(Leader.IsValid())return Leader->Clear(A,B,Pad);
 if(PassArm&&FMath::Abs(B.X+32800)<FMath::Abs(A.X-B.X)+100+Pad){
  const FTransform& T=PassArm->GetComponentTransform();
  const FVector P=T.InverseTransformPosition(A),Q=T.InverseTransformPosition(B);
  if(FMath::LineBoxIntersection(FBox(FVector(-6,0,-8),FVector(6,346,8)).ExpandBy(Pad),P,Q,Q-P))return false;
 }
 for(const auto& Gate:MillGates){
  const FVector P=Gate.Center+FVector(Gate.Slide,0,223);
  const FVector Half(180,12,223);
  if(FMath::LineBoxIntersection(FBox(P-Half,P+Half).ExpandBy(Pad),A,B,B-A))return false;
 }
 if(FMath::Max(FMath::Abs(B.X),FMath::Abs(B.Y))>199950)return false;
 for(const auto& Door:Doors){
  if(FMath::Min(A.X,B.X)>Door.Center.X+220+Pad||FMath::Max(A.X,B.X)<Door.Center.X-220-Pad||
     FMath::Min(A.Y,B.Y)>Door.Center.Y+220+Pad||FMath::Max(A.Y,B.Y)<Door.Center.Y-220-Pad)continue;
  const auto& T=Door.Pivot->GetComponentTransform();
  FVector Start=T.InverseTransformPosition(A),End=T.InverseTransformPosition(B);
  if(FMath::LineBoxIntersection(FBox(FVector(-6,0,-1),FVector(6,Door.Width,Door.Height)).ExpandBy(Pad),Start,End,End-Start))return false;
 }
 for(const FBox& Box:Blocks)if(FMath::LineBoxIntersection(Box.ExpandBy(Pad),A,B,B-A))return false;
 for(int X=FMath::FloorToInt((FMath::Min(A.X,B.X)-Pad-20)/2000);X<=FMath::FloorToInt((FMath::Max(A.X,B.X)+Pad+20)/2000);X++)
  for(int Y=FMath::FloorToInt((FMath::Min(A.Y,B.Y)-Pad-20)/2000);Y<=FMath::FloorToInt((FMath::Max(A.Y,B.Y)+Pad+20)/2000);Y++)
   if(const auto* Cell=PineCells.Find(FIntPoint(X,Y)))
    for(const auto& Trunk:*Cell)if(FMath::LineBoxIntersection(Trunk.ExpandBy(Pad),A,B,B-A))return false;
 return true;
}
void AFrostPawn::Tick(float D){
 Super::Tick(D);if(AtTitle){if(StartRequested)EnterDistrict();return;}auto* PC=Cast<APlayerController>(GetController());if(Coop && CoopTick(D,PC))return;
 if(Coop && !Gun)return;
 if(!PC)return;
 if(!InputReady&&PC->PlayerInput){PC->SetInputMode(FInputModeGameOnly());InputReady=true;}
 D=FMath::Min(D,.08f);
 if(HasAuthority())InputStep(D,PC);
 if(!Coop && (Menu||Game.Hp<=0))return;
 bool Hot=false;Hit-=D;NoticeTime-=D;
 if(CheckRun)VerifyWorld();
 const FVector Origin=GetActorLocation();
 // Deterministic local snow field, wrapping with the player.
 auto* Climate=GetWorld()->GetGameState<AValleyWeather>();
 const auto Sky=Climate?Climate->Sample():FValleySky{};
 OutdoorTemp=Sky.Temp;
 const double Dusk=1.-FMath::SmoothStep(4500.,13000.,FVector::Dist2D(Origin,FVector(-30000,0,0)));
 ValleyFog->SetFogDensity(FMath::Lerp(double(Sky.Fog),.205,Dusk));
 Sun->SetLightColor(FLinearColor(1-.63*Dusk,1-.37*Dusk,1));
 ValleyFog->SetVolumetricFogEmissive(FLinearColor(.000055f,.000091f,.00016f)*float(Dusk));
 ValleyFog->SetVolumetricFogExtinctionScale(.23f+.45f*float(Dusk));
 for(int I=0;I<int(820*Sky.Snow);I++){
  auto Wrap=[](double X){return X-1800.*std::floor(X/1800.);};
  double X=Wrap(I*941.+Game.Time*Sky.Wind-Origin.X)-900.;
  double Y=Wrap(I*367.+Game.Time*12.-Origin.Y)-900.;
  double Z=Wrap(I*489.-Game.Time*(210.+I%70))*.38;
  const FVector Flake=Origin+FVector(X,Y,Z);
  if(!Indoors(Flake)&&Flake.Z>Terrain(Flake.X,Flake.Y))DrawDebugPoint(GetWorld(),Flake,1.6f,FColor(217,235,255),false,0.f);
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
 if(HasAuthority() && Game.Hp>0)Game.Step(D,Hot);
 if(Game.Ammo<Shells)Sound(920,.12f);
 if(Before>0&&!Game.Reload)Sound(460,.15f);
 if(HasAuthority())UpdateEnemies(D);
Sun->SetIntensity((.32f+Game.Day()*3.5f)*Sky.Light*(1-.64*Dusk));
 // Keep virtual shadow pages reusable until the sun moves 0.05 degrees.
 const double Elevation=FMath::GridSnap(FMath::Lerp(-4.-double(Game.Day())*19,-14.,Dusk),.05);
 if(FMath::Abs(Sun->GetComponentRotation().Pitch-Elevation)>.001)
  Sun->SetWorldRotation({Elevation,-51+36*Dusk,0});
 float Kick=FMath::Max(0.f,(Game.Delay-(Game.ScopedGun?.87f:0.f))/.28f);
 auto& PP=Eye->PostProcessSettings;
 PP.bOverride_VignetteIntensity=PP.bOverride_FilmGrainIntensity=PP.bOverride_SceneFringeIntensity=PP.bOverride_ColorSaturation=PP.bOverride_MotionBlurAmount=true;
 PP.bOverride_ColorContrast=true;PP.ColorContrast=FVector4(1,1,1,1.035);
 PP.bOverride_ColorGain=true;PP.ColorGain=FVector4(1.04-.105*Dusk,1.025-.025*Dusk,.99+.11*Dusk,1.04);
 const float TapeStrength=FMath::Clamp(VHS,0.f,1.f);
 PP.VignetteIntensity=.09f+.035f*TapeStrength;
 PP.FilmGrainIntensity=.018f*TapeStrength;
 PP.SceneFringeIntensity=0;
 PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.24f;
 PP.ColorSaturation=FVector4(1,1,1,.80-.015*TapeStrength);PP.MotionBlurAmount=0;
 bool Aim=PC->IsInputKeyDown(EKeys::RightMouseButton)&&!Game.Open&&!Game.Bag&&!MovingItem&&Smoking<=0&&Game.Reload<=0;
 Sight=FMath::FInterpTo(Sight,Aim?1.f:0.f,D,12.f);
 WatchBlend=FMath::FInterpConstantTo(WatchBlend,Inspect?1.f:0.f,D,Inspect?2.45f:4.f);
 Bend=FMath::FInterpTo(Bend,Game.Open?1.f:0.f,D,10.f);
 Eye->SetFieldOfView(FMath::Lerp(84.f,Game.ScopedGun?23.f:57.f,Sight));
 LongGun->SetRelativeLocation({50.-Kick*8,14.*(1-Sight),-16.+2*Sight});
 double Idle=(1-Sight)*(1-Bend);
 double Bob=Idle*(.18*FMath::Sin(Game.Time*1.83)+Stride*.38*FMath::Sin(Gait*2));
 double Drift=Idle*(.14*FMath::Cos(Game.Time*1.53)+Stride*.54*FMath::Cos(Gait));
 ShotAge+=D;
 bool Loading=Game.Shotgun()&&Game.Reload>0;
 double Elapsed=.7+.46*Game.FillCount-Game.Reload;
 double T=ShotAge+.045;
 if(Loading){
  if(Elapsed<.35)T=Elapsed*2.7;
  else if(Game.Reload>.35)T=.945+(Elapsed-.35)*1.12/(.46*Game.FillCount);
  else T=2.065+(.35-Game.Reload)*4.57;
 }
 double Frame=FMath::Clamp(T*30.,0.,109.99);
 int J=int(Frame);
 auto& Clip=Motion[Loading?2:Sight>.5?1:0];
 auto Sample=[&](int K){return FMath::Lerp(double(Clip[J][K]),double(Clip[J+1][K]),Frame-J);};
 double Raise=Loading?Bend:0.;
 // Rest the shotgun below the sightline on arrival. Input overrides the pose.
 const double Arrival=Game.Shotgun()&&!Loading&&!Game.Open&&!Aim&&Game.Delay<=0?
  (1.-FMath::SmoothStep(6.5,7.5,double(Game.Time)))*
  (1.-FMath::SmoothStep(5.,125.,FVector::Dist2D(Origin,FVector(-30000,0,0)))):0.;
 Gun->SetRelativeLocation({37.-4*Sight+Sample(0),13.*(1-Sight)+Drift+Sample(1)-4*Raise,-10.+6.65*Sight+Bob+Sample(2)+4*Raise});
 Gun->SetRelativeRotation({Sample(3)-Idle*2+Bob+6*Raise,Sample(4)-Idle*10+Drift-17*Raise,Sample(5)-Idle*4-12*Raise});
 if(Arrival>0){
  Gun->AddLocalOffset({0,0,-27*Arrival});
  Gun->AddLocalRotation(FRotator(-25*Arrival,0,0));
 }
 Barrels->SetRelativeRotation({Sample(6),0,0});
 Flare->SetRelativeLocation({27.,(ShotSide*2-1)*1.78,3.33});
 Animate(D,Aim,Kick);
 if(Coat->IsVisible()!=Game.Bag){
  Dressing->SetVisibility(Game.Bag,true);
  for(auto* Item:{Gun,LongGun,Sidearm,Glove,Sleeve})Item->SetHiddenInGame(Game.Bag,true);
 }
 if(Game.Bag)Coat->SetRelativeRotation({0,ViewAngle,0});
 Flare->SetVisibility(Game.Shotgun()&&ShotAge<.065f,true);
 for(int I=0;I<2;I++)Cases[I]->SetVisibility(Game.Shotgun()&&Game.Open&&Game.Barrel[I]==1,true);
}
