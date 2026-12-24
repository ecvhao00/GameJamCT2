#include "Courier.h"
#include "CourierTuning.h"
#include "StageData.h"
#include "Street.h"
#include "Camera/CameraTypes.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundBase.h"

ACourierMode::ACourierMode()
{
    DefaultPawnClass=ACourier::StaticClass();
    HUDClass=ACourierHUD::StaticClass();
}

ACourier::ACourier()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    SpawnCollisionHandlingMethod=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Body=CreateDefaultSubobject<UBoxComponent>(TEXT("Cabinet"));
    SetRootComponent(Body);
    Body->InitBoxExtent(FVector(36,61,70));
    Body->SetCollisionProfileName(TEXT("PhysicsActor"));
    Body->SetUseCCD(true);
    Body->SetLinearDamping(0);
    Body->SetAngularDamping(0.48f);
    Body->SetGenerateOverlapEvents(false);
    for(int I=0;I<2;++I)
    {
        Feet[I]=CreateDefaultSubobject<USphereComponent>(I?TEXT("Right"):TEXT("Left"));
        Feet[I]->SetupAttachment(Body);
        Feet[I]->InitSphereRadius(Radius);
        Feet[I]->SetRelativeLocation(Pad(I));
        Feet[I]->SetCollisionProfileName(TEXT("PhysicsActor"));
        Feet[I]->SetGenerateOverlapEvents(false);
    }
    HeadCol=CreateDefaultSubobject<USphereComponent>(TEXT("HeadCol"));
    HeadCol->SetupAttachment(Body);
    HeadCol->InitSphereRadius(33.0f);
    HeadCol->SetRelativeLocation(FVector(0.0,0.0,106.0));
    HeadCol->SetCollisionProfileName(TEXT("PhysicsActor"));
    HeadCol->SetGenerateOverlapEvents(false);
    for(int I=0;I<2;++I)
    {
        ArmCols[I]=CreateDefaultSubobject<UBoxComponent>(I?TEXT("ArmColR"):TEXT("ArmColL"));
        ArmCols[I]->SetupAttachment(Body);
        ArmCols[I]->InitBoxExtent(FVector(20.0,21.0,74.0));
        ArmCols[I]->SetRelativeLocation(FVector(0.0,I?83.0:-83.0,-16.0));
        ArmCols[I]->SetCollisionProfileName(TEXT("PhysicsActor"));
        ArmCols[I]->SetGenerateOverlapEvents(false);
    }
}

void ACourier::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    auto* PC=CastChecked<APlayerController>(GetController());
    auto* System=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
    auto* Enhanced=CastChecked<UEnhancedInputComponent>(Input);
    if(!System) return;
    UpdateMenuInputMode();
    Controls=NewObject<UInputMappingContext>(this);
    const FKey Keys[]={EKeys::W,EKeys::S,
        EKeys::A,EKeys::D,EKeys::SpaceBar,EKeys::R,EKeys::T,EKeys::F6,EKeys::V,EKeys::LeftShift,EKeys::Enter,EKeys::Escape,EKeys::Tab,EKeys::H};
    for(int32 I=0;I<UE_ARRAY_COUNT(Keys);++I)
    {
        auto* Action=NewObject<UInputAction>(Controls);
        Action->ValueType=EInputActionValueType::Boolean;
        Controls->MapKey(Action,Keys[I]);
        if(Keys[I]==EKeys::Escape) Controls->MapKey(Action,EKeys::BackSpace);
        Enhanced->BindAction(Action,ETriggerEvent::Started,this,&ACourier::Button,1<<I,true);
        Enhanced->BindAction(Action,ETriggerEvent::Completed,this,&ACourier::Button,1<<I,false);
        Enhanced->BindAction(Action,ETriggerEvent::Canceled,this,&ACourier::Button,1<<I,false);
    }
    const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
        EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    for(int32 I=0; I<UE_ARRAY_COUNT(Digits); ++I)
    {
        auto* Action=NewObject<UInputAction>(Controls);
        Action->ValueType=EInputActionValueType::Boolean;
        Controls->MapKey(Action,Digits[I]);
        Enhanced->BindAction(Action,ETriggerEvent::Started,this,&ACourier::RequestStage,I+1);
    }
    System->AddMappingContext(Controls,10);
}

