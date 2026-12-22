#include "Frost.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Private/World/Furniture.h"

void AFrostPawn::WinterPass(){
 auto* Root=Node(WorldRoot,{-30000,0,820});
 Root->SetRelativeRotation({0,180,0});
 FRandomStream Stream(37119);
 auto Z=[&](double X,double Y){return Terrain(-30000-X,-Y)-820.;};
 auto Block=[&](FVector C,FVector Size){
  Blocks.Add(FBox(C-Size*.5,C+Size*.5).TransformBy(Root->GetComponentTransform()));
 };
 auto Solid=[&](FVector C,FVector Size,uint32 Tint,int Form=0){
  Block(C,Size);return Piece(Root,C,Size,Tint,Form);
 };
 auto Rod=[&](FVector A,FVector B,double Diameter,uint32 Tint){
  Piece(Root,(A+B)*.5,{Diameter,Diameter,(B-A).Size()+.4},Tint,2)->SetRelativeRotation(FRotationMatrix::MakeFromZ(B-A).Rotator());
 };
 auto* Signal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Winter/Pass/M_Beacon"));
 auto Glow=[&](FVector C,FVector Size,FLinearColor Color){
  auto* M=Piece(Root,C,Size,0xffcb76);
  if(Signal){
   auto* Mat=UMaterialInstanceDynamic::Create(Signal,M);Mat->SetVectorParameterValue(TEXT("Tint"),Color);M->SetMaterial(0,Mat);
  }
 };
 auto Light=[&](FVector C,float Power,float Radius,FLinearColor Color){
  auto* L=NewObject<UPointLightComponent>(this);L->SetupAttachment(Root);L->SetMobility(EComponentMobility::Movable);
  L->SetRelativeLocation(C);L->SetLightColor(Color);L->SetIntensity(Power);L->SetAttenuationRadius(Radius);
  L->SetCastShadows(false);L->RegisterComponent();
 };
 // Variable-density cross sections keep tread detail near the player.
 auto* Road=NewObject<UProceduralMeshComponent>(this);
 Road->SetupAttachment(Root);Road->SetCastShadow(false);
 TArray<FVector> P,N;TArray<FVector2D> UV;TArray<FColor> Colors;TArray<int32> Tri;
 TArray<FProcMeshTangent> Tangents;
 constexpr int W=241;
 for(double X=-1850;X<5500;X+=X< -450||X>1700?10.:3.){
  const double RoadCurve=42*sin(X/490.)-35*cos(X/830.)+22;
  for(int I=-120;I<=120;I++){
   const double Y=I*2.7+FMath::Sign(I)*FMath::Square(FMath::Max(0,FMath::Abs(I)-94))*.7;
   double U=Y-RoadCurve;
   double Grain=FMath::PerlinNoise2D({X/21,Y/21}),Noise=FMath::PerlinNoise2D({X/105,Y/105});
   double Offset=FMath::Abs(U)-83;
   double Dist=FMath::Abs(Offset);
   double Rut=1-FMath::SmoothStep(10.,45.,Dist+8*Grain);
   // Stagger the tread blocks on either side of the centre groove.
   const double Phase=(X+Dist*.82+(Offset<0?6.5:0)+(U>0?3.:0.))*.434;
   const double Groove=1.-FMath::SmoothStep(1.2,3.8,FMath::Abs(Dist-6.5));
   const double Lug=FMath::SmoothStep(-.28,.32,sin(Phase));
   const double Track=(1.-FMath::SmoothStep(12.,17.,Dist))*
    FMath::Max(Groove,Lug)*FMath::Clamp(.83+.55*Noise+.25*Grain,.15,1.);
   double Bank=FMath::SmoothStep(179.,395.,FMath::Abs(U)+52*Noise);
   double Edge=1-FMath::SmoothStep(392.,770.,FMath::Abs(Y));
   double Slush=FMath::Clamp(.65+.37*Noise+.3*Grain-.61*Rut-.29*Track+.59*Bank,0.,1.);
   if(Dist<16&&FMath::Abs(Offset)>9)Slush*=.76;
   if(X>2340&&X<3350)Bank=0;
   const double Ridge=FMath::Exp(-FMath::Square((Dist-21.)/6.))*(1.9+1.3*Grain);
   Slush=FMath::Lerp(Slush,1.,Bank);
   double H=Z(X,Y)+Edge*(10+1.6*Grain+2*Noise-3.5*Rut-1.3*Track+Ridge+Bank*(20+11*Noise+4*Grain))-9*(1-Edge);
   if(Y>130&&Y<402&&X>70&&X<850)H=Z(X,Y)+6+Grain*2;
   const int K=P.Num();P.Emplace(X,Y,H);UV.Emplace((X+12*Noise)/360,Y/360.);
   const int G=FMath::Clamp(int(195+30*Grain-75*Track+32*Slush),0,241);
   Colors.Emplace(G*.78,G*.93,G,uint8(255*Slush));N.Add(FVector::UpVector);Tangents.Emplace(FVector::ForwardVector,false);
   if(K>=W&&I>-120)Tri.Append({K-W-1,K-W,K,K-W-1,K,K-1});
  }
 }
 for(int K=W+1;K<P.Num()-W-1;K++)N[K]=FVector::CrossProduct(P[K+W]-P[K-W],P[K+1]-P[K-1]).GetSafeNormal();
 Road->CreateMeshSection(0,P,Tri,N,UV,Colors,Tangents,true);
 EnableSnow(Road);
 Road->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Winter/Pass/M_Slush")));Road->RegisterComponent();
 auto* Pines=NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
 Pines->SetupAttachment(Root);Pines->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Modular_Rural_Cabin/Meshes/Foliage/SM_Pine_Tree_01")));
 Pines->SetCollisionEnabled(ECollisionEnabled::NoCollision);Pines->RegisterComponent();
 const FBox Tree=Pines->GetStaticMesh()->GetBoundingBox();
 TArray<FTransform> Forest;
 for(int S:{-1,1})for(int I=0;I<320;I++){
  double X=Stream.FRandRange(-1500,10900),Y=S*Stream.FRandRange(620,3950);
  if(X>1720&&X<3500&&FMath::Abs(Y)<1380)continue;
  if(X>3500&&FMath::Abs(Y)<.55*X&&I%6!=1)continue;
  if(S>0&&X<2900&&Y<1020)continue;
  if(I<9&&S<0){X=380+I*196;Y=-460-Stream.FRandRange(0,220);}
  double K=Stream.FRandRange(750,1740)*(X>3400?.56:1.)/Tree.GetSize().Z;
  FVector Pos(X,Y,Z(X,Y)-Tree.Min.Z*K-26);
  Forest.Emplace(FRotator(0,Stream.FRandRange(0,360),0),Pos,FVector(K));
  Block({X,Y,Z(X,Y)+250},{34,34,550});
 }
 Pines->AddInstances(Forest,false,false,false);
 // Layer short, snow-laden spruce at the road edge and a treeline below the mill.
 FRandomStream Grove(37194);
 TArray<FTransform> Fringe;
 for(int I=0;I<390;I++){
  const bool Near=I<72;
  const double X=Near?Grove.FRandRange(130,2340):Grove.FRandRange(4900,10200);
  const double Y=Near?-Grove.FRandRange(389,870):Grove.FRandRange(-5100,5100);
  if(!Near&&FMath::Abs(Y)<540)continue;
  const double K=Grove.FRandRange(Near?175.:600.,Near?590.:1250.)/Tree.GetSize().Z;
  const double Base=Z(X,Y);
  Fringe.Emplace(FRotator(0,Grove.FRandRange(0,359),0),FVector(X,Y,Base-Tree.Min.Z*K-13),FVector(K));
  if(!Near||K*Tree.GetSize().Z>260)Block({X,Y,Base+140},{17,17,300});
 }
 Pines->AddInstances(Fringe,false,false,false);
 for(int Layer=0;Layer<5;Layer++){
  const double X=766+Layer*210.;
  const double Y=-565.-Layer*36.;
  const double Base=Z(X,Y);
  const double K=(940+Layer*54)/Tree.GetSize().Z;
  Pines->AddInstance(FTransform(FRotator(0,Layer*49.,0),FVector(X,Y,Base-K*Tree.Min.Z-22),FVector(K)));
  Block({X,Y,Base+260},{31,31,576});
  for(int Tier=0;Tier<14;Tier++){
   const double Length=Grove.FRandRange(99,165)-Tier*3.;
   auto* Branch=Node(Root,{X,Y,Base+141+Tier*34.});
   Branch->SetRelativeRotation({-Grove.FRandRange(9,22),Grove.FRandRange(42,132),0});
   Loft(Branch,{{0,0,0,4,4},{Length*.43,0,-12,10,6},{Length*.8,0,-10,6,5},{Length,0,-19,1,1}},0x1c312c,TEXT("Hide"),.85,.89f);
   for(int Twig=0;Twig<6;Twig++){
    const double CX=Length*(.25+.109*Twig);
    auto* Tip=Node(Branch,{CX,0,-6});
    Tip->SetRelativeRotation({Grove.FRandRange(-24,4),Twig%2?34.:-34.,0});
    Loft(Tip,{{0,0,0,2,1},{11,0,3,9,4},{23,0,1,7,3},{31,0,-4,1,1}},0xb6c4d2,TEXT("Snowpack"),.85,.94f);
   }
  }
 }
 // One tapered mesh for seed stems breaking through the snow berm.
 auto* Stalks=NewObject<UProceduralMeshComponent>(this);
 Stalks->SetupAttachment(Root);
 Stalks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Stalks->SetCastShadow(false);Stalks->SetCullDistance(4600);
 FRandomStream Brush(6904);
 const int RoadTriangles=Tri.Num()/3;
 P.Reset();N.Reset();UV.Reset();Tri.Reset();
 for(int Side:{-1,1})for(int I=0;I<76;I++){
  const double X=Brush.FRandRange(-580,2360),Y=Side*Brush.FRandRange(310,556);
  if(Side>0&&X>275&&X<915)continue;
  for(int J=0;J<10;J++){
   const FVector StemBase(X+Brush.FRandRange(-21,21),Y+Brush.FRandRange(-20,20),Z(X,Y)+8);
   const FVector Stem(Brush.FRandRange(-28,28),Brush.FRandRange(-23,23),Brush.FRandRange(24,78));
   const double Radius=Brush.FRandRange(.28,.65);
   const int Start=P.Num();
   for(int Section=0;Section<3;Section++){
    const double T=Section*.5;
    for(int Corner=0;Corner<4;Corner++){
     const double Angle=Corner*UE_DOUBLE_PI*.5;
     FVector Out(cos(Angle),sin(Angle),0);
     P.Add(StemBase+FVector(Stem.X*T*T,Stem.Y*T*T,Stem.Z*T)+Out*Radius*(1-.83*T));
     N.Add(Out);UV.Emplace(Corner*.25,T);
     if(Section){
      int K=Start+Section*4+Corner,L=Start+Section*4+(Corner+1)%4;
      Tri.Append({K-4,K,L,L,L-4,K-4});
     }
    }
   }
  }
 }
 Stalks->CreateMeshSection(0,P,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
 Stalks->SetMaterial(0,Finish(Stalks,0x645036,TEXT("Walnut"),.92f));
 Stalks->RegisterComponent();
 // Open-tailgate field wagon, with the spare kit inside the boot.
 const FVector V(640,231,6);
 auto* Auto=Node(Root,V);
 const FRotator Heading(0,-5,0);
 Auto->SetRelativeRotation(Heading);
 auto CarPoint=[&](FVector Point){return V+Heading.RotateVector(Point);};
 for(int Section=-4;Section<=4;Section++)
  Block(CarPoint({Section*52.,0,81}),{61,194,166});
 auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Modular_Rural_Cabin/Materials/Instances/Glass_Window"));
 auto Part=[&](FVector C,FVector Size,uint32 Tint,int Form=0){
  return Piece(Auto,C,Size,Tint,Form);
 };
 const uint32 Steel=0x30413f,Trim=0x161b1f,Frost=0xc6d4df;
 Loft(Auto,{{-229,0,60,90,25},{-220,0,63,97,30},{-180,0,65,99,31},{123,0,65,98,31},{202,0,67,95,28},{229,0,62,88,23}},Steel,TEXT("Parker"),.19,.47f);
 Loft(Auto,{{-216,0,166,83,4},{-192,0,167,91,7},{-72,0,170,92,7},{68,0,167,88,6},{89,0,162,81,4}},Steel,TEXT("Parker"),.25,.4f);
 Loft(Auto,{{-217,0,171,81,3},{-183,0,176,91,7},{-68,0,178,89,6},{71,0,173,85,6},{94,0,166,81,3}},Frost,TEXT("Snowpack"));
 Loft(Auto,{{-244,0,42,90,7},{-242,0,42,98,11},{-235,0,42,103,12},{-218,0,42,101,12},{-208,0,42,95,8}},Trim,TEXT("Parker"),.31,.59f);
 Part({-222,0,82},{25,168,7},Trim);
 Loft(Auto,{{-239,0,101,30,11},{-237,0,101,36,14},{-231,0,101,38,15},{-181,0,101,38,15},{-177,0,101,33,12}},0xbb7928,TEXT("Parker"),.23,.69f);
 Loft(Auto,{{-240,0,119,32,3},{-238,0,119,38,5},{-181,0,119,38,5},{-176,0,119,31,3}},0xcd9038,TEXT("Parker"),.32,.64f);
 Part({-239,0,114},{2,72,2},Trim);
 Part({-242,0,105},{4,20,3},Trim);
 for(int J:{-1,1})Part({-239,J*9.,105},{6,3,5},Trim);
 for(int J:{-1,1}){
  Part({-242,25.*J,115},{4,10,12},0x322d29);
  Part({-245,25.*J,116},{3,6,6},0x867355);
  Loft(Auto,{{-227,J*85.,129,6,36},{-219,J*86.,129,10,39},{-207,J*87.,129,9,38}},Steel,TEXT("Parker"),.29,.49f);
  Part({-233,78.*J,130},{11,8,66},Trim);
  Part({-236,J*88.,62},{6,28,8},Trim);
  Part({-237,J*88.,102},{5,22,6},0x951e11);
  Part({-237,J*88.,74},{5,22,5},0x883623);
 }
 for(int J=0;J<19;J++){
  double X=-200+J*14.;
  Part({X,-95.,103+Stream.FRandRange(0,2)},{18,6,5},Frost,1);
 }
 Light({-40,-120,410},7900,1300,{.31f,.52f,1});
 Light({154,100,217},2350,781,{.55f,.71f,1});
 Light({1400,0,610},10100,1600,{.32f,.54f,1});
 Light({2700,-320,570},2500,1400,{.33f,.49f,1});
 Part({-186,0,87},{80,147,3},0x241d19);
 for(int S:{-1,1}){
  Part({-207,24.*S,106},{65,4,37},0x282e2a);
  Loft(Auto,{{-237,88.*S,88,8,24},{-235,88.*S,88,11,26},{-223,88.*S,88,12,26},{-214,88.*S,88,9,23}},0x631824,TEXT("Parker"),.39,.24f);
  for(int L=0;L<6;L++)Glow(CarPoint({-238,88.*S,80+L*2.7}),{2,17,2.1},{4,.008f,.002f});
  Light(CarPoint({-258,90.*S,85}),450,264,{1,.012f,.004f});
  Part({-144,57.*S,118},{24,59,61},Trim);
  Part({-144,57.*S,151},{20,31,20},Trim,1);
  for(int Window=0;Window<3;Window++){
   const double X=-163+Window*96.;
   auto* Pane=Part({X,89.*S,129},{96,3,64},0x263641);
   Pane->SetRelativeRotation({0,0,S*6.});
   if(Glass)Pane->SetMaterial(0,Glass);
   Part({X,76.*S,116},{95,7,33},Trim);
   for(int Chip=0;Chip<17;Chip++){
    const double CX=X-44+Chip*5.4;
    const double H=4+3*sin(CX*.29)+5*FMath::Square(cos(CX*.11));
    Part({CX,94.*S,102+H*.28},{7,3,H},0x9caab5,1);
   }
   Part({X,95.*S,98},{96,4,4},Trim);
  }
  for(double X:{-208.,-113.,-18.,80.}){
   Part({X,90.*S,127},{9,11,79},Steel)->SetRelativeRotation({0,0,S*6.});
   Part({X,98.*S,70},{2,2,60},Trim);
  }
  for(double X:{-87.,10.})Part({X,100.*S,86},{19,4,4},Trim);
  Part({-55,97.*S,99},{308,5,4},Frost);
  Part({-58,99.*S,49},{326,4,6},Trim);
  Part({-55,70.*S,185},{265,6,6},Trim);
  Rod(CarPoint({80,S*87.,166}),CarPoint({151,S*91.,93}),10,Steel);
  Part({104,109.*S,110},{16,29,17},Steel,1);
  for(int Side:{-1,1}){
   const FVector Axle(Side*148.,S*94.,39);
   for(auto [Diameter,Depth,Out,C]:{TTuple<int,int,int,uint32>(81,32,0,0x15181a),TTuple<int,int,int,uint32>(48,7,17,0x666967),TTuple<int,int,int,uint32>(27,6,21,0x282b2a)})
    Part(Axle+FVector(0,S*double(Out),0),{double(Diameter),double(Diameter),double(Depth)},C,2)->SetRelativeRotation({0,0,90});
   for(int I=0;I<=18;I++){
    const double A=I*UE_DOUBLE_PI/18.;
    Part(Axle+FVector(44*cos(A),S*8.,44*sin(A)),{10,7,7},Steel)->SetRelativeRotation({A*57.2958-90,0,0});
   }
   Part(Axle-FVector(0,0,39),{113,62,23},Frost,1);
  }
  Rod(CarPoint({-219,83.*S,164}),CarPoint({-308,83.*S,207}),7,Steel);
  Rod(CarPoint({-212,82.*S,119}),CarPoint({-277,82.*S,192}),2,Trim);
 }
 auto* Hatch=Node(Auto,{-217,0,166});
 Hatch->SetRelativeRotation({-25,0,0});
 if(Glass)Piece(Hatch,{-47,0,0},{91,164,1.3},Trim)->SetMaterial(0,Glass);
 for(int J=0;J<8;J++)Piece(Hatch,{-10.-J*10,0,-.8},{.26,161,.17},0x423e39);
 Loft(Hatch,{{-111,0,0,73,3},{-108,0,0,86,7},{-98,0,0,89,8},{-89,0,0,86,5}},Steel,TEXT("Parker"),.3,.39f);
 Loft(Hatch,{{-111,0,7,70,2},{-104,0,9,83,4},{-90,0,7,84,2}},Frost,TEXT("Snowpack"));
 for(int J:{-1,1})Loft(Hatch,{{-99,J*84.,0,6,5},{-76,J*85.,0,6,5},{-2,J*81.,0,6,4}},Steel,TEXT("Parker"),.36,.41f);
 Piece(Hatch,{-93,0,-8},{8,14,4},Trim);
 for(int I=0;I<12;I++)Part({-236,-82+I*15.,55},{13,19,4+2*sin(I)},Frost,1);
 for(int J=0;J<25;J++){
  double X=-205+J*11.;
  Part({X,-98.,57.+9*sin(J*.7)},{10,2,Stream.FRandRange(3,18)},0x696759,1);
  Part({X,-93.,164},{15,8,Stream.FRandRange(3,12)},Frost,1);
 }
 Part({-234,0,54},{15,182,6},0x586165);
 for(int J:{-1,1})Part({-243,J*77.,49},{3,23,5},0xb54a25);
 Part({116,0,126},{8,169,96},0x273440)->SetRelativeRotation({42,0,0});
 Part({186,0,96},{89,178,9},Frost);
 // Guard station. South side has a walk-in opening.
 auto Booth=[&](FVector C,FVector Size){
  auto* M=Solid(C,Size,0x737571);
  M->SetMaterial(0,Finish(M,0x948e80,TEXT("Parker"),.93f,2,2));
 };
 Booth({2800,-371,302},{330,360,20});
 Piece(Root,{2800,-371,319},{346,370,19},Frost);
 Booth({2952,-371,147},{16,331,294});
 Booth({2800,-210,147},{300,15,294});
 Booth({2800,-529,253},{320,14,80});
 for(int S:{-1,1})Booth({2800+S*106.,-529,107},{94,14,214});
 Booth({2648,-371,62},{17,323,124});
 Booth({2648,-371,268},{17,323,52});
 for(int S:{-1,0,1})Booth({2648,-371+S*148.,183},{18,14,118});
 Piece(Root,{2642,-371,125},{33,328,9},Trim);
 for(int I=0;I<12;I++)Piece(Root,{2638,-516+26.*I,62},{3,3,121},0x494941);
 Light({2762,-365,214},9300,481,{1,.41f,.12f});
 Light({2490,-330,160},2350,490,{1,.39f,.12f});
 Glow({2760,-364,282},{42,104,9},{12,5,1});
 FRoomPlacement Office{this,WorldRoot,FVector(-32800,371,820),Blocks};
 auto* OfficeRoot=Node(WorldRoot,Office.Base);
 Office.House=OfficeRoot;
 Office(TEXT("Desk_01a"),{-86,0,0},-90);
 Office(TEXT("Chair_01"),{5,0,0},95,false);
 Office(TEXT("Cabinet_02a"),{-36,-116,0},0);
 Solid({2800,-178,57},{36,36,116},0x8e4829);
 Solid({2800,186,57},{22,22,116},Trim);
 PassArm=Node(Root,{2800,-174,108});
 // Open-sided inspection shelter and a short return fence.
 for(int X:{2670,2920})for(int Y:{264,506}){
  Solid({double(X),double(Y),146},{9,9,292},0x383c3b);
  Solid({double(X),double(Y),34},{23,23,68},0x696963);
  Rod({double(X),double(Y),228},{X==2670?2732.:2858.,double(Y),290},6,Trim);
 }
 Piece(Root,{2795,385,296},{306,289,15},0x3e4543);
 Loft(Root,{{2637,385,305,136,4},{2653,385,308,148,8},{2790,385,309,151,10},{2943,385,307,146,7},{2953,385,305,134,3}},Frost,TEXT("Snowpack"),.3,.86f);
 for(int Y=253;Y<=513;Y+=20)Piece(Root,{2641,double(Y),295},{4,5,16},Trim);
 for(int J=0;J<8;J++){
  const double Y=269+J*44.;
  Rod({2920,Y,37},{2920,Y,215},3,Trim);
 }
 for(double H:{48.,141.,215.})Rod({2920,264,H},{2920,599,H},5,Trim);
 Block({2920,432,126},{8,336,180});
 Glow({2720,358,282},{58,7,5},{2.5f,.95f,.29f});
 Light({2720,358,249},1150,390,{1,.53f,.24f});
 // Weathered ventilation unit and security camera above the lit window.
 Solid({2822,-407,357},{71,71,81},0x525956,2);
 for(double H:{340.,357.,374.,392.})Piece(Root,{2822,-407,H},{76,76,5},Trim,2);
 Piece(Root,{2822,-407,401},{78,78,11},Frost,1);
 Rod({2690,-244,312},{2690,-244,365},6,Trim);
 Piece(Root,{2681,-244,367},{43,18,17},0x747c78)->SetRelativeRotation({18,-12,0});
 Piece(Root,{2659,-239,360},{5,14,13},Trim)->SetRelativeRotation({18,-12,0});
 for(int I=0;I<14;I++)Piece(PassArm,{0,(I+.5)*24.7,0},{9,24.7,15},I%2?0xa32621:0xf7ebce);
 for(int S:{-1,1}){
  const FVector Pole(2730,S*236.,0);
  Solid(Pole+FVector(0,0,236),{11,11,490},Trim,2);
  Rod(Pole+FVector(0,0,470),Pole+FVector(-68,-S*59.,504),6,Trim);
  const FVector Bulb=Pole+FVector(-74,-S*66.,497);
  Piece(Root,Bulb+FVector(0,0,10),{52,31,16},Trim,1);
  Glow(Bulb,{38,23,9},{25,11,3});Light(Bulb-FVector(0,0,28),12600,875,{1,.51f,.21f});
  for(int I=0;I<14;I++){
   double X=2750-I*210,Y=S*(594.+I*27.);
   FVector Base(X,Y,Z(X,Y));
   Solid(Base+FVector(0,0,144),{8,8,316},0x303535,2);
   Rod(Base+FVector(0,0,295),Base+FVector(0,-S*29.,337),5,Trim);
   if(I==13)continue;
   Block(Base+FVector(-105,S*13.5,145),{210,27,290});
   for(double H:{12.,281.,298.,337.})Rod(Base+FVector(0,0,H),Base+FVector(-210,S*27.,H),3,Trim);
   for(int J=1;J<10;J++){
    double Q=J*.1;
    Rod(Base+FVector(-210*Q,S*27*Q,12),Base+FVector(-210*Q,S*27*Q,285),1.2,0x3c4749);
   }
  }
 }
 for(int I=0;I<6;I++){
  double X=1390+I*1650.,Y=981+I*12.;
  const FVector Top(X,Y,Z(X,Y)+698);
  Solid(Top-FVector(0,0,388),{28,28,817},0x423626,2);
  Piece(Root,Top,{18,155,15},0x392d24);
  for(int J:{-1,0,1}){
   FVector Start=Top+FVector(0,62.*J,19);
   Piece(Root,Start,{14,14,30},Trim,2);
   if(I==5)continue;
   FVector Prev=Start;
   for(int K=1;K<=10;K++){
    double T=K*.1;
    FVector End=Start+FVector(1650*T,12*T,(Z(X+1650,Y+12)-Z(X,Y))*T-380*T*(1-T));
    Rod(Prev,End,2.4,0x181b1a);Prev=End;
   }
  }
 }
 // Mill skyline on the rising hillside.
 auto* Smoke=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Winter/Pass/M_Exhaust"));
 const FVector Mast(12800,4930,Z(12800,4930));
 for(int Side:{-1,1}){
  Rod(Mast+FVector(0,Side*132.,0),Mast+FVector(0,0,2830),20,Trim);
  for(int J=0;J<19;J++)Rod(Mast+FVector(0,Side*(132.-J*6.8),J*145.),Mast+FVector(0,-Side*(125.-J*6.8),J*145.+145),11,Trim);
 }
 Glow(Mast+FVector(0,0,2833),{69,69,67},{18,.01f,.002f});
 for(int J=0;J<2;J++){
  double X=15800+J*640.,Y=1540+J*790.,H=Z(X,Y);
  for(int I=0;I<12;I++)Solid({X,Y,H+I*197.+90},{360.-I*14,360.-I*14,201},I>=8&&I%2?0x844339:0x878987,2);
  if(Smoke)for(int I=0;I<63;I++){
   double R=260+I*14.;
   auto* Puff=Piece(Root,{X+Stream.FRandRange(-.3,.3)*R,Y+I*67.+Stream.FRandRange(-.22,.22)*R,H+2300+I*30.+Stream.FRandRange(-.23,.23)*R},{R,R*1.25,R},Trim,1);
   Puff->SetMaterial(0,Smoke);Puff->SetCastShadow(false);
  }
 }
 for(int I=0;I<8;I++){
  double X=11600+Stream.FRandRange(0,2700),Y=-5100+I*1690.,H=Z(X,Y);
  double Roof=H+Stream.FRandRange(940,1220);
  auto* Facade=Solid({X,Y,(Roof+H-600)*.5},{1340,1260,Roof-H+600},0x494e54);
  Facade->SetMaterial(0,Finish(Facade,0x656c71,TEXT("Parker"),.85f,4,5));
  Piece(Root,{X,Y,Roof},{1370,1290,55},Frost);
  for(int J=0;J<6;J++)Piece(Root,{X-685,Y,Roof-46-J*267.},{44,1280,22},0x34383b);
  for(int J:{-1,1})Piece(Root,{X-699,Y+J*609.,Roof-765},{66,65,1540},0x363839);
  Solid({X,Y+233,Roof+114},{317,430,240},0x474948);
  for(int J=0;J<5;J++)for(int K=0;K<6;K++){
   FVector Spot(X-675,Y-492+K*195.,Roof-175-J*267.);
   if(Stream.FRand()<.23){
    Glow(Spot,{14,95,111},{.51f,.20f,.062f});
    Piece(Root,Spot-FVector(10,0,0),{9,9,114},Trim);
    Piece(Root,Spot-FVector(10,0,-12),{9,98,8},Trim);
   }
   else Piece(Root,Spot,{14,95,111},0x202327);
  }
 }
 UE_LOG(LogTemp,Display,TEXT("WinterPass road triangles=%d stems=%d"),RoadTriangles,Tri.Num()/3);
}
