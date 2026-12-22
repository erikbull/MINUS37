#include "Frost.h"
#include "Private/World/Furniture.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace {
struct FBoards {
 TArray<FVector> P,N;
 TArray<FVector2D> UV;
 TArray<int32> Indices;
 TArray<FProcMeshTangent> T;
 void Limb(FVector A,FVector B,double Radius,double Tip){
  FVector Axis=(B-A).GetSafeNormal(),U,V;
  Axis.FindBestAxisVectors(U,V);
  for(int I=0;I<=6;I++){
   double Angle=I*UE_DOUBLE_PI/3;
   FVector Normal=U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
   int J=P.Num();
   P.Add(A+Radius*Normal);P.Add(B+Tip*Normal);
   N.Add(Normal);N.Add(Normal);
   UV.Emplace(0,I/6.);UV.Emplace(1,I/6.);
   T.Emplace(Axis,false);T.Emplace(Axis,false);
   if(I)Indices.Append({J-2,J-1,J,J,J-1,J+1});
  }
 }
 void Boughs(FVector Top,double Width,double Height,FRandomStream& R){
  int Base=P.Num();
  for(int I=0;I<16;I++){
   double A=I*UE_DOUBLE_PI/8;
   FVector Ray(FMath::Cos(A),FMath::Sin(A),0);
   double L=Width*R.FRandRange(.76,1.14)*(I%2?.64:1.);
   P.Add(Top+Ray*L-FVector(0,0,Height*R.FRandRange(.75,1.2)));
   N.Add((Ray+FVector(0,0,.7)).GetSafeNormal());
   UV.Emplace(.5+.5*Ray.X,.5+.5*Ray.Y);T.Emplace(1,0,0);
   Indices.Append({Base+16,Base+(I+1)%16,Base+I});
  }
  P.Add(Top);N.Add(FVector::UpVector);UV.Emplace(.5,.5);T.Emplace(1,0,0);
 }
 void Add(const float* F,bool Snow){
  FVector A(F[0],F[1],F[2]),B(F[8],F[9],F[10]),C(F[16],F[17],F[18]);
  double DU=F[14]-F[6],DV=F[15]-F[7],EU=F[22]-F[6],EV=F[23]-F[7];
  FVector Tangent=((B-A)*EV-(C-A)*DV).GetSafeNormal();
  if(DU*EV<DV*EU)Tangent*=-1;
  if(Tangent.IsNearlyZero())Tangent=FVector::ForwardVector;
  for(int I=0;I<3;I++,F+=8){
   FVector V(F[0],F[1],F[2]);
   if(Snow)V.Z+=4.+FMath::PerlinNoise2D(FVector2D(V.X,V.Y)*.01)*3;
   Indices.Add(P.Add(V));
   N.Emplace(F[3],F[4],F[5]);
   UV.Add(Snow?FVector2D(V.X,V.Y)/210.:FVector2D(F[6],F[7]));
   T.Emplace(Tangent,DU*EV<DV*EU);
  }
 }
 void Apply(UProceduralMeshComponent* M,int Index,UMaterialInterface* Material){
  M->CreateMeshSection(Index,P,Indices,N,UV,{},T,false);
  M->SetMaterial(Index,Material);
 }
};
}

