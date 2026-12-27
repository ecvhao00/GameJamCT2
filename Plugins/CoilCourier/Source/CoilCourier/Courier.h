#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SaveGame.h"
#include "CourierMenuLayout.h"
#include "Courier.generated.h"

class UBoxComponent;
class USphereComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UInputMappingContext;
class USoundBase;
class UPhysicalMaterial;
class UAudioComponent;
class UFont;
class UTexture2D;

UCLASS()
class UCourierRecords : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) TArray<int32> BestScores;
    UPROPERTY(SaveGame) TArray<bool> NormalCleared;
    UPROPERTY(SaveGame) TArray<bool> BurstCleared;
    UPROPERTY(SaveGame) bool bSawDeparture=false;
    UPROPERTY(SaveGame) float BgmVolume=1.f;
    UPROPERTY(SaveGame) float SfxVolume=1.f;
    UPROPERTY(SaveGame) int32 TotalDeliveries=0;
    UPROPERTY(SaveGame) int32 TotalFlips=0;
    UPROPERTY(SaveGame) int32 TotalBursts=0;
    UPROPERTY(SaveGame) int32 TotalRetries=0;
    UPROPERTY(SaveGame) double TotalPlaySeconds=0.;
};

UCLASS()
class COILCOURIER_API ACourierMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACourierMode();
};

UCLASS()
class COILCOURIER_API ACourierHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    void DrawStars(float X,float Y,float Radius,int32 Count,float Age=1.f);
private:
    UPROPERTY() TObjectPtr<UFont> DisplayFont;
    UPROPERTY() TObjectPtr<UFont> BodyFont;
    UPROPERTY() TObjectPtr<UTexture2D> ResultBgTex;
    UPROPERTY() TObjectPtr<UTexture2D> SuccessBurstTex;
    UPROPERTY() TObjectPtr<UTexture2D> VictoryIllustTex;
    UPROPERTY() TObjectPtr<UTexture2D> TitlePortrait;
    UPROPERTY() TObjectPtr<UTexture2D> TitleBackground;
    UPROPERTY() TObjectPtr<UTexture2D> BonusBackground;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> StageThumbs;
    void DrawMenu(const class ACourier* P);
    bool bAssetsLoaded=false;
    TArray<FString> ExternalTips;
    TArray<FString> TipsFall;
    TArray<FString> TipsTumble;
    TArray<FString> TipsBurst;
    TArray<FString> TipsRetry;
    TArray<int32> TipBag;
    FString CurrentTip;
    int32 LastTipPoolStage=INDEX_NONE;
    int32 LastTipIndex=INDEX_NONE;
    int32 LastTipTriggerSerial=0;
    double TipChangedRealAt=-100.;
    double LastResetSeenRealAt=-100.;
    double LastAudioFinishStamp=-1.;
    float SlowVignette=0.f;
    int32 LastShownFlips=0;
    double FlipHudPopReal=-10.;
    bool bSfxSlide=false, bSfxBounce=false, bSfxLoom=false, bSfxSlam=false, bSfxIllust=false, bSfxBtn1=false, bSfxBtn2=false, bSfxResultBgm=false;
    int32 LastTypedChars=0, LastDoneRows=0;
    void EnsureAssets();
    void LoadExternalTips();
    void UpdateRandomTip(const class ACourier* P,double RealNow);
};

enum ECourierButton : uint16
{
    ForwardLean=1, BackLean=2, TurnLeft=4, TurnRight=8,
    Spring=16, Retry=32, ChangeRoute=64, ToggleClock=128, ChangeVista=256, SlowMotion=512,
    Advance=1024, MenuBack=2048, ViewMap=4096, ToggleHUD=8192
};

USTRUCT()
struct FTimePickupVisual
{
    GENERATED_BODY()

    UPROPERTY() TObjectPtr<UStaticMeshComponent> Watch;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bubble;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Film;
    double Facing=0.;
    double PopStart=-1.;
};

