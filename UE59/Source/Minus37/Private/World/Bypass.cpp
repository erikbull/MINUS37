#include "Frost.h"
#include "Routes.h"
#include "TimberLots.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace SouthArc {
 constexpr double X0=3400,Radius=12000;
 constexpr ECollisionChannel GroundChannel=ECC_GameTraceChannel8;
}
bool AFrostPawn::OnBypass(double X,double Y,double Margin){
 return FMath::Abs(FVector2D(X-SouthArc::X0,Y).Size()-SouthArc::Radius)<Margin||TimberRoad::Link(X,Y,Margin);
}
void AFrostPawn::EnableSnow(UPrimitiveComponent* Surface){
 Surface->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 Surface->SetCollisionResponseToAllChannels(ECR_Ignore);
 Surface->SetCollisionResponseToChannel(SouthArc::GroundChannel,ECR_Block);
 Surface->ComponentTags.AddUnique(TEXT("WalkableSnow"));
}
float AFrostPawn::SnowHeight(FVector At,float Base)const{
 FHitResult FloorHit;
 At.Z=Base;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftSurface),true);
 if(GetWorld()->LineTraceSingleByChannel(FloorHit,At+FVector(0,0,165),At-FVector(0,0,15),SouthArc::GroundChannel,Params)
    &&FloorHit.GetComponent()&&FloorHit.GetComponent()->ComponentHasTag(TEXT("WalkableSnow")))
  return FMath::Max(Base,float(FloorHit.ImpactPoint.Z));
 return Base;
}

