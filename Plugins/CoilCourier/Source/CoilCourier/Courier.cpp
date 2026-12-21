#include "Courier.h"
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
#include "PhysicsEngine/PhysicsConstraintComponent.h"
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
    Joint=CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("Pivot"));
    Joint->SetupAttachment(Body);
    Joint->SetAbsolute(true,true,true);
    Joint->SetLinearXLimit(LCM_Locked,0);
    Joint->SetLinearYLimit(LCM_Locked,0);
    Joint->SetLinearZLimit(LCM_Locked,0);
    Joint->SetAngularTwistLimit(ACM_Free,0);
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
    const FKey Keys[]={EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::W,EKeys::S,
        EKeys::A,EKeys::D,EKeys::SpaceBar,EKeys::R,EKeys::T};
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
    Rubber->Friction=0.04f;
    Rubber->bOverrideFrictionCombineMode=true;
    Rubber->FrictionCombineMode=EFrictionCombineMode::Min;
    Rubber->Restitution=0.02f;
    for(auto* Foot:{Feet[0].Get(),Feet[1].Get()}) Foot->SetPhysMaterialOverride(Rubber);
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
    Pin(0);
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
        Body->SetCenterOfMass(FVector::ZeroVector);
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
    Charge=ChargeAt=Offset=CameraYaw=0;
    LaunchCount=WaitForAir=Last=0;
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

void ACourier::Pin(uint8 Mask)
{
    if(Mask==Anchors) return;
    if(Anchors) Joint->BreakConstraint();
    const uint8 NewPads=Mask&~Anchors;
    Anchors=Mask;
    if(!Mask) return;
    // An absolute pivot at the sphere center lets each round sole roll in place.
    for(int I=0;I<2;++I)
        if(NewPads&(1<<I)) SavedPivot[I]=PadWorld(I);
    const bool Pair=Mask==BothPads;
    const FVector P=Pair ? (SavedPivot[0]+SavedPivot[1])*0.5 : SavedPivot[Mask-1];
    const FVector Axis=Pair ? SavedPivot[1]-SavedPivot[0] : GetActorRightVector();
    Joint->SetWorldLocationAndRotation(P,FRotationMatrix::MakeFromX(Axis).ToQuat());
    Joint->SetAngularSwing1Limit(Pair?ACM_Locked:ACM_Free,0);
    Joint->SetAngularSwing2Limit(Pair?ACM_Locked:ACM_Free,0);
    Joint->SetConstrainedComponents(Body,NAME_None,nullptr,NAME_None);
    Body->WakeAllRigidBodies();
    if(NewPads) Sound(TEXT("Latch"));
}

void ACourier::Fire()
{
    const bool Pair=Anchors==BothPads;
    const FVector Source=Pair?Body->GetCenterOfMass():SavedPivot[Anchors-1];
    const FVector DV=GetActorUpVector()*(400+500*Charge)*(Pair?1.:0.70);
    Pin(0);
    if(Pair) Body->AddImpulse(DV,NAME_None,true);
    else Body->AddImpulseAtLocation(DV*Body->GetMass(),Source);
    WaitForAir=BothPads;
    Charge=0;
    bCharging=false;
    ++LaunchCount;
    Sound(TEXT("Launch"));
}

void ACourier::Move(float Dt,double Now,uint16 Down,uint16 Press,uint16 Release)
{
    // A release on this step uses the support from the preceding physics step.
    if((Release&Spring) && bCharging && Anchors)
    {
        Charge=FMath::Clamp((Now-ChargeAt)/0.6,0.,1.);
        Fire();
        return;
    }
    WaitForAir&=Touch&Down;
    Pin(Down&BothPads&(Touch|Anchors)&~WaitForAir);
    if(!Anchors) { bCharging=false; Charge=0; }
    if(Anchors && (Press&Spring)) { ChargeAt=Now; bCharging=true; }
    if(bCharging)
    {
        const double Old=Charge;
        Charge=FMath::Clamp((Now-ChargeAt)/0.6,0.,1.);
        if(Charge>=1 && Old<1) Sound(TEXT("Full"));
    }
    const int Lean=int(bool(Down&ForwardLean))-int(bool(Down&BackLean));
    const double Next=FMath::FInterpConstantTo(Offset,Anchors?12.*Lean:0.,Dt,60.);
    if(Offset!=Next)
    {
        Offset=Next;
        Body->SetCenterOfMass(FVector(Offset,0,0));
        Body->WakeAllRigidBodies();
    }
    const int Turn=int(bool(Down&TurnRight))-int(bool(Down&TurnLeft));
    if(Turn && (Anchors==LeftPad || Anchors==RightPad))
        Body->AddTorqueInRadians(FVector(0,0,Turn*17.),NAME_None,true);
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
    if(!bBlown) UpdatePads();
    if(!bStarted)
    {
        if(!(Press&Touch&BothPads)) return;
        Body->SetSimulatePhysics(true);
        for(auto& Foot:Feet)
            if(!Foot->IsWelded()) Foot->WeldTo(Body);
        bStarted=true;
        Deadline=Now+10.;
    }
    Resolve(Now,Dt,Down,Press,Release);
    Look();
    Previous=GetActorLocation();
}

double ACourier::Tilt() const
{
    return FMath::RadiansToDegrees(FMath::Atan2(-GetActorForwardVector().Z,GetActorUpVector().Z));
}

void ACourier::Look()
{
    for(int I=0;I<2;++I)
    {
        const double S=(Anchors&(1<<I))?Charge:0;
        Coils[I]->SetRelativeScale3D(FVector(1,1,1-0.54*S));
    }
    if(Anchors && GetActorUpVector().Z>0)
        CameraYaw=GetActorForwardVector().Rotation().Yaw;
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