void ACourier::EndPlay(const EEndPlayReason::Type Reason)
{
    SetSlowMotion(false);
    ClearVfx();
    if(BgmComp) { BgmComp->Stop(); BgmComp=nullptr; }
    if(ChargeComp) { ChargeComp->Stop(); ChargeComp=nullptr; }
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        if(auto* System=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            if(Controls) System->RemoveMappingContext(Controls);
    }
    Super::EndPlay(Reason);
}

void ACourier::Button(int32 Flag, bool bPressed)
{
    if(bPressed) Held|=Flag;
    else { Held&=~Flag; Blocked&=~Flag; }
}

void ACourier::BeginPlay()
{
    Super::BeginPlay();
    for(const TCHAR* Key:{
        TEXT("Latch"),TEXT("Launch"),TEXT("Full"),TEXT("Beep"),
        TEXT("Burst"),TEXT("Bonus"),TEXT("Chime"),
        TEXT("BGM_City"),TEXT("BGM_Forest"),TEXT("BGM_Desert"),TEXT("BGM_Neon"),TEXT("BGM_Sky"),TEXT("BGM_Result"),
        TEXT("SpringCharge"),TEXT("Flip"),TEXT("BubblePop"),TEXT("SlowIn"),TEXT("SlowOut"),
        TEXT("ReboundHit"),TEXT("BodyThud"),
        TEXT("PadBounce"),TEXT("GlassBreak"),TEXT("CrumbleWarn"),TEXT("CrumbleDrop"),
        TEXT("UI_Success"),TEXT("UI_ToneSlide"),TEXT("UI_ToneBounce"),TEXT("UI_TypeTick"),
        TEXT("UI_RowDone"),TEXT("UI_TotalLoom"),TEXT("UI_TotalSlam"),TEXT("UI_IllustSwoosh"),
        TEXT("UI_ButtonPop"),TEXT("UI_WipeIn"),TEXT("UI_WipeOut"),TEXT("Fail_Stinger")})
    {
        Sounds.Add(FName(Key),LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/CoilCourier/Audio/%s.%s"),Key,Key)));
    }
    auto* Rubber=NewObject<UPhysicalMaterial>(this);
    Rubber->Friction=CourierTuning::SoleFriction;
    Rubber->bOverrideFrictionCombineMode=true;
    Rubber->FrictionCombineMode=EFrictionCombineMode::Min;
    Rubber->Restitution=CourierTuning::SoleRestitution;
    Rubber->bOverrideRestitutionCombineMode=true;
    Rubber->RestitutionCombineMode=EFrictionCombineMode::Min;
    for(auto* Foot:{Feet[0].Get(),Feet[1].Get()}) Foot->SetPhysMaterialOverride(Rubber);
    HeadCol->SetMassScale(NAME_None,0.08f);
    for(auto* ArmCol:{ArmCols[0].Get(),ArmCols[1].Get()}) ArmCol->SetMassScale(NAME_None,0.08f);
    Body->BodyInstance.SetOverrideIterationCounts(true);
    Body->BodyInstance.SetPositionSolverIterationCount(16);
    Body->BodyInstance.SetVelocitySolverIterationCount(8);
    MakeMachine();
#if !UE_BUILD_SHIPPING
    for(const TCHAR* Mode:{TEXT("CoilCheck"),TEXT("CoilPhoto"),TEXT("CoilVistaPhoto"),TEXT("CoilCharPhoto")})
        if(FParse::Param(FCommandLine::Get(),Mode)) Stage=0;
#endif
    MakeCourse();
    InitMenus();
    ResetRun();
}

bool ACourier::UseAudio() const
{
    static const bool bNoSound=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
    return !bNoSound && GEngine && GEngine->UseSound();
}

void ACourier::Sound(FName Name,float Volume,float Pitch)
{
    if(!UseAudio()) return;
    const float Scaled=Volume*SfxVolScale();
    if(Scaled<=0.001f) return;
    if(auto* S=Sounds.FindRef(Name).Get()) UGameplayStatics::PlaySound2D(this,S,Scaled,Pitch);
}

void ACourier::PlayBgm(FName TrackName,float FadeTime)
{
    if(!UseAudio()) return;
    if(TrackName==CurrentBgmName && BgmComp && BgmComp->IsPlaying()) return;
    if(BgmComp && BgmComp->IsPlaying())
        BgmComp->FadeOut(FadeTime,0.f);
    BgmComp=nullptr;
    CurrentBgmName=NAME_None;
    if(auto* S=Sounds.FindRef(TrackName).Get())
    {
        const float InitVol=FMath::Max(0.001f,CurrentBgmVol*BgmVolScale());
        if(auto* Comp=UGameplayStatics::SpawnSound2D(this,S,InitVol,CurrentBgmPitch,0.f,nullptr,false,true))
        {
            Comp->bIsUISound=true;
            Comp->FadeIn(FadeTime,InitVol);
            BgmComp=Comp;
            CurrentBgmName=TrackName;
        }
    }
}

void ACourier::UpdateAudio(float Dt,double Now,double RealNow)
{
    if(!UseAudio()) return;
    const float RealDt=FMath::Clamp(float(GetWorld()->GetTime().GetDeltaRealTimeSeconds()),0.001f,0.1f);

    const float TargetPitch=bSlow ? 0.62f : 1.f;
    float TargetVol=0.28f;
    if(Finished() && Score.Base==0) TargetVol=0.09f;
    else if(Finished() && Score.Base>0 && CurrentBgmName!=TEXT("BGM_Result")) TargetVol=0.11f;
    else if(CurrentBgmName==TEXT("BGM_Result")) TargetVol=0.25f;
    else if(bSlow) TargetVol=0.20f;

    const float Alpha=1.f-FMath::Exp(-10.f*RealDt);
    CurrentBgmPitch=FMath::Lerp(CurrentBgmPitch,TargetPitch,Alpha);
    CurrentBgmVol=FMath::Lerp(CurrentBgmVol,TargetVol,Alpha);
    if(BgmComp && BgmComp->IsPlaying())
    {
        BgmComp->SetPitchMultiplier(CurrentBgmPitch);
        BgmComp->SetVolumeMultiplier(CurrentBgmVol*BgmVolScale());
    }

    const bool bShouldCharge=bCharging && !bBlown && !Finished() && WipeState==EWipeState::None && SfxVolScale()>0.001f;
    if(bShouldCharge)
    {
        if(!ChargeComp || !ChargeComp->IsPlaying())
        {
            if(auto* S=Sounds.FindRef(TEXT("SpringCharge")).Get())
            {
                ChargeComp=UGameplayStatics::SpawnSound2D(this,S,0.16f*SfxVolScale(),0.84f,0.f,nullptr,false,false);
                if(ChargeComp) ChargeComp->bIsUISound=true;
            }
        }
        if(ChargeComp)
        {
            ChargeComp->SetPitchMultiplier(0.84f+0.72f*float(Charge));
            ChargeComp->SetVolumeMultiplier((0.16f+0.34f*float(Charge))*SfxVolScale());
        }
    }
    else if(ChargeComp && ChargeComp->IsPlaying())
    {
        ChargeComp->Stop();
    }

    if(bStarted && !Finished() && WipeState==EWipeState::None && Body->IsSimulatingPhysics())
    {
        const FVector CurVel=Body->GetPhysicsLinearVelocity();
        const FVector Expected=LastBodyVel+FVector(0.,0.,GetWorld()->GetGravityZ()*Dt);
        const double Impulse=(CurVel-Expected).Size();
        if(!bTakingOff && Now-ReleasedAt>0.10 && Now-BurstAt>0.12 && RealNow-LastImpactSfxReal>0.16 && Impulse>220.)
        {
            bool bHitRebound=false;
            const FVector Here=CabinetCenter();
            for(const auto& RComp : ReboundSurfaces)
            {
                if(!IsValid(RComp)) continue;
                FVector Closest=FVector::ZeroVector;
                const float Dist=RComp->GetClosestPointOnCollision(Here,Closest);
                if(Dist>=0.f && Dist<95.f) { bHitRebound=true; break; }
            }
            if(bHitRebound)
            {
                Sound(TEXT("ReboundHit"),FMath::Clamp(float(Impulse/520.),0.42f,0.85f),FMath::RandRange(0.95f,1.08f));
                AddCameraShake(9.f);
                SpawnPuff(Here,FVector(0,0,50),55,150,Street::Gold,0.24,1.6f);
                LastImpactSfxReal=RealNow;
            }
            else if(!Touch || Impulse>340.)
            {
                Sound(TEXT("BodyThud"),FMath::Clamp(float(Impulse/650.),0.32f,0.70f),FMath::RandRange(0.88f,1.06f));
                if(Impulse>450.) AddCameraShake(5.5f);
                LastImpactSfxReal=RealNow;
            }
        }
    }
}

void ACourier::SetSlowMotion(bool bEnable)
{
    if(bSlow==bEnable) return;
    if(bEnable)
    {
        NormalDilation=UGameplayStatics::GetGlobalTimeDilation(this);
        Sound(TEXT("SlowIn"),0.55f,1.f);
    }
    else if(!Finished() && WipeState==EWipeState::None)
    {
        Sound(TEXT("SlowOut"),0.46f,1.f);
    }
    UGameplayStatics::SetGlobalTimeDilation(this,
        bEnable ? NormalDilation*CourierTuning::SlowFactor : NormalDilation);
    bSlow=bEnable;
}

void ACourier::ResetRun()
{
    SetSlowMotion(false);
    if(ChargeComp && ChargeComp->IsPlaying()) ChargeComp->Stop();
    LastBodyVel=FVector::ZeroVector;
    LastLean=Flips=0;
    LeanHeld=FlipDegrees=StartedAt=0.;
    bTrackingJump=false;
    bTimeEligible=true;
    bTakingOff=false;
    FrozenTime=10.;
    ReleasedAt=-1;
    Stroke=0;
    ShakeAmp=0.f;
    LastTrailAt=-10.;
    bNewRecord=bNewNormalBadge=bNewBurstBadge=false;
    for(auto& Part:Debris) if(IsValid(Part)) Part->Destroy();
    Debris.Reset();
    ClearVfx();
    if(IsValid(Flare)) Flare->Destroy();
    Flare=nullptr;
    bBlown=false;
    TakeoffZ=0.;
    StandingSurface=nullptr;
    ResetGimmicks();
    ResetTimePickups();
    Failure.Reset();
    Deadline=BurstAt=Rest=BonusUntil=FinishedAt=FinishedRealAt=ResultSkipOffset=0.;
    LastResetRealAt=GetWorld()->GetRealTimeSeconds();
    BonusStart=-10.;
    Score={};
    Awards=0;
    LastBeep=4;
    if(Body->IsSimulatingPhysics())
    {
        Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
        Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
        Body->SetSimulatePhysics(false);
    }
    Previous=FVector(0,0,StartHeight);
    SetActorLocationAndRotation(Previous,FQuat::Identity,false,nullptr,ETeleportType::ResetPhysics);
    for(int I=0;I<2;++I)
    {
        Feet[I]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Feet[I]->SetRelativeLocation(Pad(I));
        Legs[I]->SetVisibility(true,true);
        ArmCols[I]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        ArmCols[I]->SetRelativeLocation(FVector(0.0,I?83.0:-83.0,-16.0));
        if(ArmMeshes[I]) ArmMeshes[I]->SetVisibility(true,true);
    }
    HeadCol->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    HeadCol->SetRelativeLocation(FVector(0.0,0.0,106.0));
    if(HeadMesh) HeadMesh->SetVisibility(true,true);
    Bomb->SetVisibility(true,true);
    ApplySkin();
    bStarted=bCharging=false;
    Charge=ChargeAt=CameraYaw=0;
    LaunchCount=Last=0;
    Blocked=Held;
    UpdatePads();
    Look();
    PlayBgm(FName(Stages::World(Vista).BgmName),0.28f);
}

void ACourier::UpdatePads()
{
    Touch=0;
    StandingSurface=nullptr;
    for(int I=0;I<2;++I)
    {
        FVector P=PadWorld(I);
        FHitResult Hit;
        if(GetWorld()->LineTraceSingleByChannel(Hit,P+FVector::UpVector*4,
            P-FVector::UpVector*(Radius+2.2),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))
            && Surfaces.Contains(Hit.GetComponent()) && Hit.ImpactNormal.Z>.85)
        {
            Touch|=1<<I;
            TakeoffZ=Hit.ImpactPoint.Z;
            StandingSurface=Hit.GetComponent();
        }
    }
}

