#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "HudState.h"
#include "UI/TitleState.h"
#include "CoopState.h"
#include "Frost.generated.h"
class USoundWaveProcedural;
class UAudioComponent;

class UCameraComponent;
class UProceduralMeshComponent;
class UDirectionalLightComponent;
class UFrostlineWidget;
struct FFrostEnemy {
 bool Icy=false;
 double Scale()const{return Icy?1.12:1.;}
 USceneComponent* Root=nullptr;
 UProceduralMeshComponent* Model=nullptr;
 FVector Goal=FVector::ZeroVector;
 float Memory=0,Attack=1,Health=100,Walk=0;
 int Frame=-1;
};
struct FWinterDoor {
 USceneComponent* Pivot;
 FVector Center;
 int Side;
 float Fraction=0;
 bool Open=false;
 double Width=172,Height=236;
};
struct FFrostItem {USceneComponent* Root; int Kind; float Fuel;};
UCLASS()
class AFrostMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AFrostMode();
 UFUNCTION(BlueprintCallable,Category="Terrain")
 static bool BuildValley(UWorld* World,UMaterialInterface* Material,float Range,float Base);
};
class AFrostPawn;
struct FCompositeFont;

UCLASS()
class AFrostHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void BeginPlay() override;
 virtual void DrawHUD() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(Transient)
 TObjectPtr<UFrostlineWidget> Overlay;
 void Dial(class AFrostPawn* P,float ScreenWidth);

private:
    void DrawTitle(AFrostPawn& Player);
    void PaintTitle();
    void TitleBackground();
    void TitleDossier(float Alpha, float Offset);
    void TitleLabel(const FString& Label, float X, float Y, float Size, FLinearColor Color, bool Heavy = false,
                    bool Digits = false);
    void TitleBox(float X, float Y, float W, float H, FLinearColor Tint);
    void InitTitleAudio();
    void PumpTitleAudio();
    void StopTitleAudio();
    void PlayTitleCue(Winter::Cue Sound);
    void TitleCommand(Winter::Cue Sound, AFrostPawn& Player);
    void TitleInput(APlayerController& PC, AFrostPawn& Player);
    void AdjustOption(int Row, float Amount, AFrostPawn& Player);
#if !UE_BUILD_SHIPPING
    void CheckMenu(AFrostPawn& Player);
    int32 MenuFrame = INDEX_NONE;
#endif
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Checkpoint;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> DossierAtlas;
    int LastDistrictBlock = -2;
    float LocationNotice = 0.f;
    TSharedPtr<const FCompositeFont> LogoFont, MenuUIFont, MenuMonoFont;
    UPROPERTY(Transient)
    TObjectPtr<USoundWaveProcedural> Theme;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> MusicPlayer;
    TArray<uint8> ThemeSamples;
    int32 ThemePosition = 0;
    Winter::TitleState Title;
    float Options[4] = {.65f, .8f, 1.f, 0.f};
    float TitleTime = 0, PageTime = 0, RowPosition = 0, CloseTime = 0;
    float UnitX = 0, UnitY = 0, TitleScale = 1, BackdropX = 0, BackdropY = 0, BackdropW = 0, BackdropH = 0;
    float LastMouseX = -100, LastMouseY = -100;
    bool InitializedTitle = false, Closing = false, Quitting = false, BackHover = false;
    int DragRow = INDEX_NONE;

 void BuildMasks();
 void DrawAtmosphere(const AFrostPawn& Player);
 void DrawExposure(const Winter::HudState& State, float HitFlash, float Seconds);
 void DrawVitals(const Winter::HudState& State);
 void DrawRounds(const Winter::HudState& State);
 void DrawPrompts(const AFrostPawn& Player);
 void DrawInventory(const FWinterRules& Game);
 void DrawMenu(const AFrostPawn& Player);
 void DrawFrameRate(bool Visible);
 void TextAt(const FString& Value, float X, float Y, float Points,
             FLinearColor Color, bool Center = false, bool Condensed = false);
 void Icon(FName Name, float X, float Y, float W, float H,
           FLinearColor Tint = FLinearColor::White, float Fill = 1.f);
