#include "FrostlineWidget.h"
#include "Frost.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"

void AFrostHUD::EndPlay(const EEndPlayReason::Type Reason){
 if(Overlay){Overlay->RemoveFromParent();Overlay=nullptr;}
 StopTitleAudio();
 Super::EndPlay(Reason);
}
void UFrostlineWidget::NativeOnInitialized(){
 Super::NativeOnInitialized();
 WidgetTree->RootWidget=WidgetTree->ConstructWidget<UCanvasPanel>();
 SetVisibility(ESlateVisibility::HitTestInvisible);
 SetIsFocusable(false);
 ForceVolatile(true);
 for(const TCHAR* Name:{TEXT("cold"),TEXT("infection"),TEXT("hunger")}){
  FString Path=FString::Printf(TEXT("/Game/Minus37/UI/Frostline/Textures/%s.%s"),Name,Name);
  auto* Asset=LoadObject<UTexture2D>(nullptr,*Path);
  ensure(Asset);
  auto& Brush=Symbols.AddDefaulted_GetRef();
  Brush.SetResourceObject(Asset);Brush.DrawAs=ESlateBrushDrawType::Image;
 }
}
void UFrostlineWidget::Present(AFrostPawn& Owner){
 if(Previous.Get()!=&Owner){Previous=&Owner;State=FFrostlineState{};}
 const auto& G=Owner.Game;
 const bool Hidden=G.Bag||G.Hp<=0||Owner.Menu;
 auto Mode=Hidden?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible;
 if(GetVisibility()!=Mode)SetVisibility(Mode);
 Zoom=Owner.HudScale;
 if(!Owner.Menu&&State.LastTime!=G.Time)State.Advance(G,Owner.Inspect,Owner.PinCritical);
}
int32 UFrostlineWidget::NativePaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Cull,
 FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled)const{
 Layer=Super::NativePaint(Args,Geo,Cull,Out,Layer,Style,Enabled);
 if(!Previous.IsValid()||Symbols.Num()!=3)return Layer;
 const FVector2D Size=Geo.GetLocalSize();
 const double Scale=Size.Y/1080.*Zoom;
 if(Scale<=0)return Layer;
 const double W=Size.X/Scale,H=Size.Y/Scale;
 const auto* White=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
 const FLinearColor Ink=FLinearColor::FromSRGBColor(FColor(228,234,235));
 const FLinearColor Red=FLinearColor::FromSRGBColor(FColor(217,157,145));
 const FLinearColor Ice=FLinearColor::FromSRGBColor(FColor(185,210,223));
 auto Box=[&](double X,double Y,double Width,double Height,FLinearColor Color,float Opacity,const FSlateBrush* Brush){
  if(Opacity<=0||Width<=0)return;
  auto Paint=Geo.ToPaintGeometry(FVector2f(Width*Scale,Height*Scale),FSlateLayoutTransform(FVector2f(X*Scale,Y*Scale)));
  FSlateDrawElement::MakeBox(Out,++Layer,Paint,Brush,ESlateDrawEffect::None,Color.CopyWithNewOpacity(Opacity));
 };
 int Count=0;
 auto Icon=[&](int Id,float Opacity,FLinearColor Color){
  if(Opacity<=0||Count>=2)return;
  double X=48+42*Count++;
  Box(X+1,H-87,32,32,FLinearColor::Black,Opacity*.67f,&Symbols[Id]);
  Box(X,H-88,32,32,Color,Opacity,&Symbols[Id]);
 };
 Icon(0,State.ColdAlpha,Ice);Icon(1,State.VirusAlpha,Red);Icon(2,State.FoodAlpha,Ink);
 double X=48+Count*42+(Count?4:0);
 if(State.HPAlpha>0){
  Box(X,H-73,96,2,FLinearColor::Black,State.HPAlpha*.5f,White);
  Box(X,H-74,96,2,Ink,State.HPAlpha*.22f,White);
  Box(X,H-74,.96*FMath::Clamp(State.LastHP,0.f,100.f),2,State.LastHP<=25?Red:Ink,State.HPAlpha,White);
 }
 if(State.AmmoAlpha>0)for(int I=0;I<2;I++){
  double L=W-78+12*I,Y=H-82;
  int Round=I?State.Right:State.Left;
  auto Pip=[&](double U,double V,double A,double B,float Alpha){
   Box(L+U+1,Y+V+1,A,B,FLinearColor::Black,.55f*State.AmmoAlpha,White);
   Box(L+U,Y+V,A,B,Ink,Alpha*State.AmmoAlpha,White);
  };
  if(Round==1)Pip(0,0,5,20,1);
  else{
   Pip(0,0,5,1,.42f);Pip(0,19,5,1,.42f);
   Pip(0,1,1,18,.42f);Pip(4,1,1,18,.42f);
   if(Round==2)Pip(1,10,3,1,1);
  }
 }
 return Layer;
}