void ACourier::Fire()
{
    const bool Pair=Touch==BothFeet;
    const FVector Source=Pair?Body->GetCenterOfMass():PadWorld(Touch-1);
    ReleasedAt=GetWorld()->GetTimeSeconds();
    Stroke=FMath::Max(Charge,0.18);
    const double Speed=FMath::Lerp(CourierTuning::MinLaunch,CourierTuning::FullLaunch,Charge);
    const FVector DV=GetActorUpVector()*Speed*(Pair?1.:CourierTuning::SingleFootScale);
    if(Pair) Body->AddImpulse(DV,NAME_None,true);
    else Body->AddImpulseAtLocation(DV*Body->GetMass(),Source);
    bTakingOff=bTrackingJump=true;
    LastFlightRotation=GetActorQuat();
    FlipDegrees=0.;
    const float LaunchVol=Pair ? 0.68f : 0.56f;
    const float LaunchPitch=Pair ? (0.88f+0.24f*float(Charge)) : (0.72f+0.10f*float(Charge));
    if(ChargeComp && ChargeComp->IsPlaying()) ChargeComp->Stop();
    if(Charge>=0.85)
        SpawnPuff(GetActorLocation()-FVector(0,0,StartHeight-12.),FVector(0,0,28),60,155,Street::Cream,0.26,0.65f);
    Charge=0;
    bCharging=false;
    ++LaunchCount;
    Sound(TEXT("Launch"),LaunchVol,LaunchPitch);
}