#if !UE_BUILD_SHIPPING
 bool DrawCapture();
 int32 CaptureIndex = INDEX_NONE;
#endif

 UPROPERTY(Transient)
 TMap<FName,TObjectPtr<UTexture2D>> HudIcons;
 UPROPERTY(Transient)
 TObjectPtr<UTexture2D> Vapor;
 UPROPERTY(Transient)
 TObjectPtr<UTexture2D> IceMask;
 UPROPERTY(Transient)
 TObjectPtr<UTexture2D> InjuryMask;
 TSharedPtr<const FCompositeFont> Gauge;
 Winter::HudExposure Exposure;
 float Unit = 1.f;
 double SampleStart = 0;
 int32 SampleFrames = 0, DisplayedFPS = -1;
};
UCLASS()
class AFrostPawn : public APawn {
 GENERATED_BODY()
public:
 AFrostPawn();
 virtual void BeginPlay() override;
 virtual void Tick(float D) override;
 FWinterRules Game;
 bool AtTitle=false,StartRequested=false;
 void EnterDistrict();
 void RequestNewGame(){StartRequested=true;}
 bool Coop=false, ResumeCoop=false, HasCache=false, Joined=false;
 float RescueLeft=0, SyncTime=0, LastPacket=0;
 int32 Pressed=0, Held=0;
 FString Member;
 FCoopWorld Session;
 TWeakObjectPtr<AFrostPawn> Leader;
 AFrostPawn& DistrictOwner(){return Leader.IsValid()?*Leader.Get():*this;}
 TArray<USceneComponent*> PackModels;
 USceneComponent* Marker=nullptr;
 bool HasSession() const;
 bool SaveSession();
 void InitSession();
 void RestoreDistrict();
 void CoopCheck();
 void StartCoop(bool Resume);
 bool CoopTick(float D,APlayerController* PC);
 void RescueStep(float D);
 bool RescueAction(bool Use);
 void RefreshPacks();
 void Capture(FCoopMember& Out) const;
 void RestoreMember(const FCoopMember& Data);
 void EndPlay(const EEndPlayReason::Type Reason) override;
 UFUNCTION(Server,Reliable) void ServerJoin(FGuid Key);
 UFUNCTION(Server,Unreliable) void ServerMove(int32 Buttons,float Heading,float AimPitch);
 UFUNCTION(Server,Reliable) void ServerAction(int32 Buttons);
 UFUNCTION(Client,Reliable) void ClientReady(bool Cache);
 UFUNCTION(Client,Unreliable) void ClientSync(const TArray<uint8>& Bytes);
 UFUNCTION(NetMulticast,Unreliable) void MulticastPose(bool Fallen);
 bool RemoteKey(FKey Key,bool Tap) const;
 void ApplyPreferences(float Master,float Mouse,float Tape);
 float GetVolume()const{return Volume;}
 float GetSensitivity()const{return Sensitivity;}
 float GetTapeMix()const{return VHS;}
 bool Menu=false,Low=false,CheckRun=false,InputReady=false;
 bool Friendly=true,HudCheck=false;
 bool UseFrostline=false,ShowFPS=false,PinCritical=true,Inspect=false;
 float HudScale=1,WatchBlend=0,CheckUntil=-1;
 USceneComponent* Watch=nullptr;
 void MakeWatch();
 TArray<FWinterDoor> Doors;
 struct FMillGate {
  USceneComponent* Panel;
  FVector Center;
  bool Open=false;
  float Slide=0;
 };
 TArray<FMillGate> MillGates;
 USceneComponent *Sidearm=nullptr,*Slide=nullptr,*Mag=nullptr,*SmokeStick=nullptr,*Spark=nullptr,*MovingItem=nullptr;
 struct FDrop{FVector P,V;float Life;};
 TArray<FDrop> Spray;
 FVector PickupSize=FVector::OneVector;
 USceneComponent *Hammers[2]={};
 FVector PickupStart=FVector::ZeroVector;
 float Smoking=0,Pickup=0;
 void Equipment();
 struct FSlice {double X,Y,Z,Width,Height;};
 UPROPERTY(Transient)
 TMap<FName,TObjectPtr<UTexture2D>> DetailMaps;
 UMaterialInstanceDynamic* Finish(UPrimitiveComponent* Mesh,uint32 Tint,FName Map,float Rough,float U=1,float V=1);
 USceneComponent* Loft(USceneComponent* Parent,std::initializer_list<FSlice> Path,uint32 Tint,FName Map,double Power=.75,float Rough=.65f);
 void Handset(); void LoadRomero(); float Motion[3][111][7]={}; float ShotAge=5; int ShotSide=0;
 void Grip(float D,double Reach,double Lift);
 USceneComponent *Sleeve=nullptr,*Knuckles[4]={},*Joint[4]={},*Tips[4]={},*Thumb=nullptr;
 float Sight=0,Bend=0,Gait=0,Stride=0;
 void Animate(float D,bool Aim,float Kick);
 void DoorStep(float D);
 bool UseDoor(bool Tap);
 void Splat(FVector Point,FVector Direction);
 float VHS=0,NoticeTime=0;
 FString Notice;
 USceneComponent *LongGun=nullptr,*Glove=nullptr,*Shell=nullptr;
 void Notify(const FString& Message){Notice=Message;NoticeTime=3;}
 void Car(FVector A,uint32 Color);
 void Cabin(FVector A,int H,uint32 Color,int Type);
 void MakeRifle(USceneComponent* Parent);
 void VerifyWorld();
 bool Indoors(FVector P)const;
 int CheckStage=0;
 float Volume=.65f,Sensitivity=1,Pitch=0,Yaw=0,Foot=0,Hit=0,Burn=0;
 FString Hint;
 UCameraComponent* Eye=nullptr;
 USceneComponent *WorldRoot=nullptr,*Gun=nullptr,*Barrels=nullptr,*Cases[2]={},*Flare=nullptr;
 UDirectionalLightComponent* Sun=nullptr;
 TArray<FVector> CabinBases;
 TArray<FBox> Blocks;
 TArray<FFrostEnemy> Enemies;
 TArray<FFrostItem> Items;
 USceneComponent* Dressing=nullptr;
 UProceduralMeshComponent* Coat=nullptr;
 bool FreeFlight=false;
 FVector FlightStart=FVector::ZeroVector;
 FVector Travel=FVector::ZeroVector;
 Winter::Jump JumpMotion;
 float ViewAngle=164;
 USceneComponent* Node(USceneComponent* Parent,FVector Loc);
 UStaticMeshComponent* Piece(USceneComponent* Parent,FVector Loc,FVector Size,uint32 RGB,int Shape=0);
 void Outfit();
 void PoseEnemy(FFrostEnemy& E,int Index);
 void City();
 void Valley();
 void WinterPass();
 void BuildBypass();
 static bool OnBypass(double X,double Y,double Margin);
 static void EnableSnow(UPrimitiveComponent* Surface);
 float SnowHeight(FVector At,float Base)const;
 USceneComponent* PassArm=nullptr;
 bool PassOpen=false;
 float PassLift=0;
 void FactoryHall();
 float Terrain(double X,double Y)const;
 bool Crossing(double X,double Y)const;
 TArray<uint8> Relief;
 TMap<FIntPoint,TArray<FBox>> PineCells;
 float OutdoorTemp=-37;
 class UExponentialHeightFogComponent* ValleyFog=nullptr;
 void Outskirts();
 TArray<FVector> Ruins;
 TArray<FVector> StreetTrees;
 void SpawnMob(FVector Pos,bool Icy=false);
 void FirePit(FVector Pos,bool Stove);
 void Noise(float Radius);
 void Shoot();
 void Sound(float Hz,float Seconds,bool Blast=false);
 bool Clear(FVector A,FVector B,float Pad=0)const;
 void InputStep(float D,APlayerController* PC);
 void UpdateEnemies(float D);
};
