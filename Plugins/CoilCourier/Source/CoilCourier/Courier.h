#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Courier.generated.h"

class UBoxComponent;
class USphereComponent;
class UInputMappingContext;
class USoundBase;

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
};

enum ECourierButton : uint16
{
    LeftPad=1, RightPad=2, BothPads=3, ForwardLean=4, BackLean=8,
    TurnLeft=16, TurnRight=32, Spring=64, Retry=128, ChangeRoute=256, ToggleClock=512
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
#endif
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Feet[2];
    UPROPERTY() TObjectPtr<USceneComponent> Housing;
    UPROPERTY() TObjectPtr<USceneComponent> Pistons[2];
    UPROPERTY() TObjectPtr<UInputMappingContext> Controls;
    UPROPERTY() TMap<FName,TObjectPtr<USoundBase>> Sounds;

    UPROPERTY() TObjectPtr<AActor> Course;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> Floor;
    UPROPERTY() TObjectPtr<UPrimitiveComponent> Wall;
    UPROPERTY() TObjectPtr<UBoxComponent> Goal;
    UPROPERTY() TObjectPtr<USceneComponent> Legs[2];
    UPROPERTY() TObjectPtr<USceneComponent> Coils[2];
    UPROPERTY() TObjectPtr<USceneComponent> Bomb;

    static constexpr double Radius=13.0;
    static constexpr double StartHeight=138.0;
    static FVector Pad(int I) { return FVector(0,I==0?-33:33,Radius-StartHeight); }
    FVector PadWorld(int I) const { return GetActorTransform().TransformPosition(Pad(I)); }
    uint16 Held=0, Blocked=0, Last=0;
    uint8 Touch=0, Anchors=0, WaitForAir=0;
    double Charge=0, ChargeAt=0, CameraYaw=0;
    double PivotYaw=0, PivotTilt=0, PivotRoll=0, TurnSpeed=0;
    double ReleasedAt=-1, Stroke=0;
    bool bClockEnabled=true;
    double FrozenTime=10;
    bool bCharging=false, bStarted=false, bSide=false;
    int32 LaunchCount=0;
    FVector Previous=FVector::ZeroVector;
    FVector AnchorPoint=FVector::ZeroVector;
    FVector CabinetCenter() const { return Housing->GetComponentLocation(); }
    bool Airborne() const;
    void FreeBody();
    void Aim(float Dt,int Lean,int Turn,uint16 Down);
    void SteerAir(float Dt,int Lean,int Side);
    void ToggleTimer(double Now);
    void Button(int32 Flag, bool bPressed);
    void ResetRun();
    void UpdatePads();
    void Pin(uint8 Mask);
    void Fire();
    void Move(float Dt, double Now, uint16 Down, uint16 Press, uint16 Release);
    UPROPERTY() TObjectPtr<UBoxComponent> Pickup;
    UPROPERTY() TArray<TObjectPtr<AActor>> Debris;
    UPROPERTY() TObjectPtr<AActor> Flare;
    double Deadline=0, BurstAt=0, Rest=0, BonusUntil=0;
    bool bBlown=false, bConsumed=false;
    int32 Score=0, LastBeep=4, Awards=0;
    FString Failure;
    bool Finished() const { return Score!=0 || !Failure.IsEmpty(); }
    double Remaining() const;
    void Resolve(double Now,float Dt,uint16 Down,uint16 Press,uint16 Release);
    void Finish(int32 Points,const TCHAR* Reason);
    void Detonate(double Now);
    void Scatter();
    void AnimateBurst(double Now);
    void MakeMachine();
    void MakeCourse();
    void Sound(FName Name);
    void Look();
    double Tilt() const;
};