void ACourier::Move(float Dt,double Now,uint16 Down,uint16 Press,uint16 Release)
{
    if(bTakingOff && (!Touch || Body->GetPhysicsLinearVelocity().Z<=0.)) bTakingOff=false;
    const bool Supported=Touch!=0 && !bTakingOff;
    if(!Supported) { bCharging=false; Charge=0.; }
    if(Supported && (Press&Spring)) { ChargeAt=Now; bCharging=true; }
    if(bCharging)
    {
        const double Old=Charge;
        Charge=FMath::Clamp((Now-ChargeAt)/CourierTuning::ChargeSeconds,0.,1.);
        if(Release&Spring) { Fire(); return; }
        if(Charge>=1 && Old<1) Sound(TEXT("Full"));
    }
    const int Lean=int(bool(Down&ForwardLean))-int(bool(Down&BackLean));
    const int Turn=int(bool(Down&TurnRight))-int(bool(Down&TurnLeft));
    if(Supported) SteerGround(Dt,Lean,Turn);
    else if(Airborne()) SteerAir(Dt,Lean,Turn);
}

bool ACourier::UseTransitions() const
{
#if !UE_BUILD_SHIPPING
    static const bool bNoTransition=
        FParse::Param(FCommandLine::Get(),TEXT("CoilCheck")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CoilPhoto")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CoilVistaPhoto")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CoilCharPhoto")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CoilSlowClock")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CoilStagePhoto")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CoilOverview")) ||
        FParse::Param(FCommandLine::Get(),TEXT("CoilUIRefPhoto"));
    return !bNoTransition;
