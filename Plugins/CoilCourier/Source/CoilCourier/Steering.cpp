#include "Courier.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"

#include "CourierTuning.h"

void ACourier::StartPhysics()
{
    // Feet, head, and muscular arms weld into one rigid assembly until detonation blows them off.
    Body->SetSimulatePhysics(true);
    for(auto& Foot:Feet)
        if(!Foot->IsWelded()) Foot->WeldTo(Body);
    if(HeadCol && !HeadCol->IsWelded()) HeadCol->WeldTo(Body);
    for(auto& ArmCol:ArmCols)
        if(ArmCol && !ArmCol->IsWelded()) ArmCol->WeldTo(Body);
    Body->WakeAllRigidBodies();
}

void ACourier::SteerGround(float Dt,int Lean,int Turn)
{
    // Control rotation only. Ground friction and impacts determine the path.
    // A leaning cabinet continues to tip after release, so a short opposite
    // input buys more time to aim. There is no saved position or target pose.
    const FRotator Heading(0,HeadingYaw(),0);
    const FVector Current=Heading.UnrotateVector(Body->GetPhysicsAngularVelocityInDegrees());
    const double Angle=Tilt();
    const double Drift=FMath::Clamp(Angle*.32,-18.,18.);
    const double Pitch=Lean*CourierTuning::PitchRate+Drift;
    const double Yaw=Turn*CourierTuning::TurnRate;
    const FVector Target(0.,Pitch,Yaw);
    const double Blend=1.-FMath::Exp(-9.*Dt);
    FVector Rate=FMath::Lerp(Current,Target,Blend);
    Rate.X=FMath::Clamp(Rate.X,-120.,120.);
    Rate.Y=FMath::Clamp(Rate.Y,-100.,100.);
    Rate.Z=FMath::Clamp(Rate.Z,-125.,125.);
    Body->SetPhysicsAngularVelocityInDegrees(Heading.RotateVector(Rate));
}

bool ACourier::Airborne() const
{
    if(!bStarted || bBlown || Finished() || Touch || !Body->IsSimulatingPhysics()) return false;
    // Check the actual oriented shapes, including contact on roofs or below the start.
    // Avoid welded assembly bounds, which include the feet and empty space.
    auto Supported=[this](const UPrimitiveComponent* Part,FCollisionShape Shape)
    {
        const FVector P=Part->GetComponentLocation();
        FHitResult Hit;
        return GetWorld()->SweepSingleByChannel(Hit,P+FVector(0,0,3),P-FVector(0,0,1.5),
            Part->GetComponentQuat(),ECC_Visibility,Shape,FCollisionQueryParams(NAME_None,false,this))
            && Hit.ImpactNormal.Z>.6;
    };
    if(Supported(Body,FCollisionShape::MakeBox(Body->GetScaledBoxExtent())) ||
       Supported(HeadCol,FCollisionShape::MakeSphere(HeadCol->GetScaledSphereRadius()))) return false;
    for(const auto& Arm:ArmCols)
        if(Supported(Arm,FCollisionShape::MakeBox(Arm->GetScaledBoxExtent()))) return false;
    return true;
}

double ACourier::HeadingYaw() const
{
    // Local right stays horizontal during a somersault, unlike forward at +/-90 degrees.
    const FVector Right=GetActorRightVector();
    return Right.SizeSquared2D()>.01 ? FMath::RadiansToDegrees(FMath::Atan2(-Right.X,Right.Y)) : CameraYaw;
}

void ACourier::SteerAir(float Dt,int Lean,int Turn)
{
    const FRotator Frame(0,HeadingYaw(),0);
    const FVector Direction=Frame.RotateVector(FVector(Lean,Turn,0).GetSafeNormal());
    if(!Direction.IsNearlyZero())
        Body->AddImpulse(Direction*(CourierTuning::AirAcceleration*Dt),NAME_None,true);

    // Short presses trim the attitude. Holding W/S accelerates into a somersault.
    if(Lean!=LastLean) LeanHeld=0.;
    LastLean=Lean;
    if(Lean) LeanHeld+=Dt;
    const double Ramp=FMath::SmoothStep(.22,.55,LeanHeld);
    const double Pitch=Lean*FMath::Lerp(CourierTuning::AirRotation,CourierTuning::FlipRate,Ramp);
    // Cancel parasitic bank when blending pitch and yaw together.
    const double Bank=-GetActorRightVector().Z*320.;
    const FVector Target=Frame.RotateVector({Bank,Pitch,Turn*CourierTuning::TurnRate});
    const double Blend=1.-FMath::Exp(-10.*Dt);
    Body->SetPhysicsAngularVelocityInDegrees(
        FMath::Lerp(Body->GetPhysicsAngularVelocityInDegrees(),Target,Blend));
}

void ACourier::TrackFlip()
{
    if(!Airborne())
    {
        LastLean=0;
        LeanHeld=0.;
        if(!bTakingOff) bTrackingJump=false;
        return;
    }
    if(!bTrackingJump) return;
    // Signed twist about local right, sampled after physics. Yaw turns and
    // oscillations don't add up to a flip, even across the +/-180 degree seam.
    const FQuat Rotation=GetActorQuat();
    const FQuat Delta=LastFlightRotation.Inverse()*Rotation;
    LastFlightRotation=Rotation;
    FlipDegrees+=FRotator::NormalizeAxis(FMath::RadiansToDegrees(2.*FMath::Atan2(Delta.Y,Delta.W)));
    if(FMath::Abs(FlipDegrees)>=CourierTuning::DegreesPerFlip)
    {
        FlipDegrees-=FMath::Sign(FlipDegrees)*CourierTuning::DegreesPerFlip;
        ++Flips;
        Sound(TEXT("Flip"),0.72f,FMath::Min(1.42f,1.0f+0.12f*float(Flips-1)));
    }
}
