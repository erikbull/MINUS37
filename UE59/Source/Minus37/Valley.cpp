#include "Frost.h"
#include "Private/World/Routes.h"
#include "TimberLots.h"
#include "EngineUtils.h"
#include "LandscapeProxy.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/PostProcessVolume.h"
#include "Components/VolumetricCloudComponent.h"

namespace {
double RiverX(double Y){
 return -165+FMath::SmoothStep(40.,320.,FMath::Abs(Y))*(124*sin(Y/233)+57*sin(Y/96)+21*sin(Y/47));
}
double Bank(double Y){return 19+4*sin(Y/163)+11*exp(-FMath::Square((Y-980)/120));}
constexpr double Bridges[]={0,-1100,1210};
}
bool AFrostPawn::Crossing(double X,double Y)const{
 if(Y< -28000&&Y> -38000&&Cedar::Edge(X,Y)<140&&!Cedar::Deck(X,Y))return false;
 X/=100;Y/=100;
 for(double B:Bridges)if(FMath::Abs(Y-B)<3.15)return true;
 return FMath::Abs(X-RiverX(Y))>Bank(Y)+1;
}
float AFrostPawn::Terrain(double X,double Y)const{
 if(!Relief.Num()||(X>=-6100&&X<=12100&&FMath::Abs(Y)<=6100))return 0;
 for(double B:Bridges)if(FMath::Abs(Y-B*100)<360&&FMath::Abs(X-RiverX(B)*100)<4400)return 5-B*.16;
 double U=FMath::Clamp(2016+X*.01008,0.,4031.99999),V=FMath::Clamp(2016+Y*.01008,0.,4031.99999);
 int I=int(U)+4033*int(V);
 auto A=[&](int K){return -920.+(Relief[2*K]+256*Relief[2*K+1])*32340.593242645264/65535.;};
 const double Ground=FMath::BiLerp(A(I),A(I+1),A(I+4033),A(I+4034),U-int(U),V-int(V));
 if(X>19000 && X<46000 && Y< -900 && Y> -6700){
  for(const auto& Lot:TimberLots::Centers){
   const double Distance=FMath::Max(FMath::Abs(X-Lot.X),FMath::Abs(Y-Lot.Y));
   if(Distance>=1450)continue;
   const int Sample=FMath::RoundToInt(2016+Lot.X*.01008)+4033*FMath::RoundToInt(2016+Lot.Y*.01008);
   return FMath::Lerp(A(Sample)+36,Ground,FMath::SmoothStep(710.,1450.,Distance));
  }
 }
 if(X< -27500&&X> -35000&&FMath::Abs(Y)<2100){
  const double Mask=FMath::Min(FMath::SmoothStep(27500.,29500.,-X),1-FMath::SmoothStep(33400.,35000.,-X))*(1-FMath::SmoothStep(740.,2100.,FMath::Abs(Y)));
  return FMath::Lerp(Ground,820.,Mask);
 }
 return Cedar::Grade(X,Y,Ground,true);
}
void AFrostPawn::Valley(){
 if(!FFileHelper::LoadFileToArray(Relief,*(FPaths::ProjectContentDir()/TEXT("Runtime/Powers.r16")))||Relief.Num()!=4033*4033*2){
  Relief.Reset();UE_LOG(LogTemp,Error,TEXT("Missing Powers.r16"));return;
 }
#include "Private/World/Cedar.inl"
 const FVector2D EdgeLots[]={{-6850,1950},{-9500,5600},{-3300,7840},{1900,8500},{7100,7600},{-3620,-7500},{5200,-8400},{-9500,-7400}};
 for(int I=0;I<UE_ARRAY_COUNT(EdgeLots);I++){
  const auto& XY=EdgeLots[I];
  const FVector Base(XY.X,XY.Y,Terrain(XY.X,XY.Y)+16);
  Piece(WorldRoot,Base-FVector(0,0,51),{1378,1378,100},0x494745);
  Cabin(Base,900,0x776553,2*I+1);
 }
 // Spawn floor references before tessellating the snow field.
 for(int Index=0;Index<UE_ARRAY_COUNT(TimberLots::Centers);Index++){
  const auto& Lot=TimberLots::Centers[Index];
  const FVector Base(Lot.X,Lot.Y,Terrain(Lot.X,Lot.Y));
  Piece(WorldRoot,Base-FVector(0,0,66),{1378,1378,130},0x474440);
  Cabin(Base,Index%2?1200:900,0x776553,20+Index);
 }
 const FVector CabinSites[]={
  {8500,-8750,0},{14000,9000,0},{-10500,-3600,0},
  {24000,3000,0},{41000,6000,0},{44000,5000,0},{65000,-5000,0},
  {16000,-28000,0},{64000,-81000,0},{-41000,4000,0}
 };
 for(int Index=0;Index<UE_ARRAY_COUNT(CabinSites);Index++){
  FVector Site=CabinSites[Index];
  Site.Z=Terrain(Site.X,Site.Y)+25;
  Piece(WorldRoot,Site-FVector(0,0,85),{1378,1378,168},0x474440);
  Cabin(Site,Index%2?1200:900,0x776553,Index+6);
 }
 auto* Grade=GetWorld()->SpawnActor<APostProcessVolume>();
 // The NullRHI import saved correct collision but some render tiles are blank.
 // Keep WP proxies for collision. Render the same DEM in culled, seam-matched patches.
 auto HideProxies=[World=GetWorld()](){
  for(TActorIterator<ALandscapeProxy> It(World);It;++It)
   if(!It->IsHidden())It->SetActorHiddenInGame(true);
 };
 HideProxies();
 FTimerHandle TerrainTimer;
 GetWorld()->GetTimerManager().SetTimer(TerrainTimer,FTimerDelegate::CreateWeakLambda(this,HideProxies),.5f,true);
 auto Height=[&](double X,double Y){
  return -920.+(Relief[2*(int(Y)*4033+int(X))]+256*Relief[2*(int(Y)*4033+int(X))+1])*32340.593242645264/65535.;
 };
 constexpr double Step=400000./4032;
 UMaterialInstanceDynamic* SnowMat=nullptr;
 // Seamless wind-packed snow, avoiding the repeated cobbled road pattern.
 TArray64<uint8> SnowPixels;
 for(int Y=0;Y<512;Y++)for(int X=0;X<512;X++){
  double U=X*2*UE_DOUBLE_PI/512.,V=Y*2*UE_DOUBLE_PI/512.;
  double Drift=sin(2*U+V+sin(V*3))*.45+cos(U-2*V)*.32;
  double Grain=FMath::PerlinNoise3D(FVector(23*sin(U),23*cos(U)+5*cos(V),9*sin(V)));
  uint8 Shade=uint8(217+Drift*4+Grain*10);
  SnowPixels.Append({uint8(Shade+5),Shade,uint8(Shade-3),255});
 }
 auto* Powder=UTexture2D::CreateTransient(512,512,PF_B8G8R8A8,NAME_None,SnowPixels);
 Powder->UpdateResource();
 // Filter only the shading field across patch borders. Preserve the survey
 // heights for feet, river banks, tree roots and World Partition collision.
 constexpr int Width=1009;
 TArray<float> Field,Temp;
 Field.SetNumUninitialized(Width*Width);
 Temp.SetNumUninitialized(Field.Num());
 for(int Y=0;Y<Width;Y++)for(int X=0;X<Width;X++)
  Field[Y*Width+X]=Height(4*X,4*Y);
 // Separable Gaussian (~10 m) removes periodic furrows in the old DEM.
 for(int Axis:{1,Width}){
  for(int Y=0;Y<Width;Y++)for(int X=0;X<Width;X++){
   int K=Y*Width+X,C=Axis==1?X:Y;
   float Sum=Field[K];
   constexpr float Weights[]={1,.924f,.726f,.487f,.278f,.135f,.056f,.020f,.006f};
   for(int R=1;R<=8;R++)
    Sum+=Weights[R]*(Field[K-Axis*FMath::Min(C,R)]+Field[K+Axis*FMath::Min(Width-1-C,R)]);
   Temp[K]=Sum/6.264f;
  }
  Swap(Field,Temp);
 }
 for(int Y=0;Y<Width;Y++)for(int X=0;X<Width;X++){
  FVector2D Q(X*4*Step/100,Y*4*Step/100);
  Q+=FVector2D(14,-9)*FMath::PerlinNoise2D(Q/39.);
  Field[Y*Width+X]+=75*FMath::PerlinNoise2D(Q/32.)+18*FMath::PerlinNoise2D(Q/11.);
 }
 for(int TY=0;TY<16;TY++)for(int TX=0;TX<16;TX++){
  auto* Patch=NewObject<UProceduralMeshComponent>(this);
  Patch->SetupAttachment(WorldRoot);
  Patch->SetCastShadow(false);
  Patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Patch->SetRelativeLocation({TX*25000.-200000,TY*25000.-200000,0});
  TArray<FVector> P,N;TArray<FVector2D> UV;TArray<int32> Tri;
  constexpr int Count=63;
  for(int J=0;J<=Count;J++)for(int I=0;I<=Count;I++){
   int X=TX*252+4*I,Y=TY*252+4*J;
   double Z=Height(X,Y);
   if(X*Step-200000< -27500&&X*Step-200000> -35000&&FMath::Abs(Y*Step-200000)<2100)
    Z=Terrain(X*Step-200000,Y*Step-200000);
   const double WX=X*Step-200000,WY=Y*Step-200000;
   if(WY< -18000&&WY> -38600&&WX> -29900&&WX<52800)Z=Cedar::Grade(WX,WY,Z,false);
   if(WY< -18000&&WY> -38600&&FMath::Abs(WX-TimberRoad::MillX(-WY))<850)Z-=36;
   // Include the complete grid quad around a foundation, not just vertices inside.
   for(const auto& Base:CabinBases){
    if(FMath::Abs(WX-Base.X)<1095 && FMath::Abs(WY-Base.Y)<1095)
     Z=FMath::Min(Z,Base.Z-2);
   }
   if(FMath::Abs(WX-91000)<6400&&FMath::Abs(WY+119000)<3650)Z=FMath::Min(Z,0.);
   P.Emplace(I*4*Step,J*4*Step,Z-3);
   int A=X/4,B=Y/4,L=B*Width+A;
   FVector Normal(Field[L-(A>0)]-Field[L+(A<Width-1)],
     Field[L-(B>0?Width:0)]-Field[L+(B<Width-1?Width:0)],8*Step);
   N.Add(Normal.GetSafeNormal());
   UV.Emplace((X+6*sin(Y*.041)+9*sin(X*.015))/42,(Y+8*cos(X*.023)+4*sin(Y*.05))/42);
   int K=J*(Count+1)+I;
   if(I&&J)Tri.Append({K-Count-2,K-1,K,K-Count-2,K,K-Count-1});
  }
  Patch->CreateMeshSection(0,P,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
  if(!SnowMat){
   SnowMat=Finish(Patch,0xc4d2df,TEXT("Snowpack"),.95f);
   SnowMat->SetTextureParameterValue(TEXT("Grain"),Powder);
  }
  Patch->SetMaterial(0,SnowMat);Patch->RegisterComponent();
 }
 Grade->bUnbound=true;
 Grade->Settings.bOverride_ColorOffset=true;
 Grade->Settings.ColorOffset=FVector4(0,.002,.006,0);
 auto* Cloud=NewObject<UVolumetricCloudComponent>(this);
 Cloud->SetupAttachment(WorldRoot);Cloud->RegisterComponent();
 // Continuous channel and two irregular shelves of ice. Units here are metres.
 for(int Layer=0;Layer<6;Layer++){
  TArray<FVector> P,N;TArray<FVector2D> UV;TArray<int32> Tri;
  for(int I=0;I<=2000;I++){
   double T=-2000+2.*I;
   for(int S:{-1,1}){
    double X=RiverX(T)+S*(Bank(T)+1),Y=T,Z=-4-T*.0016;
    if(Layer==1||Layer==2){
     double Side=Layer==1?1:-1;
     X=RiverX(T)+Side*(Bank(T)+1-(S==1?0:4+2*sin(T*.33)+1.2*sin(T*.82)+8*FMath::Square(sin(T*.017))));
     Z+=.16+.065*sin(T*.9)+.035*sin(T*2.35);
    }else if(Layer>=3){
     if(Layer==3)X=S*3.35+FMath::SmoothStep(80.,660.,FMath::Abs(T))*57*sin(T/220);
     else if(Layer==4){X=T;Y=S*3.35;}
     else {X=T;Y=-1100+S*2.7;}
     Z=Terrain(X*100,Y*100)/100.+.07;
     if(Layer!=3&&FMath::Abs(X-RiverX(Layer==4?0:-1100))<44)Z=(Layer==4?0:1.76)+.055;
    }
    P.Emplace(X*100,Y*100,Z*100);N.Add(FVector::UpVector);UV.Emplace(S==1?1.:0.,I*.25);
   }
   int J=I*2;
   if(I){
    if(Layer==2||Layer>=4)Tri.Append({J-2,J-1,J,J,J-1,J+1});
    else Tri.Append({J-2,J,J-1,J,J+1,J-1});
   }
  }
  auto* M=NewObject<UProceduralMeshComponent>(this);M->SetupAttachment(WorldRoot);
  M->SetCastShadow(false);
  M->CreateMeshSection(0,P,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
  M->SetMaterial(0,Finish(M,Layer==0?0x285069:Layer<3?0xadc2d1:0xb1bdca,Layer>=3?TEXT("Road"):TEXT("Snowpack"),Layer==0?.12f:.78f));
  M->RegisterComponent();
 }
 for(double B:Bridges){
  auto* Root=Node(WorldRoot,{RiverX(B)*100,B*100,-B*.16});
  auto* Deck=Piece(Root,{0,0,-23},{8800,710,56},0x685b50);
  Deck->SetMaterial(0,Finish(Deck,0xb7bfca,TEXT("Road"),.85f,12,1));
  for(int S:{-1,1}){
   for(int I=-14;I<=14;I++){
    if(B>0&&I>1&&I<5&&S>0)continue;
    Piece(Root,{I*300.,S*344.,53},{15,15,114},0x523c32);
    Piece(Root,{I*300.,S*344.,103},{302,18,17},0x463c33);
    Piece(Root,{I*300.,S*344.,115},{304,21,9},0xdbecfa);
   }
   for(int I=-3;I<=3;I++)Piece(Root,{I*1100.,S*256.,-359},{84,84,750},0x49453f,2);
  }
 }
 FRandomStream Rand(3701);
 auto Batch=[&](const TCHAR* Name){
  auto* M=NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
  M->SetupAttachment(WorldRoot);M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Name));
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCullDistances(28000,52000);M->RegisterComponent();return M;
 };
 auto* Pine=Batch(TEXT("/Game/Modular_Rural_Cabin/Meshes/Foliage/SM_Pine_Tree_01"));
 if(UStaticMesh* Tree=Pine->GetStaticMesh()){
  auto Box=Tree->GetBoundingBox();
  TArray<FTransform> Instances;
  TArray<uint8> Zones;
  FFileHelper::LoadFileToArray(Zones,*(FPaths::ProjectContentDir()/TEXT("Runtime/Zones.bin")));
  for(int I=-420;I<46100;I++){
   double Radius=I<2100?25600:199900;
   double X=Rand.FRandRange(-Radius,Radius),Y=Rand.FRandRange(-Radius,Radius);
   if(I<0){
    X=Rand.FRandRange(-24500,50700);
    Y=Cedar::Line(X)+(I%2?1:-1)*Rand.FRandRange(2450,6600);
    if(FMath::Abs(X-Cedar::West(Y))<930||Cedar::Edge(X,Y)<760)continue;
   }
   if((Y< -27700&&Y> -39000&&(Cedar::Edge(X,Y)<670||FMath::Abs(X-Cedar::West(Y))<680))||OnBypass(X,Y,650)||TimberLots::InYard(X,Y,1260))continue;
   if(CabinBases.ContainsByPredicate([&](const FVector& C){return FMath::Abs(C.X-X)<1080&&FMath::Abs(C.Y-Y)<1080;}))continue;
   if(I>=2100){
    if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))<25600)continue;
    if(Zones.Num()!=160000)continue;
    int Region=Zones[int(200+X/1000)+400*int(200+Y/1000)];
    if(Region!=0&&!(X< -27000&&(Region==5||Region==6)&&sin(X/3320)+cos(Y/2690)>.22))continue;
    if(FMath::Abs(X-5700*sin(Y/22000))<1300||FMath::Abs(Y+110000)<1100)continue;
   }
   if(X< -9000&&X> -13400&&FMath::Abs(Y)<2300)continue;
   if((X>-6600&&X<12700&&FMath::Abs(Y)<6800)||FMath::Abs(Y)<1180||FMath::Abs(X)<1200||FMath::Abs(X/100-RiverX(Y/100))<Bank(Y/100)+6)continue;
   double K=Rand.FRandRange(1500,2650)/FMath::Max(1.,Box.GetSize().Z);
   FVector Pos(X,Y,Terrain(X,Y));
   Instances.Emplace(FRotator(0,Rand.FRand()*360.,0),Pos-FVector(0,0,Box.Min.Z*K+32),FVector(K));
   PineCells.FindOrAdd(FIntPoint(FMath::FloorToInt(X/2000),FMath::FloorToInt(Y/2000))).Add(FBox(Pos-FVector(16,16,50),Pos+FVector(16,16,500)));
  }
  Pine->AddInstances(Instances,false,false,false);
 }
 auto Prop=[&](const TCHAR* Name,FVector Pos,double Angle){
  auto* M=NewObject<UStaticMeshComponent>(this);
  M->SetupAttachment(WorldRoot);
  M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Modular_Rural_Cabin/Meshes/Props/%s"),Name)));
  M->SetRelativeLocationAndRotation(Pos,FRotator(0,Angle,0));
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->RegisterComponent();
 };
 for(int S:{-1,1})for(int I=0;I<9;I++){
  FVector Pos(-11900,S*(400.+I*200),0);Pos.Z=Terrain(Pos.X,Pos.Y);
  Prop(TEXT("Fence_Old_1_2m"),Pos+FVector(0,98,0),90);
  Blocks.Add(FBox(Pos-FVector(16,100,10),Pos+FVector(16,100,165)));
 }
 Car({-10900,560,0},0x44503c);
 Prop(TEXT("Caravan"),{-11200,-890,0},90);
 Blocks.Add(FBox(FVector(-11480,-1020,0),FVector(-10780,-760,300)));
 for(int S:{-1,1}){
  Prop(TEXT("Road_Sign"),{-11850,S*353.,0},90);
  Blocks.Add(FBox(FVector(-11861,S*353.-11,0),FVector(-11839,S*353.+11,240)));
  for(int I=0;I<3;I++){
   FVector M(-11700+I*89,S*(310+I*48),0);
   Prop(TEXT("Metal_Barrel"),M,23.*I);
   Blocks.Add(FBox(M-FVector(30,30,0),M+FVector(30,30,92)));
   Piece(WorldRoot,M+FVector(0,0,93),{63,63,8},0xe2ecf6,1);
  }
  auto* Gate=Node(WorldRoot,{-11820,S*292.,96});
  Gate->SetRelativeRotation({0,0,S*67.});
  for(int I=0;I<9;I++){
   const FVector Mid(0,-S*(15.+I*30),0);
   Piece(Gate,Mid,{9,30,16},I%2?0xa63321:0xe6e1d8);
   Blocks.Add(FBox(Mid-FVector(4.5,15,8),Mid+FVector(4.5,15,8)).TransformBy(Gate->GetComponentTransform()));
  }
 }
 // Receiving yard on the graded industrial terrace. Keep the truck lane clear.
 FactoryHall();
 auto PlaceCargo=[&](const TCHAR* Name,FVector Position,double Yaw){
  const FString Path=FString::Printf(TEXT("/Game/Scene_Warehouse/Assets/MS/3D/%s/SM_%s"),Name,Name);
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
  if(!Mesh)return;
  const FRotator Rotation(0,Yaw,0);
  const FBox Bounds=Mesh->GetBoundingBox().TransformBy(FTransform(Rotation));
  Position.Z=Terrain(Position.X,Position.Y)-Bounds.Min.Z;
  auto* Cargo=NewObject<UStaticMeshComponent>(this);
  Cargo->SetupAttachment(WorldRoot);
  Cargo->SetStaticMesh(Mesh);
  Cargo->SetRelativeLocationAndRotation(Position,Rotation);
  Cargo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Cargo->RegisterComponent();
  Blocks.Add(Bounds.ShiftBy(Position));
 };
 for(int Row=0;Row<3;Row++){
  for(int Bay=0;Bay<8;Bay++){
   const double X=87100.+Bay*235;
   const double Y=-112600.+Row*570;
   PlaceCargo(TEXT("Ind_War_Storage_Pallet_Wood_Worn_01"),{X,Y,0},90);
   if(Bay>=5)PlaceCargo(TEXT("Ind_Fac_Container_Drum_Metal_Worn_01"),{X,Y+183,0},Bay*29.);
  }
 }
 // Group exposed granite and broken concrete around existing forest clearings.
 auto Scatter=[&](const TCHAR* Path,int Every,double Span,bool Rubble){
  auto* Group=Batch(Path);
  if(!ensure(Group->GetStaticMesh()))return;
  FRandomStream Stream(Rubble?7031:3702);
  const FBox Local=Group->GetStaticMesh()->GetBoundingBox();
  TArray<FTransform> Transforms;
  for(int I=0;I<Pine->GetInstanceCount();I+=Every){
   FTransform Anchor;Pine->GetInstanceTransform(I,Anchor);
   const FVector Center=Anchor.GetLocation();
   if(Rubble && FMath::Abs(Center.Y)>22000 && FMath::Abs(Center.Y+110000)>7500)continue;
   const int Count=Stream.RandRange(2,5);
   for(int J=0;J<Count;J++){
    FVector At=Center+FRotator(0,Stream.FRandRange(0,360),0).Vector()*Stream.FRandRange(165,560);
    if(OnBypass(At.X,At.Y,620)||TimberLots::InYard(At.X,At.Y,1500)||FMath::Abs(At.Y)<1180||FMath::Abs(At.X)<1200||
       (At.X>-7200&&At.X<13100&&FMath::Abs(At.Y)<7100)||
       (FMath::Abs(At.X-91000)<31500&&FMath::Abs(At.Y+119000)<24000)||
       FMath::Abs(At.X/100-RiverX(At.Y/100))<Bank(At.Y/100)+2)continue;
    if(CabinBases.ContainsByPredicate([&](const FVector& C){return FVector::DistSquared2D(C,At)<1400.*1400.;}))continue;
    const double K=Span*Stream.FRandRange(.52,1.12)/(Local.GetSize().GetMax()*(1+.45*J));
    FTransform Pose(FRotator(0,Stream.FRandRange(0,360),0),FVector::ZeroVector,FVector(K));
    const FBox Bounds=Local.TransformBy(Pose);
    At.Z=Terrain(At.X,At.Y)+Bounds.GetExtent().Z*(Rubble?.86:.56);
    Pose.SetTranslation(At-Bounds.GetCenter());Transforms.Add(Pose);
    const FVector R=Bounds.GetExtent()*FVector(.78,.78,.95);
    if(At.Z+R.Z-Terrain(At.X,At.Y)<16)continue;
    for(int CX=FMath::FloorToInt((At.X-R.X)/2000);CX<=FMath::FloorToInt((At.X+R.X)/2000);CX++)
     for(int CY=FMath::FloorToInt((At.Y-R.Y)/2000);CY<=FMath::FloorToInt((At.Y+R.Y)/2000);CY++)
      PineCells.FindOrAdd(FIntPoint(CX,CY)).Add(FBox(At-R,At+R));
   }
  }
  Group->AddInstances(Transforms,false,false,false);
  UE_LOG(LogTemp,Display,TEXT("M37 scatter %s count=%d"),Path,Transforms.Num());
 };
 Scatter(TEXT("/Game/Winter/Boulder/boulder_01_1k/StaticMeshes/boulder_01_1k"),17,260,false);
 Scatter(TEXT("/Game/Scene_Warehouse/Assets/MS/3D/Urb_Roa_Debris_Concrete_Damaged_04/SM_Urb_Roa_Debris_Concrete_Damaged_04"),21,185,true);
 BuildBypass();
 UE_LOG(LogTemp,Display,TEXT("M37 terrain 4033; pines=%d; crossings=3"),Pine->GetInstanceCount());
}