void AFrostPawn::BuildBypass(){
 using namespace SouthArc;
 constexpr int Steps=1440,Half=54,Width=2*Half+1;
 auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Winter/Pass/M_Slush"));
 if(!ensure(Mat))return;
 auto Point=[&](double Angle,double Offset){
  const double R=Radius+Offset,X=X0+R*cos(Angle),Y=R*sin(Angle);
  return FVector(X,Y,Terrain(X,Y));
 };
 for(int Part=0;Part<24;Part++){
  TArray<FVector> P,N; TArray<FColor> Colors; TArray<FVector2D> UV;
  TArray<int32> Tri; TArray<FProcMeshTangent> T;
  for(int I=0;I<=Steps/12;I++){
   const double A=UE_DOUBLE_PI*(Part*Steps/12+I)/Steps,L=A*Radius;
   const double Ramp=FMath::SmoothStep(330.,920.,FMath::Abs(Radius*sin(A)));
   for(int J=-Half;J<=Half;J++){
    double Across=J*10.;
    FVector Q=Point(A,Across);
    double Grain=FMath::PerlinNoise2D({L/56.,Across/43.});
    double Swell=FMath::PerlinNoise2D({L/283.,Across/106.});
    double Dist=FMath::Abs(Across)+Grain*13+Swell*22;
    double Bank=FMath::SmoothStep(312.,445.,Dist)*(1-FMath::SmoothStep(445.,530.,Dist))*Ramp;
    Bank*=FMath::SmoothStep(380.,710.,FMath::Abs(Q.X));
    if(TimberRoad::Link(Q.X,Q.Y,580))Bank=0;
    double Track=FMath::Abs(FMath::Abs(Dist-157)-79);
    double Rut=1-FMath::SmoothStep(10.,32.,Track);
    double Powder=FMath::Clamp(.38+.27*Grain+.21*Swell-.31*Rut+FMath::SmoothStep(256.,370.,Dist),0.,1.);
    Q.Z+=8+Ramp*(Grain*2.7+Swell*2-3*Rut)+Bank*(42+18*Swell)-14*FMath::SmoothStep(464.,540.,FMath::Abs(Across));
    int K=P.Num();P.Add(Q);N.Add(FVector::UpVector);T.Emplace(FVector(-sin(A),cos(A),0),true);
    UV.Emplace(L/390.-floor(Part*UE_DOUBLE_PI*Radius/(12*390.)),Across/390.);Colors.Emplace(166,194,215,uint8(Powder*255));
    if(J>-Half&&I)Tri.Append({K-Width-1,K,K-Width,K-Width-1,K-1,K});
   }
  }
  for(int K=Width;K<P.Num()-Width;K++)if(K%Width!=0&&K%Width!=Width-1)
   N[K]=FVector::CrossProduct(P[K+1]-P[K-1],P[K+Width]-P[K-Width]).GetSafeNormal();
  auto* M=NewObject<UProceduralMeshComponent>(this);
  M->SetupAttachment(WorldRoot);M->SetCastShadow(false);
  M->CreateMeshSection(0,P,Tri,N,UV,Colors,T,true);M->SetMaterial(0,Mat);
  EnableSnow(M);M->RegisterComponent();
 }
 FRandomStream Weather(37005);
 auto* Wood=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Winter/Stump/tree_stump_01_2k/StaticMeshes/tree_stump_01_2k"));
 auto* Grove=NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
 Grove->SetupAttachment(WorldRoot);Grove->SetStaticMesh(Wood);
 Grove->SetCollisionEnabled(ECollisionEnabled::NoCollision);Grove->SetCullDistances(9100,17500);Grove->RegisterComponent();
 TArray<FTransform> Instances;
 for(int I=1;I<80;I++){
  const double A=UE_DOUBLE_PI*I/40;
  for(int S:{-1,1}){
   FVector Post=Point(A,S*362);
   if(FMath::Abs(Post.X)<525||FMath::Abs(Post.Y)<650||TimberRoad::Link(Post.X,Post.Y,630))continue;
   Piece(WorldRoot,Post+FVector(0,0,56),{10,10,113},0x736854,2);
   Piece(WorldRoot,Post+FVector(0,0,98),{12,12,16},S>0?0xc25224:0xd9d3bb,2);
   Piece(WorldRoot,Post+FVector(0,0,114),{15,15,7},0xe1e6eb,1);
   Blocks.Add(FBox(Post-FVector(6,6,0),Post+FVector(6,6,115)));
   if(!Wood||I%3==1)continue;
   for(int J=0;J<3;J++){
    FVector Site=Point(A+.012*J,S*Weather.FRandRange(590,980));
    if(FMath::Abs(Site.X)<700||FMath::Abs(Site.Y)<620||TimberRoad::Link(Site.X,Site.Y,680)||CabinBases.ContainsByPredicate([&](FVector C){return FVector::DistSquared2D(C,Site)<1400.*1400.;}))continue;
    auto Bounds=Wood->GetBoundingBox();
    double Scale=Weather.FRandRange(55,103)/Bounds.GetSize().GetMax();
    FTransform Pose(FRotator(0,Weather.FRandRange(0,360),0),FVector::ZeroVector,FVector(Scale));
    FBox Box=Bounds.TransformBy(Pose);
    Site.Z+=Box.GetExtent().Z-6;
    Pose.SetTranslation(Site-Box.GetCenter());Instances.Add(Pose);
    const FVector R=Box.GetExtent()*FVector(.66,.66,1);
    Blocks.Add(FBox(Site-R,Site+R));
   }
  }
 }
 if(Wood)Grove->AddInstances(Instances,false,false,false);
 auto Batch=[&](const TCHAR* Name,int Distance){
  auto* M=NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
  M->SetupAttachment(WorldRoot);M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Name));
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCullDistances(Distance/2,Distance);
  M->RegisterComponent();return M;
 };
 auto* Trees=Batch(TEXT("/Game/Modular_Rural_Cabin/Meshes/Foliage/SM_Pine_Tree_01"),44000);
 auto* Stones=Batch(TEXT("/Game/Winter/Boulder/boulder_01_1k/StaticMeshes/boulder_01_1k"),13600);
 auto* Sign=Batch(TEXT("/Game/Modular_Rural_Cabin/Meshes/Props/Road_Sign"),14500);
 TArray<FTransform> Forest,Rocky,Markers;
 auto Scatter=[&](UHierarchicalInstancedStaticMeshComponent* M,TArray<FTransform>& List,FVector At,double Size,double Heading,double Sink,double Pad){
  if(!M->GetStaticMesh())return;
  const FBox Bounds=M->GetStaticMesh()->GetBoundingBox();
  FTransform Pose(FRotator(0,Heading,0),FVector::ZeroVector,FVector(Size/Bounds.GetSize().GetMax()));
  const FBox Box=Bounds.TransformBy(Pose);
  At.Z=Terrain(At.X,At.Y)-Sink;
  Pose.SetTranslation(At-FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z));
  List.Add(Pose);
  const FBox Barrier(At-FVector(Pad,Pad,15),At+FVector(Pad,Pad,Box.GetSize().Z));
  for(int I=FMath::FloorToInt(Barrier.Min.X/2000);I<=FMath::FloorToInt(Barrier.Max.X/2000);I++)
   for(int J=FMath::FloorToInt(Barrier.Min.Y/2000);J<=FMath::FloorToInt(Barrier.Max.Y/2000);J++)
    PineCells.FindOrAdd(FIntPoint(I,J)).Add(Barrier);
 };
 double Lengths[3]={};
 for(int Route=0;Route<3;Route++){
  const int Tiles=Route==0?24:Route==1?3:44;
  const int Count=Tiles*80;
  constexpr int Columns=55;
  for(int Tile=0;Tile<Tiles;Tile++){
   const double UVOrigin=floor(Lengths[Route]/435.);
   TArray<FVector> P,N;TArray<FVector2D> UV;TArray<FProcMeshTangent> T;TArray<int32> Tri;TArray<FColor> C;
   for(int Row=0;Row<=80;Row++){
    const int Id=Tile*80+Row;
    const double U=double(Id)/Count;
    const auto XY=TimberRoad::Axis(Route,U);
    const auto Prev=TimberRoad::Axis(Route,FMath::Max(0.,U-1./Count));
    const auto Dir=(TimberRoad::Axis(Route,FMath::Min(1.,U+1./Count))-Prev).GetSafeNormal();
    const FVector2D Side(-Dir.Y,Dir.X);
    if(Row)Lengths[Route]+=(XY-Prev).Size();
    const double Dist=Lengths[Route];
    if(Route>0){
     const double Ease=FMath::SmoothStep(0.,930.,Dist)*FMath::SmoothStep(0.,900.,(Count-Id)*32.);
     for(int J=-27;J<=27;J++){
      const double Offset=J*19.;
      const auto Q=XY+Side*Offset;
      double W=FMath::Abs(Offset);
      double Grain=FMath::PerlinNoise2D({Dist/98.,Offset/60.});
      double Rut=1.-FMath::SmoothStep(13.,48.,FMath::Abs(FMath::Abs(W-162)-80+Grain*15));
      double Snow=FMath::SmoothStep(280.,410.,W+24*Grain);
      double Lip=Snow*(1-FMath::SmoothStep(409.,513.,W))*Ease;
      if(FMath::Abs(Q.Y+110000)<530||FMath::Abs(Q.Y+32500)<2260)Lip=0;
      double Merge=FMath::SmoothStep(65.,400.,Dist+Grain*63.);
      double Z=Terrain(Q.X,Q.Y)-2+Merge*(15+Grain*3-Rut*3+Lip*(36+14*Grain)-19*FMath::SmoothStep(455.,513.,W));
      if(Route==1)Z=FMath::Lerp(1.,Z,FMath::SmoothStep(0.,700.,(Count-Id)*29.));
      if(Route==2&&U>.992)Z*=FMath::SmoothStep(0.,.008,1.-U);
      const int K=P.Num();P.Emplace(Q.X,Q.Y,Z);
      N.Add(FVector::UpVector);T.Emplace(FVector(Dir.X,Dir.Y,0),false);
      UV.Emplace(Dist/435-UVOrigin,Offset/435);
      C.Emplace(155,183,205,uint8(255*FMath::Clamp(.49+.35*Grain-.39*Rut+Snow,0.,1.)));
      if(Row&&J>-27)Tri.Append({K-Columns-1,K-Columns,K,K-Columns-1,K,K-1});
     }
    }
    if(!Row||Route==1||U<.008||U>.955)continue;
    for(int S:{-1,1}){
     auto Spot=[&](double R){return FVector(XY.X+Side.X*S*R,XY.Y+Side.Y*S*R,0);};
     auto Allowed=[&](FVector Q){
      return Cedar::Edge(Q.X,Q.Y)>520&&FMath::Abs(Q.X)>640&&FMath::Abs(Q.Y)>780&&FMath::Abs(Q.Y+110000)>730&&
       !OnBypass(Q.X,Q.Y,520)&&!TimberLots::InYard(Q.X,Q.Y,1350)&&
       !CabinBases.ContainsByPredicate([&](FVector B){return FVector::DistSquared2D(Q,B)<1500.*1500.;})&&
       (Route!=0||FVector2D(Q.X-X0,Q.Y).Size()>Radius);
     };
     if(Id%3==0){
      const FVector A=Spot(Weather.FRandRange(980,3490));
      if(Allowed(A))Scatter(Trees,Forest,A,Weather.FRandRange(560,2170),Weather.FRandRange(0,360),20,15);
     }
     if(Id%17==0){
      const FVector A=Spot(Weather.FRandRange(710,1010));
      if(Allowed(A))Scatter(Stones,Rocky,A,Weather.FRandRange(65,195),Weather.FRandRange(0,360),18,38);
     }
     if(Route==2&&Id%110==0&&S==1){
      const FVector A=Spot(570);
      if(Allowed(A))Scatter(Sign,Markers,A,218,FMath::RadiansToDegrees(atan2(Dir.Y,Dir.X))+180,5,9);
     }
    }
   }
   if(Route==0)continue;
   for(int K=Columns;K<P.Num()-Columns;K++)if(K%Columns!=0&&K%Columns!=Columns-1)
    N[K]=FVector::CrossProduct(P[K+Columns]-P[K-Columns],P[K+1]-P[K-1]).GetSafeNormal();
   auto* M=NewObject<UProceduralMeshComponent>(this);M->SetupAttachment(WorldRoot);M->SetCastShadow(false);
   M->CreateMeshSection(0,P,Tri,N,UV,C,T,true);M->SetMaterial(0,Mat);EnableSnow(M);M->RegisterComponent();
  }
 }
 Trees->AddInstances(Forest,false,false,false);Stones->AddInstances(Rocky,false,false,false);Sign->AddInstances(Markers,false,false,false);
 auto Guide=[&](double X,double Y,double Facing,const TCHAR* Caption){
  FVector Base(X,Y,Terrain(X,Y));
  auto* Root=Node(WorldRoot,Base);Root->SetRelativeRotation({0,Facing,0});
  for(int S:{-1,1}){
   FVector Footing=Base+FRotator(0,Facing,0).RotateVector({0,S*94.,0});
   Blocks.Add(FBox(Footing-FVector(7,7,10),Footing+FVector(7,7,310)));
   Piece(Root,{0,S*94.,146},{9,9,306},0x484f4e,2);
  }
  Piece(Root,{0,0,258},{9,275,93},0xbbc5c6);
  Piece(Root,{5,0,258},{3,266,84},0x264f42);
  Piece(Root,{0,0,307},{18,279,9},0xd2dbe1);
  auto* Label=NewObject<UTextRenderComponent>(this);Label->SetupAttachment(Root);
  Label->SetRelativeLocation({8,0,258});Label->SetWorldSize(32);
  Label->SetHorizontalAlignment(EHTA_Center);Label->SetVerticalAlignment(EVRTA_TextCenter);
  Label->SetText(FText::FromString(Caption));Label->SetCullDistance(11500);Label->RegisterComponent();
 };
 Guide(14660,-5760,62,TEXT("MILL  1.4 km  >"));
 Guide(12490,-8740,-132,TEXT("<  MILL  1.4 km"));
 Guide(1160,-11165,-169,TEXT("TOWN  >"));
 Guide(3750,-11502,1,TEXT("<  TOWN"));
 Guide(91480,-114060,90,TEXT("MILL  /  01"));
 for(int S:{-1,1}){
  for(int I=0;I<5;I++){
   FVector Q(91000+S*397.,-114040-I*308.,0);
   Piece(WorldRoot,Q+FVector(0,0,56),{14,14,115},0x51483c);
   if(I<4){
    Piece(WorldRoot,Q+FVector(0,-154,82),{10,310,27},0x798488);
    Piece(WorldRoot,Q+FVector(0,-154,99),{16,310,8},0xe0e7eb);
    Blocks.Add(FBox(Q-FVector(8,308,0),Q+FVector(8,0,110)));
   }
  }
  FVector Pole(91000+S*443.,-114460,0);
  Piece(WorldRoot,Pole+FVector(0,0,321),{19,19,652},0x464344,2);
  Blocks.Add(FBox(Pole-FVector(10,10,0),Pole+FVector(10,10,655)));
  Piece(WorldRoot,Pole+FVector(-S*74.,0,628),{162,9,9},0x383c3b);
  Piece(WorldRoot,Pole+FVector(-S*148.,0,621),{72,43,21},0xffce81,1);
  auto* RoadsideLight=NewObject<UPointLightComponent>(this);RoadsideLight->SetupAttachment(WorldRoot);
  RoadsideLight->SetRelativeLocation(Pole+FVector(-S*148.,0,595));RoadsideLight->SetMobility(EComponentMobility::Movable);
  RoadsideLight->SetCastShadows(false);RoadsideLight->SetLightColor(FLinearColor(1,.54f,.22f));RoadsideLight->SetIntensity(16500);
  RoadsideLight->SetAttenuationRadius(1140);RoadsideLight->RegisterComponent();
 }
 UE_LOG(LogTemp,Display,TEXT("Routes m: ring=%.1f city=%.1f mill=%.1f pine=%d stone=%d signs=%d"),Lengths[0]/100,Lengths[1]/100,Lengths[2]/100,Forest.Num(),Rocky.Num(),Markers.Num());
}