USTRUCT()
struct FLaunchPadState
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UBoxComponent> Box;
    FVector Impulse=FVector::ZeroVector;
    double LastTriggeredAt=-10.;
};

USTRUCT()
struct FMovingPlatformState
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Pivot;
    UPROPERTY() TObjectPtr<UBoxComponent> Box;
    FVector BaseCenter=FVector::ZeroVector;
    FVector Amp=FVector::ZeroVector;
    float Rate=0.f;
    float Phase=0.f;
};

USTRUCT()
struct FCrumblePadState
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Pivot;
    UPROPERTY() TObjectPtr<UBoxComponent> Box;
    FVector BaseCenter=FVector::ZeroVector;
    double Delay=1.15;
    double DropDepth=480.;
    double TriggeredAt=-1.;
    bool bFallen=false;
};

USTRUCT()
struct FWindZoneState
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UBoxComponent> Volume;
    FVector BaseBottom=FVector::ZeroVector;
    FVector Size=FVector::ZeroVector;
    FVector Accel=FVector::ZeroVector;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Streaks;
};

USTRUCT()
struct FBreakableWallState
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UBoxComponent> Box;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
    FVector Size=FVector::ZeroVector;
    double MinSpeed=580.;
    bool bBroken=false;
};

USTRUCT()
struct FVfxPuff
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<AActor> Actor;
    FVector Vel=FVector::ZeroVector;
    double BornAt=0.;
    double Life=0.35;
    double StartScale=1.;
    double EndScale=0.1;
};

struct FCourierScore
{
    int32 Base=0, Stunts=0, TimeLeft=0, Duration=0, Speed=0;
    double SecondsLeft=0., Elapsed=0., ArrivalSpeed=0.;
    int32 Total() const { return Base+Stunts+TimeLeft+Duration+Speed; }
};

UCLASS()
class COILCOURIER_API ACourier : public APawn
{
    GENERATED_BODY()
public:
    ACourier();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float Dt) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void CalcCamera(float Dt, FMinimalViewInfo& View) override;

private:
    friend class ACourierHUD;
#if !UE_BUILD_SHIPPING
    void DriveChecks(float Dt);
    void CheckStages(float Dt);
    int32 RunStageChecks(float Dt);
