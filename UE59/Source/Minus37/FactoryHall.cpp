#include "Frost.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"

void AFrostPawn::FactoryHall(){
 const FVector Origin(91000,-119000,0);
 auto* Root=Node(WorldRoot,Origin);
 TMap<FString,UInstancedStaticMeshComponent*> Groups;
 // Align by imported bounds, including any baked GLB scene offsets.
 auto Part=[&](const TCHAR* Name,FVector Center,FVector Size,bool Clean=false){
  const TCHAR* FinishName=Clean?TEXT("Clean"):TEXT("Derelict");
  const FString Path=FString::Printf(TEXT("/Game/FactoryHallSampler/%s/SKC-Shop_B07-SAMPLER_%s/StaticMeshes/%s"),FinishName,FinishName,Name);
  auto*& Group=Groups.FindOrAdd(Path);
  if(!Group){
   auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
   if(!Asset){UE_LOG(LogTemp,Error,TEXT("Mill missing %s"),*Path);return;}
   Group=NewObject<UInstancedStaticMeshComponent>(this);
   Group->SetupAttachment(Root);
   Group->SetStaticMesh(Asset);
   Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Group->RegisterComponent();
  }
  const FBox Bounds=Group->GetStaticMesh()->GetBoundingBox();
  const FVector Extent=Bounds.GetSize();
  const bool Rotate=(Extent.X>Extent.Y)!=(Size.X>Size.Y);
  const FRotator Rotation(0,Rotate?90.:0.,0);
  const FVector Scale=(Rotate?FVector(Size.Y,Size.X,Size.Z):Size)/Extent;
  Group->AddInstance(FTransform(Rotation,Center-Rotation.RotateVector(Bounds.GetCenter()*Scale),Scale));
 };
 auto Solid=[&](FVector Center,FVector Size){
  Blocks.Add(FBox(Origin+Center-Size*.5,Origin+Center+Size*.5));
 };
 auto StaticProp=[&](const FString& Path,FVector Location,double Angle){
  auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
  if(!Asset)return;
  auto* Prop=NewObject<UStaticMeshComponent>(this);
  Prop->SetupAttachment(Root);
  Prop->SetStaticMesh(Asset);
  Prop->SetRelativeLocationAndRotation(Location,FRotator(0,Angle,0));
  Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Prop->RegisterComponent();
 };
 auto Tool=[&](FString Model,FVector Position,std::initializer_list<const TCHAR*> Suffixes){
  for(auto Suffix:Suffixes)
   StaticProp(TEXT("/Game/MillTools/")+Model+TEXT("/")+Model+TEXT("/StaticMeshes/")+Model+Suffix,Position,0);
 };
 FRandomStream Damage(3709);
 for(int Row:{-1,1})for(int Bay=-4;Bay<=4;Bay++){
  if(!Bay)continue;
  const FVector Bench(Bay*1080.-360,Row*1000.,0);
  Piece(Root,Bench+FVector(0,0,85),{190,96,10},0x785641);
  Solid(Bench+FVector(0,0,45),{190,96,90});
  for(int I:{-1,1})for(int J:{-1,1})
   Piece(Root,Bench+FVector(I*81.,J*38.,40),{9,9,80},0x363936);
  if((Bay+Row)%3)
   Tool(TEXT("old_drill_press"),Bench+FVector(-30,0,90),{TEXT(""),TEXT("_cable")});
  else
   Tool(TEXT("drill_press_01"),Bench+FVector(-30,0,90),{TEXT(""),TEXT("_plug"),TEXT("_plate"),TEXT("_limiter"),TEXT("_lid"),TEXT("_handle"),TEXT("_gear_b"),TEXT("_gear_a"),TEXT("_catch"),TEXT("_button_b"),TEXT("_button_a"),TEXT("_bit"),TEXT("_belt")});
  Tool(TEXT("metal_toolbox"),Bench+FVector(43,0,90),{TEXT(""),TEXT("_tray"),TEXT("_lid"),TEXT("_handle"),TEXT("_handle_latch_l"),TEXT("_handle_latch_r")});
  if(Bay%2){
   StaticProp(TEXT("/Game/Scene_Warehouse/Assets/MS/3D/Urb_Roa_Debris_Concrete_Damaged_04/SM_Urb_Roa_Debris_Concrete_Damaged_04"),Bench+FVector(92,-Row*148.,3),Damage.FRandRange(0,360));
   FVector Drum=Bench+FVector(-175,84,2);
   StaticProp(TEXT("/Game/Scene_Warehouse/Assets/MS/3D/Ind_Aba_Storage_Barrel_Metal_Buckled_01/SM_Ind_Aba_Storage_Barrel_Metal_Buckled_01"),Drum,Damage.FRandRange(0,360));
   Solid(Drum+FVector(0,0,40),{62,62,80});
   for(int Board=0;Board<6;Board++){
    FVector Offset(Damage.FRandRange(-120,120),Row*Damage.FRandRange(87,230),4+Board*.9);
    Piece(Root,Bench+Offset,{Damage.FRandRange(45,180),12,3},0x785641)->SetRelativeRotation({0,Damage.FRandRange(-68,68),0});
   }
  }
 }
 auto Panel=[&](FVector Base,FVector Span,bool Clean){
  Part(TEXT("001_Slab"),Base+FVector(0,0,302.5),Span+FVector(0,0,575),Clean);
  Part(TEXT("001_Plinth"),Base+FVector(0,0,7.5),Span+FVector(0,0,15),Clean);
  Part(TEXT("001_Cap"),Base+FVector(0,0,595),Span+FVector(0,0,10),Clean);
 };
 for(int Side:{-1,1}){
  for(int I=-16;I<=16;I++){
   if(!I)continue;
   const double Bay=5790./16;
   Panel({FMath::Sign(I)*(180+(FMath::Abs(I)-.5)*Bay),Side*3235.,0},{Bay,30,0},I%7==0);
  }
  for(int Half:{-1,1})Solid({Half*3075.,Side*3235.,300},{5790,30,600});
  for(int I=0;I<18;I++)Panel({Side*5985.,(I-8.5)*6500/18,0},{30,6500./18,0},false);
  Solid({Side*5985.,0,300},{30,6500,600});
  Piece(Root,{0,Side*3235.,526},{360,32,148},0x495456);
  Solid({0,Side*3235.,526},{360,32,148});
  for(int J:{-1,1}){
   Piece(Root,{J*195.,Side*3250.,223},{30,54,446},0xad6524);
   for(int Band=0;Band<4;Band++)
    Piece(Root,{J*195.,Side*3278.,28+Band*43.},{30,3,18},0x242523);
   Piece(Root,{J*289.,Side*3370.,54},{21,21,108},0xce8c32,2);
   Solid({J*289.,Side*3370.,54},{21,21,108});
  }
  Piece(Root,{0,Side*3330.,463},{560,180,15},0x374048);
  Piece(Root,{0,Side*3330.,478},{564,184,15},0xdbebf1);
  auto* EntryLight=NewObject<UPointLightComponent>(this);
  EntryLight->SetupAttachment(Root);
  EntryLight->SetRelativeLocation({0,Side*3330.,408});
  EntryLight->SetLightColor({1,.59f,.27f});
  EntryLight->SetIntensity(36000);
  EntryLight->SetAttenuationRadius(1040);
  EntryLight->SetCastShadows(false);
  EntryLight->RegisterComponent();
  const FVector GatePos(0,Side*3290.,0);
  auto* PanelRoot=Node(Root,GatePos);
  MillGates.Add({PanelRoot,Origin+GatePos});
  Piece(PanelRoot,{0,0,222},{360,12,444},0x495954);
  for(int Rib=-8;Rib<=8;Rib++)
   Piece(PanelRoot,{Rib*21.,0,222},{5,17,442},0x34433f);
  for(int Z:{12,157,302,433})
   Piece(PanelRoot,{0,0,double(Z)},{360,22,14},0x703e26);
  Piece(Root,{188,Side*3290.,451},{762,32,14},0x292625);
 }
 for(int I=-16;I<=16;I++)for(int J=0;J<18;J++){
  Part(TEXT("008_Plain_Slab"),{I*360.,(J-8.5)*6500/18,-8},{360,6500./18,20},FMath::Abs(I)<2);
 }
 Piece(Root,{0,0,612},{12024,6524,24},0x394147);
 Piece(Root,{0,0,637},{12032,6532,26},0xd4e1eb);
 Solid({0,0,612},{12000,6500,24});
 for(int I=-5;I<5;I++){
  const double X=(I+.5)*1080.;
  Piece(Root,{X,0,568},{42,6440,56},0x423c35);
  for(int Side:{-1,1}){
   const FVector Post(X,Side*1400.,270);
   Piece(Root,Post,{32,42,540},0x544238);
   Solid(Post,{32,42,540});
   Piece(Root,Post-FVector(0,0,215),{48,56,110},0xbf772d);
   Piece(Root,{X,Side*730.,498},{180,38,12},0xe7dcbc);
   if(I!=-3 && I!=3){
    auto* Light=NewObject<UPointLightComponent>(this);
    Light->SetupAttachment(Root);
    Light->SetRelativeLocation({X,Side*730.,465});
    Light->SetLightColor(Side>0?FLinearColor(1,.64f,.34f):FLinearColor(.61f,.78f,1));
    Light->SetIntensity(I%3?49000:23500);Light->SetAttenuationRadius(2020);
    Light->SetCastShadows(false);Light->RegisterComponent();
   }
   for(int Row=0;Row<3;Row++){
    FVector P(X+Row*105.,Side*1920.,0);
    Part(TEXT("016_Body"),P+FVector(0,0,107),{80,33,194});
    Part(TEXT("016_Door"),P+FVector(0,-18,107),{80,8,194});
    Part(TEXT("016_Fittings"),P+FVector(0,0,207),{44,4,6});
    Part(TEXT("016_Plinth"),P+FVector(0,0,5),{76,34,10});
    Solid(P+FVector(0,0,105),{80,44,210});
   }
  }
 }
 for(int Side:{-1,1}){
  Piece(Root,{Side*170.,0,2.4},{9,6420,.5},0xb68537);
  const double Lane=Side*2450.;
  for(int Bay=-8;Bay<8;Bay++){
   const double X=Bay*360.+180;
   Part(TEXT("010_Deck"),{X,Lane,254.5},{360,160,3});
   Part(TEXT("010_Stringers"),{X,Lane,248},{360,160,14});
   Part(TEXT("010_Rails"),{X,Lane,309},{360,166,113});
   for(int Edge:{-1,1}){
    Piece(Root,{X,Lane+Edge*78,125},{18,10,250},0x474137);
    Piece(Root,{X,Lane+Edge*78,125},{420,8,10},0x544536)->SetRelativeRotation({31.*Edge,0,0});
   }
  }
  for(int Edge:{-1,1}){
   Solid({0,Lane+Edge*80,307},{6720,6,114});
   for(int End:{-1,1}){
    Piece(Root,{End*3120.,Lane+Edge*78,226},{544,6,6},0xb07427,2)->SetRelativeRotation({End*62.,0,0});
    for(int Step=0;Step<16;Step++){
     const double X=End*(3345.-30*Step);
     if(Edge==1)Piece(Root,{X,Lane,Step*16.+12},{31,160,8},0x554d42);
     if(Step%3==0)Piece(Root,{X,Lane+Edge*78,Step*16.+59},{6,6,112},0x785633,2);
    }
   }
  }
  for(int Bay=-4;Bay<=4;Bay++){
   if(!Bay)continue;
   const FVector Base(Bay*1080.,Side*1000.,0);
   Solid(Base+FVector(0,0,91),{414,176,182});
   // Machine bed, spindle head, chuck, carriage and feed wheels.
   Piece(Root,Base+FVector(0,0,86),{410,162,28},0x39463d);
   for(int End:{-1,1}){
    Piece(Root,Base+FVector(End*150.,0,39),{92,150,78},0x283933);
    Piece(Root,Base+FVector(0,End*42.,104),{395,16,10},0x8c8375);
   }
   Piece(Root,Base+FVector(-147,0,149),{111,134,102},0x475e52);
   Piece(Root,Base+FVector(130,0,132),{68,106,65},0x526557);
   Piece(Root,Base+FVector(-80,0,155),{69,69,32},0x716351,2)->SetRelativeRotation({90,0,0});
   Piece(Root,Base+FVector(16,0,155),{22,22,187},0x825232,2)->SetRelativeRotation({90,0,0});
   for(int Wheel:{-145,125}){
    Piece(Root,Base+FVector(double(Wheel),-Side*78.,129),{38,38,10},0x913e27,2)->SetRelativeRotation({0,0,90});
    Piece(Root,Base+FVector(Wheel+12.,-Side*87.,129),{6,6,18},0x272923,2)->SetRelativeRotation({0,0,90});
   }
   FVector Rack(Bay*1080.,Side*1640.,0);
   Solid(Rack+FVector(0,0,143),{596,102,286});
   for(int Post:{-1,0,1})for(int Edge:{-1,1})
    Piece(Root,Rack+FVector(Post*292.,Edge*48.,143),{8,8,286},0x294351);
   for(int Level=0;Level<4;Level++){
    const double Z=14+Level*80.;
    Piece(Root,Rack+FVector(0,0,Z),{588,100,10},0x97552e);
    for(int Crate=-3;Crate<=3;Crate++){
     if((Crate+Bay+Level)%3==0)continue;
     auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Modular_Rural_Cabin/Meshes/Props/Wooden_Crate_1"));
     if(!Box)continue;
     const FBox Bounds=Box->GetBoundingBox();
     const double Scale=62./Bounds.GetSize().GetMax();
     auto* Item=NewObject<UStaticMeshComponent>(this);
     Item->SetupAttachment(Root);Item->SetStaticMesh(Box);
     Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
     Item->SetRelativeScale3D(FVector(Scale));
     Item->SetRelativeLocation(Rack+FVector(Crate*74.,0,Z+5+Bounds.GetExtent().Z*Scale)-Bounds.GetCenter()*Scale);
     Item->RegisterComponent();
    }
   }
  }
  Piece(Root,{0,Side*530.,2.4},{11880,9,.5},0xb68537);
  for(int J=0;J<3;J++){
   auto* Pipe=Piece(Root,{0,Side*(1490.+J*56),430},{40,40,11940},J?0x515e61:0x833e28,2);
   Pipe->SetRelativeRotation({90,0,0});
  }
 }
}
