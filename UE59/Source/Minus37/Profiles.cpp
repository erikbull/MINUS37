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
 constexpr int Sides=32,Row=Sides+1;
 TArray<FVector> P,N;TArray<FVector2D> UV;TArray<int32> Tri;
 auto Expo=[Power](double X){return FMath::Abs(X)<1.e-6?0.:FMath::Sign(X)*FMath::Pow(FMath::Abs(X),Power);};
 int Rows=int(Path.size());
 for(const auto& Ring:Path){
  double U=(Ring.X-Path.begin()->X)/((Path.end()-1)->X-Path.begin()->X);
  for(int I=0;I<=Sides;I++){
   double V=double(I)/Sides,A=V*2*UE_DOUBLE_PI;
   P.Emplace(Ring.X,Ring.Y+Ring.Width*Expo(FMath::Cos(A)),Ring.Z+Ring.Height*Expo(FMath::Sin(A)));
   UV.Emplace(U,V);
  }
 }
 for(int R=0;R<Rows;R++)for(int I=0;I<=Sides;I++){
  int A=R*Row+I;
  FVector Across=P[R*Row+(I+1)%Sides]-P[R*Row+(I+Sides-1)%Sides];
  FVector Along=P[R==Rows-1?A:A+Row]-P[R==0?A:A-Row];
  N.Add(FVector::CrossProduct(Across,Along).GetSafeNormal());
  if(I<Sides&&R+1<Rows)Tri.Append({A,A+Row,A+1,A+1,A+Row,A+Row+1});
 }
 for(int I=1;I<Sides-1;I++){
  int End=(Rows-1)*Row;
  Tri.Append({0,I,I+1,End,End+I+1,End+I});
 }
 auto* Mesh=NewObject<UProceduralMeshComponent>(this);
 Mesh->SetupAttachment(Parent);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->CreateMeshSection(0,P,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
 Mesh->SetMaterial(0,Finish(Mesh,Tint,Map,Rough));
 Mesh->RegisterComponent();
 return Mesh;
}