#else
    return true;
#endif
}

void ACourier::StartResetWipe()
{
    SetSlowMotion(false);
    if(ChargeComp && ChargeComp->IsPlaying()) ChargeComp->Stop();
    WipeState=EWipeState::Covering;
    WipeStartReal=GetWorld()->GetRealTimeSeconds();
    bWipeResetDone=false;
    Sound(TEXT("UI_WipeIn"),0.58f,1.f);
}

void ACourier::CancelResetWipe()
{
    bScreenChange=false;
    WipeState=EWipeState::None;
    WipeStartReal=0.;
    bWipeResetDone=false;
}

void ACourier::UpdateResetWipe(double RealNow)
{
    if(WipeState==EWipeState::None) return;
    constexpr double CoverDur=0.24;
    constexpr double HoldDur =0.07;
    constexpr double RevealDur=0.26;
    const double Age=RealNow-WipeStartReal;
    if(WipeState==EWipeState::Covering && Age>=CoverDur)
    {
        if(!bWipeResetDone)
        {
            if(bScreenChange) CompleteScreenChange();
            else ResetRun();
            bWipeResetDone=true;
        }
        WipeState=EWipeState::Hold;
        WipeStartReal=RealNow;
    }
    else if(WipeState==EWipeState::Hold && Age>=HoldDur)
    {
        WipeState=EWipeState::Revealing;
        WipeStartReal=RealNow;
        Blocked=Held;
        Sound(TEXT("UI_WipeOut"),0.52f,1.f);
    }
    else if(WipeState==EWipeState::Revealing && Age>=RevealDur)
    {
        WipeState=EWipeState::None;
        bWipeResetDone=false;
        bScreenChange=false;
    }
}