#endif
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Feet[2];
    UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> HeadCol;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> ArmCols[2];
    UPROPERTY() TObjectPtr<USceneComponent> Housing;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BodyMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HeadMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ArmMeshes[2];
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CollarLEDMat;
    UPROPERTY() TObjectPtr<UInputMappingContext> Controls;
    UPROPERTY() TMap<FName,TObjectPtr<USoundBase>> Sounds;
    UPROPERTY() TObjectPtr<UAudioComponent> BgmComp;
    UPROPERTY() TObjectPtr<UAudioComponent> ChargeComp;
    UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> ReboundSurfaces;
    FName CurrentBgmName=NAME_None;
    FVector LastBodyVel=FVector::ZeroVector;
    double LastImpactSfxReal=-10.;
    float CurrentBgmVol=0.28f, CurrentBgmPitch=1.f;

    UPROPERTY() TObjectPtr<AActor> Course;
    UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Surfaces;
    UPROPERTY() TArray<TObjectPtr<UPhysicalMaterial>> CourseMaterials;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> Floor;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> Wall;
    UPROPERTY() TObjectPtr<UBoxComponent> Goal;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> VistaMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SkyDome;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RoadMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HouseWallMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SidewalkMeshes[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RoofMeshes[2];
    UPROPERTY() TObjectPtr<AActor> Atmosphere;
    UPROPERTY() TObjectPtr<USceneComponent> Legs[2];
    UPROPERTY() TObjectPtr<USceneComponent> Coils[2];
    UPROPERTY() TObjectPtr<USceneComponent> Bomb;

    // Dynamic stage gimmicks
    UPROPERTY() TObjectPtr<UPrimitiveComponent> StandingSurface;
    UPROPERTY() TArray<FLaunchPadState> LaunchPads;
    UPROPERTY() TArray<FMovingPlatformState> MovingPlatforms;
    UPROPERTY() TArray<FCrumblePadState> CrumblePads;
    UPROPERTY() TArray<FWindZoneState> WindZones;
    UPROPERTY() TArray<FBreakableWallState> Breakables;
    UPROPERTY() TArray<FVfxPuff> VfxPuffs;

    static constexpr double Radius=18.0;
    static constexpr double StartHeight=128.0;
    static constexpr double FootSpread=31.0;
    static constexpr double RestSpringLen=58.0;
    static constexpr double MaxDrop=26.0;
    static constexpr double MaxReach=40.0;
    static FVector Pad(int I) { return FVector(0,I==0?-FootSpread:FootSpread,Radius-StartHeight); }
    FVector PadWorld(int I) const { return GetActorTransform().TransformPosition(Pad(I)); }
    uint16 Held=0, Blocked=0, Last=0;
    static constexpr uint8 BothFeet=3;
    uint8 Touch=0;
    bool bTakingOff=false;
    double Charge=0, ChargeAt=0, CameraYaw=0;
    double ReleasedAt=-1, Stroke=0;
    bool bClockEnabled=true;
    double FrozenTime=10;
    bool bCharging=false, bStarted=false, bSide=false, bHideHUD=false;
    // Stage 0 is reserved for the original physics fixtures.
    int32 Stage=1, PendingStage=INDEX_NONE, Vista=0;
    enum class EScreen : uint8 { Title, Select, Help, Departure, Playing, Bonus };
    EScreen Screen=EScreen::Title;
    EScreen WipeTarget=EScreen::Title;
    bool bScreenChange=false;
    int32 TitleChoice=0, SelectedStage=1, SelectedWorld=0, HelpTab=0;
    bool bSettingsOpen=false;
    bool bQuitOpen=false, bQuitSelected=false;
    int32 SettingsRow=0;
    // Progress comes solely from BestScores. The animation and QA slider are session-only.
    int32 LastViewedPieces=0, BonusFrom=0, BonusTarget=0;
    double BonusStartedAt=0., BonusNoticeUntil=-1.;
    bool CanOpenBonus() const;
    int32 EarnedPieces() const;
    void ShowBonusPieces(int32 From,int32 To);
    float BonusProgress() const;
    FVector2D LastPointer=FVector2D(-1,-1);
    CourierMenu::FMenuHover MenuHover;
    CourierMenu::FMenuRect MenuHitTest(FVector2D Mouse) const;
    UPROPERTY() TObjectPtr<UCourierRecords> Records;
    FString RecordSlot;
    bool bPreviewAll=false;
    UPROPERTY(Transient) TObjectPtr<UCourierRecords> CampaignRecords;
#if !UE_BUILD_SHIPPING
    void ToggleStagePreview();
#endif
    double DepartureStart=0.;
    double DepartureAge() const;
    void UpdateDeparture();
    void DepartureCamera(FMinimalViewInfo& View) const;
    void SaveRecords();
    void EnsureRecordArrays();
    int32 LastOpenStage() const;
    bool CanEnter(int32 Number) const;
    bool CanSelect() const { return bPreviewAll || (Records && Records->bSawDeparture); }
    int32 TotalStars() const;
    int32 TotalBurstBadges() const;
    int32 WorldStars(int32 WorldIdx) const;
    float BgmVolScale() const { return Records ? FMath::Clamp(Records->BgmVolume,0.f,1.f) : 1.f; }
    float SfxVolScale() const { return Records ? FMath::Clamp(Records->SfxVolume,0.f,1.f) : 1.f; }
    void InitMenus();
    void UpdateMenuInputMode();
    void StartScreenChange(EScreen Target);
    void CompleteScreenChange();
    bool HandleMenus(uint16 Press);
    void RecordScore();
#if !UE_BUILD_SHIPPING
    void CheckMenus();
    TOptional<FVector2D> MenuTestPointer;
#endif
    double TakeoffZ=0.;
    void RequestStage(int32 Number);
    void SelectStage(int32 Number);
    void LoadStage(int32 Number);
    void MakePractice(USceneComponent* Root);
    void MakeStage(USceneComponent* Root);
    void UpdateGimmicks(float Dt,double Now);
    void ResetGimmicks();
    FBox StageBounds() const;
    int32 LaunchCount=0;
    FVector Previous=FVector::ZeroVector;
    FVector CabinetCenter() const { return Housing->GetComponentLocation(); }
    bool Airborne() const;
    void StartPhysics();
    void SteerGround(float Dt,int Lean,int Turn);
    void SteerAir(float Dt,int Lean,int Turn);
    double HeadingYaw() const;
    int32 LastLean=0, Flips=0;
    double LeanHeld=0., FlipDegrees=0.;
    FQuat LastFlightRotation=FQuat::Identity;
    bool bTrackingJump=false;
    void TrackFlip();
    void SetSlowMotion(bool bEnable);
    bool bSlow=false, bTimeEligible=true;
    float NormalDilation=1.f;
    double StartedAt=0.;
    void ToggleTimer(double Now);
    void Button(int32 Flag, bool bPressed);
    void ResetRun();
    void UpdatePads();
    void Fire();
    void Move(float Dt, double Now, uint16 Down, uint16 Press, uint16 Release);
    UPROPERTY() TArray<TObjectPtr<UBoxComponent>> Rings;
    TArray<bool> Collected;
    UPROPERTY() TArray<FTimePickupVisual> TimeVisuals;
    double PickupEpoch=0.;
    void AddTimePickup(USceneComponent* Root,FVector Center,double Yaw=0.);
    void ResetTimePickups();
    void PopTimePickup(int32 Index,double Now);
    void AnimateTimePickups(double Now);
    UPROPERTY() TArray<TObjectPtr<AActor>> Debris;
    UPROPERTY() TObjectPtr<AActor> Flare;
    double Deadline=0, BurstAt=0, Rest=0, BonusUntil=0, BonusStart=-10., FinishedAt=0., FinishedRealAt=0., ResultSkipOffset=0., LastResetRealAt=0.;
    enum class EWipeState : uint8 { None, Covering, Hold, Revealing };
    EWipeState WipeState=EWipeState::None;
    double WipeStartReal=0.;
    bool bWipeResetDone=false;
    bool UseTransitions() const;
    void StartResetWipe();
    void CancelResetWipe();
    void UpdateResetWipe(double RealNow);
    bool bBlown=false;
    bool bNewRecord=false, bNewNormalBadge=false, bNewBurstBadge=false;
    enum class EFailKind : uint8 { None, Fall, Tumble, BurstFail };
    EFailKind LastFailKind=EFailKind::None;
    int32 ConsecutiveRetries=0;
    int32 TipTriggerSerial=0;
    float ShakeAmp=0.f;
    double ShakeClock=0.;
    double LastTrailAt=-10.;
    void AddCameraShake(float Amount);
    void SpawnPuff(FVector Pos,FVector Vel,double StartSize,double EndSize,uint32 ColorHex,double Life,float Glow=0.8f);
    void SpawnGlassShards(FVector Center,FVector Size,FVector ImpactVel);
    void UpdateVfx(double Now,float Dt);
    void ClearVfx();
    FCourierScore Score;
    int32 LastBeep=4, Awards=0;
    FString Failure;
    bool Finished() const { return Score.Base!=0 || !Failure.IsEmpty(); }
    double Remaining() const;
    void Resolve(double Now,float Dt,uint16 Down,uint16 Press,uint16 Release);
    void Finish(int32 Points,const TCHAR* Reason);
    void Detonate(double Now);
    void Scatter();
    void AnimateBurst(double Now);
    void MakeMachine();
    void MakeCourse();
    void ApplyVista();
    bool UseAudio() const;
    void Sound(FName Name,float Volume=0.65f,float Pitch=1.f);
    void PlayBgm(FName TrackName,float FadeTime=0.35f);
    void UpdateAudio(float Dt,double Now,double RealNow);
    void Look();
    double Tilt() const;
};
