#include "Frost.h"
#include <tuple>
#include "ProceduralMeshComponent.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

UMaterialInstanceDynamic* AFrostPawn::Finish(UPrimitiveComponent* Mesh,uint32 Tint,FName Map,float Rough,float U,float V){
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Winter/WinterSurface.WinterSurface"));
 auto* Mat=UMaterialInstanceDynamic::Create(Base,Mesh);
 if(!DetailMaps.Contains(Map)){
  auto* Image=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Runtime")/(Map.ToString()+TEXT(".png")));
  DetailMaps.Add(Map,Image);
  UE_LOG(LogTemp,Display,TEXT("M37 surface %s %dx%d"),*Map.ToString(),Image?Image->GetSizeX():0,Image?Image->GetSizeY():0);
 }
 if(auto* Image=DetailMaps[Map].Get())Mat->SetTextureParameterValue(TEXT("Grain"),Image);
 Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor(Tint>>16,Tint>>8,Tint)));
 Mat->SetScalarParameterValue(TEXT("UScale"),U);Mat->SetScalarParameterValue(TEXT("VScale"),V);
 Mat->SetScalarParameterValue(TEXT("Rough"),Rough);
 return Mat;
}

// Rings normal to local X. Signed powers range from rounded boxes to ellipses.
// Duplicate the UV seam but compute normals using both sides of the ring.
USceneComponent* AFrostPawn::Loft(USceneComponent* Parent,std::initializer_list<FSlice> Path,uint32 Tint,FName Map,double Power,float Rough){
 const bool FirstPerson=Parent==Eye||Parent->IsAttachedTo(Eye);
 const bool Leather=FirstPerson&&Map==TEXT("Hide");
 const bool CoatArm=Leather&&Parent==Sleeve;
 const bool Metal=Map==TEXT("Parker");
 const bool Wood=Map==TEXT("Walnut");
 const int Sides=CoatArm?96:Leather?64:FirstPerson?48:32,Row=Sides+1;
 TArray<FProcMeshTangent> Tangents;
 TArray<FVector> P,N;TArray<FVector2D> UV;TArray<int32> Tri;
 auto Expo=[Power](double X){return FMath::Abs(X)<1.e-6?0.:FMath::Sign(X)*FMath::Pow(FMath::Abs(X),Power);};
 TArray<FSlice> Rings;
 double Radius=0;
 for(auto It=Path.begin();It!=Path.end();++It){
  Radius=FMath::Max(Radius,(It->Width+It->Height)*.5);
  if(CoatArm&&It!=Path.begin()){
   auto& Prev=It[-1];
   int Steps=FMath::CeilToInt((It->X-Prev.X)*4.);
   for(int J=1;J<Steps;J++){
    double T=double(J)/Steps;
    Rings.Add({FMath::Lerp(Prev.X,It->X,T),0,0,FMath::Lerp(Prev.Width,It->Width,T),FMath::Lerp(Prev.Height,It->Height,T)});
   }
  }
  Rings.Add(*It);
 }
 int Rows=Rings.Num();
 double Repeat=Leather?16.:Wood?33.:Metal?22.:13.;
 double TileU=FirstPerson?FMath::Max(.08,(Rings.Last().X-Rings[0].X)/Repeat):1.;
 double TileV=FirstPerson?FMath::Max(1.,FMath::RoundToDouble(2*UE_DOUBLE_PI*Radius/Repeat)):1.;
 for(const auto& Ring:Rings){
  double U=(Ring.X-Path.begin()->X)/((Path.end()-1)->X-Path.begin()->X);
  for(int I=0;I<=Sides;I++){
   double V=double(I)/Sides,A=V*2*UE_DOUBLE_PI;
   double Crease=Leather?FMath::Sin(A*3+Ring.X*1.6)*.019+FMath::Sin(A*7-Ring.X*.63)*.012:0;
   if(CoatArm){
    double X=Ring.X;
    auto Fold=[&](double Start,double Slant,double Phase,double Width){
     double D=(X-Start-Slant*FMath::Sin(A+Phase)-.32*FMath::Cos(3*A+Phase))/Width;
     return (.62+.38*FMath::Cos(A-Phase))*(.068*FMath::Exp(-FMath::Square(D-.98))-.104*FMath::Exp(-D*D*1.85));
    };
    Crease+=Fold(6,2.1,1.1,1.2)+Fold(11,-1.7,.1,1.1)+Fold(14.8,2.9,1.8,.82)+Fold(18.9,-1.35,-.3,1.15)+Fold(22.7,.98,1.3,.57);
    Crease+=.018*FMath::Sin(A*11+.46*X)+.012*FMath::Cos(A*17-X*.23);
   }
   P.Emplace(Ring.X,Ring.Y+Ring.Width*(1+Crease)*Expo(FMath::Cos(A)),Ring.Z+Ring.Height*(1+Crease)*Expo(FMath::Sin(A)));
   UV.Emplace(U*TileU,V*TileV);
  }
 }
 for(int R=0;R<Rows;R++)for(int I=0;I<=Sides;I++){
  int A=R*Row+I;
  FVector Across=P[R*Row+(I+1)%Sides]-P[R*Row+(I+Sides-1)%Sides];
  FVector Along=P[R==Rows-1?A:A+Row]-P[R==0?A:A-Row];
  N.Add(FVector::CrossProduct(Across,Along).GetSafeNormal());
  Tangents.Emplace(Along.GetSafeNormal(),true);
  if(I<Sides&&R+1<Rows)Tri.Append({A,A+Row,A+1,A+1,A+Row,A+Row+1});
 }
 if(!(Parent==Glove&&Map==TEXT("Twill")))for(int I=1;I<Sides-1;I++){
  int End=(Rows-1)*Row;
  Tri.Append({0,I,I+1,End,End+I+1,End+I});
 }
 auto* Mesh=NewObject<UProceduralMeshComponent>(this);
 Mesh->SetupAttachment(Parent);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->CreateMeshSection(0,P,Tri,N,UV,TArray<FColor>(),Tangents,false);
 UMaterialInterface* Base=nullptr;
 if(FirstPerson){
  const TCHAR* Kind=Leather?TEXT("Leather"):Metal?TEXT("Steel"):Wood?TEXT("Oak"):TEXT("Canvas");
  Base=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Winter/Gear/M_%s.M_%s"),Kind,Kind));
  ensure(Base);
 }
 if(Base){
  auto* M=UMaterialInstanceDynamic::Create(Base,Mesh);
  float Boost=Leather?1.95f:Metal?1.3f:Wood?.91f:1.55f;
  M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor(Tint>>16,Tint>>8,Tint))*Boost);
  M->SetScalarParameterValue(TEXT("Rough"),FMath::Clamp(Rough/(Metal?.42f:.68f),.73f,1.22f));
  Mesh->SetMaterial(0,M);
 }else Mesh->SetMaterial(0,Finish(Mesh,Tint,Map,Rough));
 Mesh->RegisterComponent();
 return Mesh;
}