void ACourier::SelectStage(int32 Number)
{
    if(!CanEnter(Number)) return;
    CancelResetWipe();
    LoadStage(Number);
}

void ACourier::LoadStage(int32 Number)
{
    if(!CanEnter(Number)) return;
    Stage=FMath::Clamp(Number,0,Stages::Count());
    if(Stage>0) SelectedWorld=Stages::Get(Stage).World;
    PendingStage=INDEX_NONE;
    ConsecutiveRetries=0;
    LastFailKind=EFailKind::None;
    bSide=false;
    MakeCourse();
    ResetRun();
}

void ACourier::Tick(float Dt)
{
    Super::Tick(Dt);
#if !UE_BUILD_SHIPPING
    DriveChecks(Dt);
    CheckStages(Dt);
    CheckMenus();
#endif
    const double Now=GetWorld()->GetTimeSeconds();
    const double RealNow=GetWorld()->GetRealTimeSeconds();
    const float RealDt=FMath::Clamp(float(GetWorld()->GetTime().GetDeltaRealTimeSeconds()),0.001f,0.1f);

    if(ShakeAmp>0.05f)
    {
        ShakeClock+=RealDt;
        ShakeAmp*=FMath::Exp(-14.f*RealDt);
    }
    else ShakeAmp=0.f;

    Blocked&=Held;
    const uint16 Down=Held&~Blocked, Press=Down&~Last, Release=Last&~Down;
    Last=Down;
    if(HandleMenus(Press))
    {
        UpdateResetWipe(RealNow);
        UpdateAudio(Dt,Now,RealNow);
        return;
    }
    if(PendingStage!=INDEX_NONE) { SelectStage(PendingStage); return; }
    if((Stage && !bStarted && (Press&ChangeRoute)) || (Score.Base && (Press&Advance)))
    {
        SelectStage(Stage%Stages::Count()+1);
        return;
    }
    if((Press&ToggleClock) && !bBlown && !Finished() && WipeState==EWipeState::None) ToggleTimer(Now);
    if(Press&ToggleHUD) bHideHUD=!bHideHUD;
    if(Press&ChangeVista)
    {
        Vista=(Vista+1)%Stages::WorldCount();
        ApplyVista();
    }
    if((Press&Retry) || (!bStarted && (Press&ChangeRoute)))
    {
        if(!(Press&Retry))
        {
            CancelResetWipe();
            bSide=!bSide;
            MakeCourse();
            ResetRun();
            return;
        }
        if(bStarted && !Finished())
        {
            if(!Touch && !Airborne()) LastFailKind=EFailKind::Tumble;
            ++ConsecutiveRetries;
            if(ConsecutiveRetries>=3) ++TipTriggerSerial;
            if(Records && !bPreviewAll) ++Records->TotalRetries;
        }
        if(UseTransitions())
        {
            if(WipeState==EWipeState::None || WipeState==EWipeState::Revealing)
                StartResetWipe();
        }
        else
        {
            ResetRun();
            return;
        }
    }
    UpdateResetWipe(RealNow);
    UpdateAudio(Dt,Now,RealNow);
    AnimateTimePickups(Now);
    AnimateBurst(Now);
    UpdateVfx(Now,Dt);
    if(WipeState!=EWipeState::None) return;
    if(Finished())
    {
        if(Score.Base>0 && (Press&Spring))
            ResultSkipOffset=20.;
        if(Score.Base==0 && UseTransitions() && (RealNow-FinishedRealAt)>=1.0)
            StartResetWipe();
        return;
    }
    const uint8 OldContact=Touch;
    if(!bBlown) UpdatePads();
    if(!bStarted)
    {
        UpdateGimmicks(Dt,Now);
        if(!(Press&(ForwardLean|BackLean|TurnLeft|TurnRight|Spring))) return;
        StartPhysics();
        Body->AddImpulse(GetActorForwardVector()*CourierTuning::StartPush,NAME_None,true);
        bStarted=true;
        StartedAt=Now;
        bTimeEligible=bClockEnabled;
        Deadline=bClockEnabled?Now+FrozenTime:0.;
    }
    if(Records && !bPreviewAll) Records->TotalPlaySeconds+=RealDt;
    SetSlowMotion((Down&SlowMotion)!=0);
    if(!OldContact && Touch && Now-ReleasedAt>.25)
    {
        Sound(TEXT("Latch"));
        SpawnPuff(GetActorLocation()-FVector(0,0,StartHeight-10.),FVector(0,0,18),42,115,Street::Cream,0.20,0.45f);
    }
    if(!bBlown) TrackFlip();
    UpdateGimmicks(Dt,Now);
    if(bBlown && !Finished() && Now-LastTrailAt>=0.06)
    {
        LastTrailAt=Now;
        const uint32 TrailCol=((int32(Now*20.)%2)==0) ? Street::Gold : Street::Red;
        SpawnPuff(CabinetCenter(),FVector(0,0,38),48,18,TrailCol,0.34,1.3f);
    }
    Resolve(Now,Dt,Down,Press,Release);
    Look();
    Previous=CabinetCenter();
    LastBodyVel=(Body->IsSimulatingPhysics() && !Finished()) ? Body->GetPhysicsLinearVelocity() : FVector::ZeroVector;
}

