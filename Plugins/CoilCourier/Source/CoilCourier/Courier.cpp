#include "Courier.h"
#include "CourierTuning.h"
#include "Camera/CameraTypes.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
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
    Body->InitBoxExtent(FVector(34,54,82));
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
}

void ACourier::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    auto* PC=CastChecked<APlayerController>(GetController());
    auto* System=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
    auto* Enhanced=CastChecked<UEnhancedInputComponent>(Input);
    if(!System) return;
    PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    Controls=NewObject<UInputMappingContext>(this);
    const FKey Keys[]={EKeys::W,EKeys::S,
        EKeys::A,EKeys::D,EKeys::SpaceBar,EKeys::R,EKeys::T,EKeys::F6,EKeys::V};
    for(int32 I=0;I<UE_ARRAY_COUNT(Keys);++I)
    {
        auto* Action=NewObject<UInputAction>(Controls);
        Action->ValueType=EInputActionValueType::Boolean;
        Controls->MapKey(Action,Keys[I]);
        Enhanced->BindAction(Action,ETriggerEvent::Started,this,&ACourier::Button,1<<I,true);
        Enhanced->BindAction(Action,ETriggerEvent::Completed,this,&ACourier::Button,1<<I,false);
        Enhanced->BindAction(Action,ETriggerEvent::Canceled,this,&ACourier::Button,1<<I,false);
    }
    System->AddMappingContext(Controls,10);
}

void ACourier::EndPlay(const EEndPlayReason::Type Reason)
{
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
    for(const TCHAR* Key:{TEXT("Latch"),TEXT("Launch"),TEXT("Full"),TEXT("Beep"),
        TEXT("Burst"),TEXT("Bonus"),TEXT("Delivered"),TEXT("Chime")})
    {
        Sounds.Add(FName(Key),LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/CoilCourier/Audio/%s.%s"),Key,Key)));
    }
    auto* Rubber=NewObject<UPhysicalMaterial>(this);
    Rubber->Friction=CourierTuning::SoleFriction;
    Rubber->bOverrideFrictionCombineMode=true;
    Rubber->FrictionCombineMode=EFrictionCombineMode::Min;
    Rubber->Restitution=0.02f;
    Rubber->bOverrideRestitutionCombineMode=true;
    Rubber->RestitutionCombineMode=EFrictionCombineMode::Min;
    for(auto* Foot:{Feet[0].Get(),Feet[1].Get()}) Foot->SetPhysMaterialOverride(Rubber);
    Body->BodyInstance.SetOverrideIterationCounts(true);
    Body->BodyInstance.SetPositionSolverIterationCount(16);
    Body->BodyInstance.SetVelocitySolverIterationCount(8);
    MakeMachine();
    MakeCourse();
    ResetRun();
}

void ACourier::Sound(FName Name)
{
    if(auto* S=Sounds.FindRef(Name).Get()) UGameplayStatics::PlaySound2D(this,S,0.65f);
}

void ACourier::ResetRun()
{
    bTakingOff=false;
    FrozenTime=10.;
    ReleasedAt=-1;
    Stroke=0;
    for(auto& Part:Debris) if(IsValid(Part)) Part->Destroy();
    Debris.Reset();
    if(IsValid(Flare)) Flare->Destroy();
    Flare=nullptr;
    bBlown=bConsumed=false;
    Failure.Reset();
    Deadline=BurstAt=Rest=BonusUntil=0;
    Score=Awards=0;
    LastBeep=4;
    Pickup->SetVisibility(true,true);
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
    }
    Bomb->SetVisibility(true,true);
    bStarted=bCharging=false;
    Charge=ChargeAt=CameraYaw=0;
    LaunchCount=Last=0;
    Blocked=Held;
    UpdatePads();
    Look();
}