void AFrostPawn::Outskirts(){
 FBoards Bark,Needles,Snow;
 FRandomStream Forest(888);
 // Irregular drooping boughs, built in the same three batches as the tree line.
 FRandomStream Spruce(7301);
 for(const FVector& Base:StreetTrees){
  double Height=Spruce.FRandRange(442,660);
  Bark.Limb(Base,Base+FVector(0,0,Height),13,1.5);
  for(int I=0;I<76;I++){
   double Level=I/76.,Angle=I*2.39996+Spruce.FRandRange(-.21,.21);
   FVector Dir(FMath::Cos(Angle),FMath::Sin(Angle),0);
   FVector Across(-Dir.Y,Dir.X,0);
   double Length=(137-119*Level)*Spruce.FRandRange(.76,1.21);
   FVector Root=Base+FVector(0,0,Height*(.235+Level*.765));
   FVector Limb=Dir*Length+FVector(0,0,Length*(Level*.45-.35));
   Bark.Limb(Root,Root+Limb,2.2,.42);
   for(int J=1;J<=5;J++){
    FVector B=Root+Limb*(J*.18);
    double L=(.39-.043*J)*Length+5.;
    double Side=J%2?1.:-1.;
    FVector Tip=B+Dir*L*.48+Across*(Side*L*.55)-FVector(0,0,L*.54);
    Needles.Limb(B,Tip,L*.43,1.);
    Needles.Limb(B,Tip-Across*(Side*L),L*.36,.8);
    if(Spruce.FRand()<.75){
     FVector Up(0,0,L*.3);
     Snow.Limb(B+Up,Tip+Up,L*.32,.7);
    }
   }
  }
 }
 // A staggered tree line beyond the playable area hides the map boundary.
 for(int S:{-1,1})for(int Axis=0;Axis<2;Axis++){
  int Span=Axis?9000:6000;
  for(int I=-Span;I<=Span;I+=145){
   double D=Forest.FRandRange(350,2040);
   FVector Base=Axis?FVector(3000+I,S*(6000+D),-125):FVector(3000+S*(9000+D),I,-125);
   double H=Forest.FRandRange(710,1780);
   Bark.Limb(Base,Base+FVector(0,0,H),H*.019,2);
   for(int Tier=0;Tier<11;Tier++){
    FVector Top=Base+FVector(0,0,H*(1.-Tier*.065));
    double W=H*(.047+Tier*.011);
    Needles.Boughs(Top,W,H*.17,Forest);
    if(Tier%2==0)Snow.Boughs(Top+FVector(0,0,6),W*.9,H*.124,Forest);
   }
  }
  for(int I=-Span;I<=Span;I+=1450){
   FVector At=Axis?FVector(3000+I,S*7260,-370):FVector(3000+S*10260,I,-370);
   auto* Bank=Piece(WorldRoot,At,{3440,3380,Forest.FRandRange(950,1770)},0xbfcbd6,1);
   Bank->SetMaterial(0,Finish(Bank,0xb7c7d7,TEXT("Snowpack"),.93f,8,7));
   Bank->SetCastShadow(false);
  }
 }
 for(int X:{7200,9600}){
  auto* Road=Piece(WorldRoot,{double(X),0,0},{12100,870,2},0xd8e3ee);
  Road->SetRelativeRotation({0,90,0});
  Road->SetMaterial(0,Finish(Road,0xc0cfdd,TEXT("Road"),.89f,15,1));
 }
 TArray<uint8> Bytes;
 auto* Timber=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Winter/Abandoned.Abandoned"));
 if(!ensure(Timber&&FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Runtime/abandoned.m37")))&&Bytes.Num()==12234*96))return;
 FBoards Boards,FrostLayer;
 for(int I=0;I<Bytes.Num();I+=96){
  float F[24];FMemory::Memcpy(F,Bytes.GetData()+I,96);
  Boards.Add(F,false);
  if(F[5]>.45&&F[2]>369&&F[10]>369&&F[18]>369)FrostLayer.Add(F,true);
 }
 FRandomStream Weather(3717);
 for(int Row=0;Row<3;Row++)for(int Lot=0;Lot<4;Lot++){
  if((Row+Lot)%3==0)continue;
  FVector A(5540+2400*Row+Weather.RandRange(-75,75),-3750+2400*Lot+Weather.RandRange(-130,130),0);
  int K=Ruins.Add(A);
  for(int J=0;J<3;J++){
   FVector Base=A+FVector(J*356-90, J==0?565.:-392.,0);
   double H=Forest.FRandRange(510,990);
   Blocks.Add(FBox(Base-FVector(14,14,0),Base+FVector(14,14,H)));
   FVector Lean(Forest.FRandRange(-55,55),Forest.FRandRange(-55,55),H);
   Bark.Limb(Base,Base+Lean,16,2);
   for(int I=0;I<15;I++){
    double A0=I*2.4+J;
    FVector Start=Base+Lean*(.26+I*.049);
    FVector Limb=FVector(FMath::Cos(A0),FMath::Sin(A0),Forest.FRandRange(.38,1.3))*(204-I*9);
    Bark.Limb(Start,Start+Limb,6,1);
    Snow.Limb(Start+FVector(0,0,5),Start+Limb*.84+FVector(0,0,3),3.7,1);
    for(int R=1;R<=5;R++){
     FVector Twig=Start+Limb*(.13*R+.18);
     FVector Tip=Twig+Limb.RotateAngleAxis(R%2?54.:-61.,FVector::UpVector)*.35+FVector(0,0,39);
     Bark.Limb(Twig,Tip,2,.34);
     Bark.Limb(Twig*.42+Tip*.58,Tip+FVector(23,16,18),1,.25);
    }
   }
  }
  auto* House=NewObject<UProceduralMeshComponent>(this);
  House->SetupAttachment(WorldRoot);House->SetRelativeLocation(A);
  House->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Boards.Apply(House,0,Timber);
  FrostLayer.Apply(House,1,Finish(House,0xe5edf4,TEXT("Snowpack"),.91f));
  House->RegisterComponent();
  FRoomPlacement Place{this,House,A,Blocks};
  // Keep the porch sightline and the narrow doorway into the back room clear.
  Place(K%2?TEXT("Dresser_01a"):TEXT("Desk_01a"),{340,-164,2},0);
  Place(TEXT("Bed_02a"),{122,344,2},180);
  Place(TEXT("Table_Small_01a"),{295,412,2},180);
  Place(K%2?TEXT("Carpet_01"):TEXT("Carpet_02"),{588,10,2},0,false,.73,false);
  Place(TEXT("Sink_01a"),{751,-107,2},90);
  Place(K%3?TEXT("Chair_01"):TEXT("Chair_02"),{686,261,2},K%2?38:14,false);
  auto Wall=[&](double X,double Y,double X2,double Y2,double Top=365,double Bottom=-4){
   Blocks.Add(FBox(A+FVector(X,Y,Bottom),A+FVector(X2,Y2,Top)));
  };
  // Match the porch, both rooms, internal doorway and masonry chimney.
  Wall(-7,-228,9,-55);Wall(-7,55,9,469);Wall(-7,-55,9,55,370,281);
  Wall(818,-231,850,473);Wall(0,-231,832,-216);Wall(0,462,832,475);
  Wall(0,85,151,95);Wall(274,85,380,95);Wall(151,85,274,95,360,281);
  Wall(366,85,383,464);Wall(436,327,604,456,865);Wall(-112,39,-92,447,242);
  Wall(-89,-229,-6,-116,130);
  auto* Hinge=Node(WorldRoot,A-FVector(0,54,0));
  Doors.Add({Hinge,A,-1,0,false,108,281});
  for(int I=0;I<6;I++){
   auto* Plank=Piece(Hinge,{0,I*18.+9,141},{7,17.8,280},I%2?0x785641:0x733e27);
   Plank->SetMaterial(0,Finish(Plank,0x735440,TEXT("Walnut"),.94f));
  }
  for(int S:{-1,1}){
   for(int Z:{32,231})Piece(Hinge,{S*4.,54,double(Z)},{4,107,9},0x302b26);
   Piece(Hinge,{S*7.,91,109},{9,17,5},0x776b59,1);
   Piece(WorldRoot,A+FVector(-8,S*60,144),{14,11,288},0x49382a);
  }
  auto PlaceHouseLamp=[&](FVector Offset,float Power,FLinearColor Color){
   auto* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(WorldRoot);
   L->SetRelativeLocation(A+Offset);L->SetLightColor(Color);L->SetIntensity(Power);
   L->SetAttenuationRadius(650);L->SetCastShadows(false);L->RegisterComponent();
  };
  PlaceHouseLamp({310,-64,212},1650,K%2?FLinearColor(.61f,.72f,1):FLinearColor(1,.65f,.38f));
  PlaceHouseLamp({-182,-96,270},2050,K%3?FLinearColor(.57f,.72f,1):FLinearColor(1,.58f,.26f));
  for(int I=0;I<15;I++){
   double X=Weather.FRandRange(-70,890),Y=I%2?475:-237;
   auto* Drift=Piece(WorldRoot,A+FVector(X,Y,1),{Weather.FRandRange(143,320),Weather.FRandRange(65,150),Weather.FRandRange(23,82)},0xe2eaf1,1);
   Drift->SetMaterial(0,Finish(Drift,0xd7e3ed,TEXT("Snowpack"),.94f));
  }
  // Fragmented yard fencing, with snow on the rail and a navigable front path.
  double FenceY=K%2?-510:700;
  Wall(62,FenceY-11,818,FenceY+11,94);
  for(int Z:{38,81})Piece(WorldRoot,A+FVector(440,FenceY,double(Z)),{772,10,12},0x733e27);
  Piece(WorldRoot,A+FVector(440,FenceY,89),{772,11,5},0xd9e6f4);
  for(int I=0;I<33;I++){
   if(Weather.FRand()<.22)continue;
   double H=Weather.FRandRange(87,138);
   auto* Post=Piece(WorldRoot,A+FVector(72+I*23,FenceY+8,H*.5),{17,6,H},0x785641);
   Post->SetRelativeRotation({Weather.FRandRange(-12,12),0,0});
  }
  if(K%3==1)Car(A+FVector(320,-670,0),0x554539);
 }
 auto* Trees=NewObject<UProceduralMeshComponent>(this);
 Trees->SetupAttachment(WorldRoot);Trees->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Bark.Apply(Trees,0,Finish(Trees,0x514136,TEXT("Walnut"),.91f));
 Needles.Apply(Trees,1,Finish(Trees,0x1c342d,TEXT("Hide"),.94f));
 Snow.Apply(Trees,2,Finish(Trees,0xc0d1db,TEXT("Snowpack"),.92f));
 Trees->RegisterComponent();
 UE_LOG(LogTemp,Display,TEXT("M37 district 180x120 houses=%d triangles=%d snow=%d"),Ruins.Num(),Boards.P.Num()/3,FrostLayer.P.Num()/3);
}