void AFrostPawn::Handset(){
 const FName Hide(TEXT("Hide")),Cloth(TEXT("Twill")),Steel(TEXT("Parker")),Wood(TEXT("Walnut"));
 LoadRomero();
 // Winter gauntlet, ribbed cuff and reinforced palm.
 Sleeve=Node(Eye,FVector::ZeroVector);
 Loft(Sleeve,{{0,0,0,8,8},{7,0,0,8.1,7.9},{11,0,0,7.9,7.55},{17,0,0,7.2,7.1},{21,0,0,6.95,6.86},{23.6,0,0,6.6,6.48},{25,0,0,6.15,6.05},{27,0,0,5.25,5.1},{29,0,0,4.7,4.53}},0x342f2c,Hide,.93,.6f);
 Glove->SetRelativeScale3D(FVector(.84));
 Shell->SetAbsolute(false,false,true);
 Shell->SetWorldScale3D(FVector::OneVector);
 Loft(Glove,{{-15,0,0,3.95,3.69},{-12,0,0,4.64,4.25},{-9,0,0,4.67,4.21},{-7,0,0,4.54,4.12},{-5,0,0,4.3,3.8},{-3,0,0,4.1,3.5},{1,0,0,5.1,3},{4,0,0,5,2.5},{5.5,0,0,4.45,2.1},{6,0,0,3.93,1.66}},0x302d2c,Hide,.79);
 Loft(Glove,{{-7,0,0,4.42,4},{-6.8,0,0,4.7,4.25},{-6.35,0,0,4.58,4.08},{-6.2,0,0,4.35,3.95}},0x242122,Hide,.86);
 // Three narrow raised seams follow the metacarpals.
 for(int I=-1;I<=1;I++){
  double K=I*I;
  Loft(Glove,{{-3.78,I*.82,3.54-K*.04,.05,.04},{-3,I*1.04,3.48-K*.06,.135,.11},{1,I*1.7,2.98-K*.07,.16,.13},{3.92,I*2.,2.49-K*.1,.14,.12},{4.66,I*2.08,2.35-K*.11,.035,.04}},0x474039,Hide,.86,.61f);
 }
 auto* Hem=Node(Sleeve,{0,0,0});
 Loft(Hem,{{21.95,0,0,6.69,6.6},{22.18,0,0,7.14,7.04},{22.48,0,0,7.19,7.06},{23.76,0,0,7.06,6.92},{24.1,0,0,7.08,6.9},{24.2,0,0,6.73,6.6}},0x3e3730,Hide,.97,.72f);
 for(int I=0;I<28;I++){
  double A=(I-13.5)*.108;
  Piece(Hem,{22.69,7.26*FMath::Sin(A),7.14*FMath::Cos(A)},{.07,.46,.075},0x897961,1)->SetRelativeRotation({0,0,A*57.29578});
 }
 for(int I=0;I<3;I++){
  double X=24+I*.54,R=6.9-I*.25;
  Loft(Sleeve,{{X,0,0,R,R-.28},{X+.23,0,0,R+.14,R-.16},{X+.5,0,0,R-.1,R-.39}},0x2b2826,Cloth,.95,.8f);
 }
 for(int I=0;I<4;I++){
  constexpr double Lengths[]={.86,1.06,1.14,1.07};
  double L=Lengths[I];
  auto* Base=Knuckles[I]=Node(Glove,{I==0?4.08:I==2?5.:4.71,-3.29+I*2.17,.23-FMath::Abs(I-1.6)*.18});
  Base->SetRelativeScale3D(FVector(L,L,L));
  Loft(Base,{{0,0,0,1.2,1.65},{1.45,0,0,1.21,1.57},{3.3,0,0,1.04,1.2},{4.25,0,0,.91,1.1}},0x383432,Hide);
  Joint[I]=Node(Base,{3.55,0,0});
  Loft(Joint[I],{{-.8,0,0,.74,.92},{-.1,0,0,1.05,1.14},{.52,0,0,1.06,1.17},{.89,0,0,.92,.99},{1.21,0,0,.98,1.03},{2.37,0,0,.91,.94},{2.71,0,0,.77,.8}},0x35312f,Hide,.86,.78f);
  Tips[I]=Node(Joint[I],{2.33,0,0});
  Loft(Tips[I],{{-.48,0,0,.73,.81},{.08,0,0,.94,1},{.6,0,0,.91,.92},{1.48,0,0,.79,.85},{1.9,0,0,.62,.65},{2.14,0,0,.33,.32},{2.19,0,0,.07,.07}},0x433e38,Hide,.85,.77f);
  Loft(Base,{{-.23,0,-1.27,.55,.18},{.76,0,-1.39,.9,.29},{1.42,0,-1.29,.87,.27},{2.63,0,-1.19,.56,.14}},0x292925,Cloth,.76);
 }
 Thumb=Node(Glove,{-2,3.2,.4});
 MakeWatch();
 Loft(Thumb,{{0,0,0,1.5,1.8},{2,0,0,2,2.24},{4,0,.5,1.68,1.86},{5.4,0,.53,1.33,1.46},{5.98,0,.6,1.48,1.53},{6.36,-.12,.54,1.32,1.31},{7.8,-.64,.35,1.23,1.28},{8.56,-.92,.17,.94,1.03},{9,-1.06,.14,.52,.62},{9.14,-1.15,.1,.13,.16}},0x45413c,Hide);
 // Right palm around the shortened wrist, thumb on the left and index inside guard.
 Loft(Gun,{{-31,10,-16,6,6},{-21,6,-13,5.6,5.2},{-15,3,-10,4.4,4.2},{-10,2,-9,3.8,3.4},{-7,1,-9,2,2}},0x36312e,Hide);
 Loft(Gun,{{-16,1,-9,2,2},{-14,-1,-7,2.1,2.2},{-11,-2,-5.1,1.56,1.58},{-8,-2.25,-3.85,1.36,1.38},{-7,-2.2,-3.8,.65,.72}},0x403b35,Hide);
 Loft(Gun,{{-10,3,-8,1,1},{-7,3,-6,1.24,1.2},{-4.1,2,-5.8,1.14,1.05},{-3.5,.4,-5.75,1.13,1},{-3.2,-.55,-5.7,.54,.67}},0x393430,Hide);
 for(int I=0;I<3;I++){
  double X=-9.2-I*1.65,Z=-9.1-I*.7;
  Loft(Gun,{{X-2,1,Z,1.8,1},{X,-.6,Z,2.8,1.17},{X+.8,-2,Z+.65,1.6,1.1},{X+1.1,-2.6,Z+1,.6,.7}},0x383531,Hide);
 }
}

