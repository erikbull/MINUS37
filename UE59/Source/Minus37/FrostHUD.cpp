#include "Frost.h"
#include "HudState.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

void AFrostHUD::BeginPlay(){
 Super::BeginPlay();
 const FString Dir=FPaths::ProjectContentDir()/TEXT("Runtime/HUD");
 for(const TCHAR* Name : {TEXT("Cold"),TEXT("Health_fill"),TEXT("Health_track"),TEXT("Health_low"),TEXT("Round_full"),TEXT("Round_empty")}){
  const FString Path=Dir/(FString(Name)+TEXT(".png"));
  HudIcons.Add(FName(Name),FImageUtils::ImportFileAsTexture2D(Path));
 }
}

void AFrostHUD::DrawHUD(){
 Super::DrawHUD();
 auto* P=Cast<AFrostPawn>(GetOwningPawn());if(!P||!Canvas)return;
 const auto& G=P->Game;float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Clamp(W/1250.f,.75f,1.8f);
 FLinearColor Ink(.012f,.012f,.011f,.60f),White(.91f,.89f,.83f),Gold(.76f,.62f,.42f);
 auto Text=[&](FString T,float X,float Y,float Scale,FLinearColor C){DrawText(T,C,X,Y,nullptr,S*Scale,false);};
 if(P->Smoking>0&&P->Smoking<2.8f){
  if(!Vapor){
   TArray64<uint8> Pixels;
   for(int Y=0;Y<128;Y++)for(int X=0;X<128;X++){
    FVector2D V((X-63.5)/64.,(Y-63.5)/64.);
    double Edge=FMath::Max(0.,1.-V.SizeSquared());
    double Detail=.55+.34*FMath::PerlinNoise2D(V*5)+.2*FMath::PerlinNoise2D(V*13);
    Pixels.Append({255,255,255,uint8(245*Edge*Edge*Detail)});
   }
   Vapor=UTexture2D::CreateTransient(128,128,PF_B8G8R8A8,NAME_None,Pixels);
   Vapor->UpdateResource();
  }
  for(int I=0;I<28;I++){
   float A=(2.8f-P->Smoking)-I*.04f;
   if(A<=0||A>=1.55f)continue;
   float X=W*(.48f+.08f*A+.023f*FMath::Sin(A*6+I*.39f));
   float Y=H*(.8f-.41f*A);
   float Radius=H*(.032f+A*.095f);
   DrawTexture(Vapor,X-Radius,Y-Radius,2*Radius,2*Radius,0,0,1,1,
    FLinearColor(.72f,.81f,.87f,.11f*FMath::Sin(A*2)),BLEND_Translucent,1,false,I*79+A*61,FVector2D(.5,.5));
  }
 }
 if(P->Hit>0)DrawRect(FLinearColor(.62f,.01f,.012f,P->Hit*.55f),0,0,W,H);

 if(P->VHS>0){
  for(int Y=0;Y<H;Y+=4)DrawRect(FLinearColor(0,0,.03f,P->VHS*.016f),0,Y,W,1);

 }
 if(!G.Bag && !P->Menu && G.Hp>0){
  const Winter::HudState State(G);
  const float U=FMath::Max(.75f,FMath::Min(W/1920.f,H/1080.f));
  const float Left=64*U, Right=W-Left, Y=H-80*U;
  const FLinearColor Ice(.60f,.84f,1), Red(1,.26f,.24f);
  auto Icon=[&](FName Name,float X,float Top,float Width,float Height,FLinearColor Fallback,float Fraction=1.f){
   if(Fraction<=0)return;
   if(auto* Tex=HudIcons.FindRef(Name).Get()){
    DrawTexture(Tex,X+U,Top+U,Width*Fraction,Height,0,0,Fraction,1,FLinearColor(0,0,0,.8f));
    DrawTexture(Tex,X,Top,Width*Fraction,Height,0,0,Fraction,1);
   }else DrawRect(Fallback,X,Top,Width*Fraction,Height);
  };
  auto Label=[&](const FString& T,float X,float Top,FLinearColor Color,float Align=0.f){
   if(T.IsEmpty())return;
   float Tw=0,Th=0;
   GetTextSize(T,Tw,Th,nullptr,S*1.1f);
   X-=Tw*Align;
   Text(T,X+1,Top+1,1.1f,FLinearColor::Black);
   Text(T,X,Top,1.1f,Color);
  };
  if(State.Cold)Icon(TEXT("Cold"),Left,Y,24*U,24*U,Ice);
  const float BarX=Left+40*U;
  Icon(TEXT("Health_track"),BarX,Y+10.5f*U,96*U,3*U,Ink);
  Icon(State.Critical?TEXT("Health_low"):TEXT("Health_fill"),BarX,Y+10.5f*U,96*U,3*U,State.Critical?Red:White,State.Health);
  if(State.Critical)Label(FString::Printf(TEXT("Здоровье %.0f"),FMath::CeilToFloat(G.Hp)),BarX,Y-26*S,Red);
  for(int I=0; I<State.Capacity; ++I){
   const float X=Right-(8+14*(State.Capacity-1-I))*U;
   Icon(State.Loaded[I]?TEXT("Round_full"):TEXT("Round_empty"),X,Y,8*U,24*U,State.Loaded[I]?White:Ink);
  }
  Label(FString::Printf(TEXT("%s %d"),G.Pistol?TEXT("Магазины"):TEXT("Запас"),State.Reserve),Right,Y-26*S,White,1);
  if(G.Reload>0)Label(TEXT("Перезарядка…"),W/2,Y,Gold,.5f);
  if(P->Low)Label(TEXT("Тихий шаг"),W/2,H*.60f,White,.5f);
  Label(P->Hint,W/2,H*.55f,Gold,.5f);
  if(P->NoticeTime>0)Label(P->Notice,W/2,H*.69f,Gold,.5f);
  DrawRect(White,W/2-2,H/2-2,4,4);
  float WarningY=Y-52*S;
  auto Warn=[&](const FString& T,FLinearColor Color){
   Label(T,Left,WarningY,Color);
   WarningY-=24*S;
  };
  if(G.Frostbite>0)Warn(FString::Printf(TEXT("Обморожение %.0f%%"),FMath::CeilToFloat(G.Frostbite)),Ice);
  if(G.Heat<=30)Warn(FString::Printf(TEXT("Тепло %.0f"),G.Heat),Ice);
  if(G.Full<=20)Warn(TEXT("Голод"),Gold);
  if(G.Virus>0)Warn(FString::Printf(TEXT("Вирус %.0f%%"),FMath::CeilToFloat(G.Virus)),Red);
  if(G.Withdrawal)Warn(TEXT("Ломка • раздражение"),Gold);
  else if(G.Urge>0)Warn(TEXT("Тяга"),Gold);
 }else if(G.Bag){
  const int Minutes=(960+int(G.Time))%1440;
  DrawRect(Ink,18,18,347*S,134*S);
  Text(FString::Printf(TEXT("−37 °C    /    %02d:%02d"),Minutes/60,Minutes%60),28,24,1.2f,Gold);
  Text(FString::Printf(TEXT("Здоровье %.0f    Тепло %.0f    Еда %.0f"),G.Hp,G.Heat,G.Full),28,24+26*S,1.05f,White);
  Text(FString::Printf(TEXT("Вирус %.0f%%    Тяга %.0f%%    Обморожение %.0f%%"),G.Virus,G.Urge,G.Frostbite),28,24+51*S,1.f,White);
  Text(TEXT("R  Перезарядить    G  Огонь    Esc  Пауза"),28,24+76*S,1.f,Gold);
  if(G.Withdrawal)Text(TEXT("Ломка • раздражение"),28,24+101*S,1.f,Gold);
  const float Panel=W*.68f;
  DrawRect(Ink,Panel-248*S,H/2-94*S,496*S,188*S);
  Text(TEXT("КАРМАНЫ    /    Мышь — осмотр"),Panel-220*S,H/2-78*S,1.55f,Gold);
  Text(FString::Printf(TEXT("Дрова %d     Зажигалки %d     Патроны %d"),G.Wood,G.Lighters,G.Ammo),Panel-220*S,H/2-32*S,1.2f,White);
  Text(FString::Printf(TEXT("Еда %d [Q]    Вакцины %d [V]    Сигареты %d [C]"),G.Food,G.Med,G.Cigs),Panel-220*S,H/2,1.1f,White);
  Text(FString::Printf(TEXT("B  Вакцина   •   набор %d   сыворотка %d    /    винт. %d"),G.Kit,G.Serum,G.Rounds),Panel-220*S,H/2+23*S,1.f,Gold);
  Text(FString::Printf(TEXT("Магазины пистолета %d   ·   Tab  Закрыть"),G.Mags),Panel-220*S,H/2+45*S,1.2f,Gold);
 }
 if(P->Menu||G.Hp<=0){
  DrawRect(Ink,0,0,W,H);float X=W/2-212*S,Y=H/2-110*S;
  Text(P->Menu?TEXT("MINUS 37    /    ПАУЗА"):TEXT("ВЫ ПОГИБЛИ"),X,Y,2,Gold);
  if(P->Menu){
   Text(FString::Printf(TEXT("Громкость     ←  %d%%  →"),FMath::RoundToInt(P->Volume*100)),X,Y+66*S,1.4f,White);
   Text(FString::Printf(TEXT("Мышь              ↓  %d%%  ↑"),FMath::RoundToInt(P->Sensitivity*100)),X,Y+105*S,1.4f,White);
   Text(FString::Printf(TEXT("VHS   PgUp / PgDn   %d%%"),FMath::RoundToInt(P->VHS*100)),X,Y+137*S,1.1f,White);
   Text(TEXT("F8    Показать / скрыть FPS"),X,Y+167*S,1.1f,White);
   Text(TEXT("Esc / P    Продолжить      Alt+F4    Выход"),X,Y+197*S,1.1f,Gold);
  }else Text(TEXT("R    Начать заново"),X,Y+68*S,1.4f,White);
 }
 // Use real frame intervals, independent of the simulation's delta clamp.
 const double Now=FPlatformTime::Seconds();
 if(SampleStart==0)SampleStart=Now;
 else ++SampleFrames;
 if(Now-SampleStart>=.5){
  DisplayedFPS=FMath::RoundToInt(SampleFrames/(Now-SampleStart));
  SampleStart=Now;
  SampleFrames=0;
 }
 if(P->ShowFPS){
  const FString Label=DisplayedFPS<0?TEXT("— FPS"):FString::Printf(TEXT("%d FPS"),DisplayedFPS);
  float Width=0,Height=0;
  GetTextSize(Label,Width,Height,nullptr,1.2f*S);
  DrawRect(Ink,W-18-Width-20*S,18,Width+20*S,Height+12*S);
  Text(Label,W-18-Width-10*S,18+6*S,1.2f,White);
 }
}
