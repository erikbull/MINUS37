#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AI/FrostEnemy.h"
#include "Interaction/WorldItem.h"
#include "Survival/Rules.h"
#include "World/WorldGeometry.h"
#include <initializer_list>
#include "FrostPawn.generated.h"

class UCameraComponent;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class UStaticMeshComponent;
class UTexture2D;

UCLASS()
class AFrostPawn : public APawn
{
    GENERATED_BODY()
public:
    AFrostPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float D) override;

    bool IsAtTitle() const { return AtTitle; }
    void RequestNewGame() { StartRequested = true; }
    void ApplyPreferences(float Master, float Mouse, float Tape);
    // Read-only state for the HUD. Player code has no UI dependency.
    const FWinterRules& GetGame() const { return Game; }
    bool IsCrouching() const { return Low; }
    bool ShouldShowFPS() const { return ShowFPS; }
    bool IsMenuOpen() const { return Menu; }
    float GetHitFlash() const { return Hit; }
    float GetNoticeTime() const { return NoticeTime; }
    const FString& GetHint() const { return Hint; }
    const FString& GetNotice() const { return Notice; }
    float GetVolume() const { return Volume; }
    float GetSensitivity() const { return Sensitivity; }
    float GetTapeMix() const { return VHS; }
    float GetSmokingTime() const { return Smoking; }

private:
    void EnterDistrict();
    bool StartRequested = false;
    bool AtTitle = false;
    FWinterRules Game;
    void AdvanceRules(float D, bool Hot);

    // Player input and feedback
    void InputStep(float D, APlayerController* PC);
    void MovePlayer(float D, APlayerController* PC);
    void UpdateView(float D, bool AimHeld);
    void Notify(const FString& Message)
    {
        Notice = Message;
        NoticeTime = 3;
    }
    void Sound(float Hz, float Seconds, bool Blast = false);
    UCameraComponent* Eye = nullptr;
    bool Menu = false, Low = false, InputReady = false, ShowFPS = true;
    float Volume = .65f, Sensitivity = 1, Pitch = 0, Yaw = 0, Foot = 0, Hit = 0;
    float VHS = 0, NoticeTime = 0;
    float Sight = 0, Bend = 0, Gait = 0, Stride = 0;
    float ViewAngle = 164;
    FVector Travel = FVector::ZeroVector;
    FString Hint, Notice;

    // World, atmosphere and lighting
    FWorldGeometry Geometry;
    USceneComponent* WorldRoot = nullptr;
    UDirectionalLightComponent* Sun = nullptr;
    void City();
    void PopulateItems(FRandomStream& Random);
    void Car(FVector A, uint32 Color);
    void Cabin(FVector A, int H, uint32 Color, int Type);
    void SetupLighting();
    void UpdateLighting();
    void UpdateSnow(FVector Origin) const;
    void UpdatePostProcess();

    // Interaction
    TArray<FFrostItem> Items;
    void Interact(FVector P, bool UsePressed, bool TendFirePressed);
    void PickUp(FFrostItem& Item);
    void DoorStep(float D);
    bool UseDoor(bool Tap);
    void FirePit(FVector Pos, bool Stove);
    bool UpdateFires(float D, FVector Origin);
    USceneComponent* MovingItem = nullptr;
    FVector PickupStart = FVector::ZeroVector, PickupSize = FVector::OneVector;
    float Smoking = 0, Pickup = 0;

    // Enemies and combat
    bool Friendly = true;
    TArray<FFrostEnemy> Enemies;
    void SpawnMob(FVector Pos, bool Icy = false);
    void PoseEnemy(FFrostEnemy& E, int Index);
    void Noise(float Radius);
    void UpdateEnemies(float D);
    void Shoot();
    struct FDrop
    {
        FVector P, V;
        float Life;
    };
    TArray<FDrop> Spray;
    void Splat(FVector Point, FVector Direction);
    void UpdateSpray(float D);

    // First-person rig and character preview
    void BuildViewModel();
    void MakeRifle(USceneComponent* Parent);
    void Equipment();
    void Handset();
    void Grip(float D, double Reach, double Lift);
    void Animate(float D, bool Aim, float Kick);
    void Outfit();
    USceneComponent *Sidearm = nullptr, *Slide = nullptr, *Mag = nullptr, *SmokeStick = nullptr, *Spark = nullptr;
    USceneComponent *Hammers[2] = {}, *Cases[2] = {};
    USceneComponent *Sleeve = nullptr, *Knuckles[4] = {}, *Joint[4] = {}, *Thumb = nullptr;
    USceneComponent *LongGun = nullptr, *Glove = nullptr, *Shell = nullptr;
    USceneComponent *Gun = nullptr, *Barrels = nullptr, *Flare = nullptr;
    USceneComponent* Dressing = nullptr;
    UProceduralMeshComponent* Coat = nullptr;

    // Mesh generation and material cache
    struct FSlice
    {
        double X, Y, Z, Width, Height;
    };
    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UTexture2D>> DetailMaps;
    USceneComponent* Node(USceneComponent* Parent, FVector Loc);
    UStaticMeshComponent* Piece(USceneComponent* Parent, FVector Loc, FVector Size, uint32 RGB, int Shape = 0);
    UMaterialInstanceDynamic* Finish(UPrimitiveComponent* Mesh, uint32 Tint, FName Map, float Rough, float U = 1,
                                     float V = 1);
    USceneComponent* Loft(USceneComponent* Parent, std::initializer_list<FSlice> Path, uint32 Tint, FName Map,
                          double Power = .75, float Rough = .65f);

    // Scripted regression run
    bool CheckRun = false;
    int CheckStage = 0;
    void VerifyWorld();
};