double ACourier::Tilt() const
{
    return FMath::RadiansToDegrees(FMath::Atan2(-GetActorForwardVector().Z,GetActorUpVector().Z));
}

void ACourier::Look()
{
    const double Now=GetWorld()->GetTimeSeconds();
    const double Age=Now-ReleasedAt;
    double Drop=bCharging ? MaxDrop*Charge : 0.;
    double Reach=0.;
    if(!bBlown && !bCharging && ReleasedAt>=0 && Age<0.32)
    {
        const double Lift=FMath::Clamp(Age/.085,0.,1.);
        const double Return=FMath::Clamp((Age-.085)/.235,0.,1.);
        const double Follow=FMath::Sin(UE_DOUBLE_PI*Return);
        Drop=MaxDrop*Stroke*FMath::Square(1.-Lift) - 5.*Stroke*Follow;
        Reach=Stroke*(Lift*(1.-Return)) * MaxReach;
    }
    Housing->SetRelativeLocation({0,0,-Drop});
    for(int I=0;I<2;++I)
    {
        Legs[I]->SetRelativeLocation(FVector(0,Pad(I).Y,-StartHeight-Reach));
        const double Length=RestSpringLen-Drop+Reach;
        Coils[I]->SetRelativeScale3D({1.+.15*Charge,1.+.15*Charge,Length/RestSpringLen});
    }
    if(CollarLEDMat && !bBlown)
    {
        if(!bClockEnabled)
        {
            CollarLEDMat->SetVectorParameterValue(TEXT("Tint"),FLinearColor(0.06f,0.95f,0.62f));
            CollarLEDMat->SetScalarParameterValue(TEXT("Glow"),1.2f);
        }
        else
        {
            const double Rem=Remaining();
            const double Freq=(bStarted && Rem<=3.0)?6.0:1.5;
            const bool On=!bStarted || (FMath::Fmod(Now*Freq,1.0)<0.55);
            CollarLEDMat->SetVectorParameterValue(TEXT("Tint"),FLinearColor(1.0f,0.06f,0.04f));
            CollarLEDMat->SetScalarParameterValue(TEXT("Glow"),On?((bStarted && Rem<=3.0)?4.0f:2.2f):0.18f);
        }
    }
    if(!bBlown && (Touch || Airborne())) CameraYaw=HeadingYaw();
}