void ACourier::UpdatePads()
{
    Touch=0;
    for(int I=0;I<2;++I)
    {
        FVector P=PadWorld(I);
        FHitResult Hit;
        if(GetWorld()->LineTraceSingleByChannel(Hit,P+FVector::UpVector*4,
            P-FVector::UpVector*(Radius+2.2),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))
            && Hit.GetComponent()==Floor && Hit.ImpactNormal.Z>0.99)
        {
            Touch|=1<<I;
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
    bTakingOff=true;
    Charge=0;
    bCharging=false;
    ++LaunchCount;
    Sound(TEXT("Launch"));
}

void ACourier::Move(float Dt,double Now,uint16 Down,uint16 Press,uint16 Release)
{
    // A launch cannot use the contact left over from its own takeoff.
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

void ACourier::Tick(float Dt)
{
    Super::Tick(Dt);
#if !UE_BUILD_SHIPPING
    DriveChecks(Dt);
#endif
    const double Now=GetWorld()->GetTimeSeconds();
    Blocked&=Held;
    const uint16 Down=Held&~Blocked, Press=Down&~Last, Release=Last&~Down;
    Last=Down;
    if((Press&ToggleClock) && !bBlown && !Finished()) ToggleTimer(Now);
    if(Press&ChangeVista)
    {
        Vista=(Vista+1)%3;
        ApplyVista();
    }
    if((Press&Retry) || (!bStarted && (Press&ChangeRoute)))
    {
        if(!(Press&Retry))
        {
            bSide=!bSide;
            MakeCourse();
        }
        ResetRun();
        return;
    }
    AnimateBurst(Now);
    if(Finished()) return;
    const uint8 OldContact=Touch;
    if(!bBlown) UpdatePads();
    if(!bStarted)
    {
        if(!(Press&(ForwardLean|BackLean|TurnLeft|TurnRight|Spring))) return;
        StartPhysics();
        bStarted=true;
        Deadline=bClockEnabled?Now+FrozenTime:0.;
    }
    if(!OldContact && Touch && Now-ReleasedAt>.25) Sound(TEXT("Latch"));
    Resolve(Now,Dt,Down,Press,Release);
    Look();
    Previous=CabinetCenter();
}

double ACourier::Tilt() const
{
    return FMath::RadiansToDegrees(FMath::Atan2(-GetActorForwardVector().Z,GetActorUpVector().Z));
}

void ACourier::Look()
{
    // Compression follows the moving feet. It never moves or stops the rigid body.
    // Follow-through is visual only. Fire() applies the sole physics impulse.
    const double Age=GetWorld()->GetTimeSeconds()-ReleasedAt;
    double Drop=bCharging ? 26.*Charge : 0.;
    double Reach=0.;
    if(!bBlown && !bCharging && ReleasedAt>=0 && Age<0.32)
    {
        const double Lift=FMath::Clamp(Age/.085,0.,1.);
        const double Return=FMath::Clamp((Age-.085)/.235,0.,1.);
        const double Follow=FMath::Sin(UE_DOUBLE_PI*Return);
        Drop=26.*Stroke*FMath::Square(1.-Lift) - 5.*Stroke*Follow;
        Reach=Stroke*(Lift*(1.-Return)) * 28.;
    }
    Housing->SetRelativeLocation({0,0,-Drop});
    for(int I=0;I<2;++I)
    {
        Legs[I]->SetRelativeLocation(Pad(I)-FVector(0,0,Reach));
        const double Length=38.-Drop+Reach;
        Coils[I]->SetRelativeScale3D({1.+.13*Charge,1.+.13*Charge,Length/38.});
        Pistons[I]->SetRelativeScale3D({.095,.095,Length/100.});
        Pistons[I]->SetRelativeLocation({0,0,7.+Length*.5});
    }
    if(Touch && GetActorUpVector().Z>.25) CameraYaw=GetActorRotation().Yaw;
}

void ACourier::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    const FVector Focus=GetActorLocation();
    const FRotator Orbit(0,CameraYaw-21,0);
    const double Rise=FMath::Clamp(Focus.Z-StartHeight,0.,600.);
    View.Location=Focus-Orbit.Vector()*615+FVector(0,0,246+Rise*.65);
    View.Rotation=(Focus+FVector(0,0,6)+Orbit.Vector()*85-View.Location).Rotation();
    View.FOV=74;
}