void AFrostPawn::Grip(float D,double Reach,double Lift){
 FVector Wrist=Glove->GetRelativeTransform().TransformPosition({-11.3,0,0});
 double Read=WatchBlend*WatchBlend*(3-2*WatchBlend);
 // Let the elbow follow the hand during reloads and the watch animation.
 const FVector Forward=Glove->GetRelativeRotation().Vector();
 const FVector Elbow=FMath::Lerp(FVector(7,-22,-35),FVector(29,-34,-13),Read);
 const FVector Direction=FMath::Lerp((Wrist-Elbow).GetSafeNormal(),Forward,.42).GetSafeNormal();
 const FVector Start=Wrist-Direction*FMath::Clamp((Wrist-Elbow).Size(),29.,43.);
 FVector Axis=Wrist-Start;
 Sleeve->SetRelativeLocation(Start);
 FRotator ArmRotation=Axis.Rotation();ArmRotation.Roll=Read*75;
 Sleeve->SetRelativeRotation(ArmRotation);
 Sleeve->SetRelativeScale3D({Axis.Size()/27.4,.74,.74});
 for(int I=0;I<4;I++){
  double Flex=Lift>0?(I>1?.26:.87):Game.Open?.53:1-Reach*.89;
  auto Fold=[D](USceneComponent* Part,double PitchAngle,double Spread){
   Part->SetRelativeRotation(FMath::RInterpTo(Part->GetRelativeRotation(),FRotator(PitchAngle,Spread,0),D,18));
  };
  double Curl=FMath::Lerp(Flex,0.,Read);
  double Wrap=Game.Shotgun()&&!Game.Open&&Smoking<=0&&!MovingItem?(1-Read):0.;
  Fold(Knuckles[I],Curl*(43-I*5)+Wrap*8-Read*3,Reach*(I-2)*4+(I-1.5)*(1.7-Read*.9));
  Fold(Joint[I],Curl*(58-I*4)+Wrap*22+Read*(16-I*3),0);
  Fold(Tips[I],Curl*(29-I*3)+Wrap*17+Read*(9-I),0);
 }
 Thumb->SetRelativeRotation({37+Lift*4-Reach*19-Read*71,18+Reach*18+Read*9,0});
}