void AFrostPawn::Handset(){
 const FName Hide(TEXT("Hide")),Cloth(TEXT("Twill")),Steel(TEXT("Parker")),Wood(TEXT("Walnut"));
 // Sculpted walnut wrist, side plates, break hinge and tapered blued tubes.
 Loft(Gun,{{-34,0,-6,3.8,6},{-26,0,-5,3.4,5},{-18,0,-4,2.4,3.6},{-13,0,-3,2.2,2.6},{-10,0,-2,2.7,2.9},{-6,0,-1,3.6,3.1},{-3,0,-.8,3.9,3.2}},0x8c5434,Wood,.78,.54f);
 Loft(Gun,{{-8,0,-1,2.7,2.2},{-7,0,-.8,3.1,2.6},{-5,0,-.5,3.6,2.9},{-2,0,-.4,4,3.1},{1,0,-.45,4,3},{5,0,-1.8,3.8,1.65},{7,0,-2,3,1}},0x756f66,Steel,.44,.4f);
 Loft(Barrels,{{4,0,-1.9,3.3,1.25},{7,0,-1.85,3.7,1.8},{13,0,-2,3.55,2},{24,0,-1.85,3.05,1.8},{30,0,-1.45,2.7,1.35},{32,0,-1,2.3,.8},{33,0,-.7,1,.45}},0x925432,Wood,.74,.51f);
 Loft(Barrels,{{-4,0,3.32,.56,.27},{2,0,3.24,.49,.25},{65,0,3.1,.32,.22}},0x586371,Steel,.38,.28f);
 Piece(Barrels,{64,0,3.65},FVector(.63),0xeab068,1);
 for(int I=0;I<2;I++){
  double S=I?1.:-1.,Y=S*1.83;
  Loft(Barrels,{{-4,Y,1.65,1.83,1.83},{1,Y,1.65,1.82,1.82},{8,Y,1.65,1.62,1.62},{24,Y,1.65,1.49,1.49},{63,Y,1.65,1.35,1.35},{65,Y,1.65,1.38,1.38}},0x596777,Steel,1,.23f);
  Loft(Gun,{{-3,Y,1.43,1.6,1.62},{-1,Y,1.52,1.84,1.85},{.85,Y,1.62,1.87,1.87}},0x776b59,Steel,.84,.35f);
  for(double X:{-4.,1.,62.}){
   double Radius=X<2?3.72:2.86;
   Piece(Barrels,{X,Y,1.65},{Radius,Radius,.14},0x9d8b63,2)->SetRelativeRotation({90,0,0});
  }
  Piece(Barrels,{-4.1,Y,1.65},{3.29,3.29,.12},0x100f10,2)->SetRelativeRotation({90,0,0});
  Cases[I]=Node(Barrels,{-4.25,Y,1.65});
  for(auto [R,X,Color]:{std::tuple<double,double,uint32>{3.09,0,0xd19943},{2.59,-.06,0x96612f},{2.41,-.09,0xe5b86b},{.97,-.13,0x62523e},{.76,-.15,0xcac0a2}})
   Piece(Cases[I],{X,0,0},{R,R,.1},Color,2)->SetRelativeRotation({90,0,0});
  Hammers[I]=Node(Gun,{-4.2,S*3.1,1});
  Loft(Hammers[I],{{-3.1,0,3.4,.51,.27},{-2.7,0,3.4,.68,.45},{-1.6,0,3.2,.53,.45},{-.8,0,2.5,.4,.85},{0,0,1.4,.5,2.1},{.8,0,1.1,.49,1.6},{1.4,0,1.7,.45,.6}},0x746e66,Steel,.62,.34f);
  for(int J=0;J<5;J++)Piece(Hammers[I],{-2.88+J*.25,0,3.81},{.08,1.08,.1},0x292621);
  Piece(Gun,{-2,S*3.85,-.6},{8,.58,4.35},0x594a40,1);
  for(double X:{-4.,.2,4.5}){
   Piece(Gun,{X,S*4.12,-.75},{1.01,.31,1.01},0xc5ac72,1);
   Piece(Gun,{X,S*4.27,-.75},{.63,.045,.12},0x2e2925)->SetRelativeRotation({35,0,0});
  }
 }
 Loft(Gun,{{-9,0,1.6,.6,.35},{-8,0,2.1,.8,.41},{-5,0,2.4,.61,.41},{-3,0,2.83,.63,.36},{-2,0,2.8,.89,.41}},0x97846b,Steel,.68,.25f);
 // Winter gauntlet, ribbed cuff and reinforced palm.
 Sleeve=Node(Eye,FVector::ZeroVector);
 Loft(Sleeve,{{0,0,0,8,8},{7,0,0,8.5,8},{9,0,0,7.3,7},{11,0,0,8.6,8.1},{17,0,0,7.6,7.3},{19,0,0,6.6,6.6},{20,0,0,7.5,7.1},{24,0,0,6.7,6.3},{26,0,0,5.6,5.6},{27,0,0,6,6},{30,0,0,5,5}},0x393634,Hide,.91,.53f);
 Loft(Glove,{{-10,0,0,5.5,4.9},{-8,0,0,5.8,5.1},{-5,0,0,4.3,3.8},{-3,0,0,4.1,3.5},{1,0,0,5.1,3},{4,0,0,5,2.5},{6,0,0,4.4,2.2}},0x393635,Hide,.72);
 Loft(Glove,{{-8,0,0,5.85,5.25},{-7.5,0,0,5.91,5.31},{-5.8,0,0,5,4.43},{-5.6,0,0,4.9,4.36}},0x322c27,Cloth,.78);
 for(int J=0;J<3;J++)Loft(Glove,{{-4,J*2.35-2.35,2.75,.14,.12},{0,J*2.35-2.35,3.04,.18,.16},{4,J*2.35-2.35,2.47,.15,.13}},0x716b63,Hide);
 for(int I=0;I<4;I++){
  double L=I==0?.79:I==2?1.04:.94;
  auto* Base=Knuckles[I]=Node(Glove,{4.35,-3.45+I*2.27,0});
  Base->SetRelativeScale3D(FVector(L,L,L));
  Loft(Base,{{0,0,0,1.2,1.65},{1.45,0,0,1.21,1.57},{3.3,0,0,1.04,1.2},{4.25,0,0,.91,1.1}},0x383432,Hide);
  Joint[I]=Node(Base,{3.55,0,0});
  Loft(Joint[I],{{-.6,0,0,.92,1.13},{.3,0,0,1.11,1.24},{1,0,0,1,1.08},{2.6,0,.24,.97,1.02},{3.7,0,.55,.88,.93},{4.37,0,.75,.49,.6},{4.51,0,.79,.18,.2}},0x35312f,Hide);
 }
 Thumb=Node(Glove,{-2,3.2,.4});
 Loft(Thumb,{{0,0,0,1.5,1.8},{2,0,0,2,2.24},{4,0,.5,1.68,1.86},{6,0,.56,1.43,1.58},{8,0,.5,1.31,1.42},{9,0,.41,.42,.6}},0x45413c,Hide);
 Loft(Gun,{{-28,8,-14,7,7},{-23,6,-11,6.9,6.6},{-19,4,-8,6,6},{-16,3,-6,5,4.8}},0x423e39,Hide);
 Loft(Gun,{{-18,3,-6,4.7,4.5},{-15,2,-5,4.8,4.1},{-11,1,-4,4.6,3.8},{-8,0,-4,3.3,3}},0x3d3935,Hide);
}

void AFrostPawn::Grip(float D,double Reach,double Lift){
 FVector Wrist=Glove->GetRelativeTransform().TransformPosition({-7,0,0});
 FVector Start(7,-22,-35);
 FVector Axis=Wrist-Start;
 Sleeve->SetRelativeLocation(Start);
 Sleeve->SetRelativeRotation(Axis.Rotation());
 Sleeve->SetRelativeScale3D({Axis.Size()/30,1,1});
 for(int I=0;I<4;I++){
  double Flex=Lift>0?(I>1?.26:.87):Game.Open?.53:1-Reach*.89;
  auto Fold=[D](USceneComponent* Part,double PitchAngle,double Spread){
   Part->SetRelativeRotation(FMath::RInterpTo(Part->GetRelativeRotation(),FRotator(PitchAngle,Spread,0),D,18));
  };
  Fold(Knuckles[I],Flex*(33+I*3),Reach*(I-2)*5);
  Fold(Joint[I],Flex*65,0);
 }
 Thumb->SetRelativeRotation({37+Lift*4-Reach*19,18+Reach*18,0});
}