void ACourier::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    bool Map=Screen==EScreen::Playing && (Held&~Blocked&ViewMap)!=0;
#if !UE_BUILD_SHIPPING
    static const bool Overview=FParse::Param(FCommandLine::Get(),TEXT("CoilOverview"));
    Map|=Overview;
#endif
    if(Map && Stage && Goal)
    {
        const Stages::FStage& Data=Stages::Get(Stage);
        const FBox B=StageBounds();
        const FVector Center=B.GetCenter()+FVector(0,0,40);
        const double Span=FMath::Max(B.GetSize().Size2D(),1100.);
        const double Dist=FMath::Max(1400.,Span*0.92+450.);
        const FVector Dir=Data.OverviewDir.IsNearlyZero()
            ? FVector(-0.24,0.53,0.83)
            : Data.OverviewDir;
        View.Location=Center+Dir.GetSafeNormal()*Dist;
        View.Rotation=(Center-View.Location).Rotation();
        View.FOV=70;
        return;
    }
    const FVector Focus=GetActorLocation();
    const FRotator Orbit(0,CameraYaw-21,0);
    const double Rise=FMath::Clamp(Focus.Z-StartHeight-TakeoffZ,0.,900.);
    View.Location=Focus-Orbit.Vector()*625+FVector(0,0,252+Rise*.65);
    if(Stage)
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(StageCamera),false,this);
        const FVector Target=Focus+FVector(0,0,25);
        const FVector Arm=View.Location-Target;
        for(int Angle=0; Angle<=80; Angle+=10)
        {
            const FRotator Pitch(FMath::Min(86.,Arm.Rotation().Pitch+Angle),Orbit.Yaw+180,0);
            View.Location=Target+Pitch.Vector()*Arm.Size();
            if(!GetWorld()->SweepTestByChannel(Target,View.Location,FQuat::Identity,ECC_Camera,
                FCollisionShape::MakeSphere(14),Query)) break;
        }
    }
    if(ShakeAmp>0.05f && Screen==EScreen::Playing)
    {
        const FVector Right=FRotator(0,Orbit.Yaw,0).RotateVector(FVector::RightVector);
        const double SX=FMath::Sin(ShakeClock*95.)*ShakeAmp;
        const double SZ=FMath::Cos(ShakeClock*125.)*ShakeAmp*0.8;
        View.Location+=Right*SX+FVector(0,0,SZ);
    }
    View.Rotation=(Focus+FVector(0,0,14)+Orbit.Vector()*85-View.Location).Rotation();
    View.FOV=74;
    if(Screen==EScreen::Departure) DepartureCamera(View);
}
