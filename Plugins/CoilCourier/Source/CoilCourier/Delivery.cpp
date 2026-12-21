#include "Courier.h"
#include "CourierTuning.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

// Display rounding is intentionally kept out of the arbitration below.
double ACourier::Remaining() const
{
    if(!bClockEnabled) return FrozenTime;
    if(!bStarted) return 10;
    return bBlown || Finished() ? 0. : FMath::Max(0.,Deadline-GetWorld()->GetTimeSeconds());
}

void ACourier::ToggleTimer(double Now)
{
    if(bClockEnabled)
    {
        if(bStarted) bTimeEligible=false;
        FrozenTime=Remaining();
        Deadline=0.;
        BonusUntil=0.;
    }
    else if(bStarted) Deadline=Now+FrozenTime;
    bClockEnabled=!bClockEnabled;
}

void ACourier::Detonate(double Now)
{
    bBlown=true;
    bTrackingJump=false;
    BurstAt=Now;
    Deadline=0;
    bCharging=false;
    Charge=0;
    Touch=0;
    bTakingOff=false;
    FVector Direction=GetActorUpVector();
    const FVector Velocity=Body->GetPhysicsLinearVelocity();
    const FVector Spin=Body->GetPhysicsAngularVelocityInRadians();
    Scatter();
    for(int I=0;I<2;++I)
    {
        Feet[I]->UnWeldFromParent();
        Feet[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Legs[I]->SetVisibility(false,true);
        ArmCols[I]->UnWeldFromParent();
        ArmCols[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(ArmMeshes[I]) ArmMeshes[I]->SetVisibility(false,true);
    }
    HeadCol->UnWeldFromParent();
    HeadCol->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if(HeadMesh) HeadMesh->SetVisibility(false,true);
    Bomb->SetVisibility(false,true);
    Body->SetPhysicsLinearVelocity(Velocity);
    Body->SetPhysicsAngularVelocityInRadians(Spin);
    Body->AddImpulse(Direction*CourierTuning::BurstSpeed,NAME_None,true);
    Sound(TEXT("Burst"));
}

void ACourier::Finish(int32 Points,const TCHAR* Reason)
{
    if(Finished()) return;
    SetSlowMotion(false);
    if(Points)
    {
        // Snapshot the clock and the cabinet's speed before stopping the run.
        Score.SecondsLeft=Remaining();
        Score.Elapsed=GetWorld()->GetTimeSeconds()-StartedAt;
        Score.ArrivalSpeed=Body->GetPhysicsLinearVelocity().Size();
        Score.Base=Points;
        Score.Stunts=Flips*CourierTuning::FlipPoints;
        Score.Speed=Score.ArrivalSpeed>=CourierTuning::FastArrival ? CourierTuning::FastPoints : 0;
        if(bTimeEligible)
        {
            Score.TimeLeft=CourierTuning::RemainingBonus(Score.SecondsLeft);
            Score.Duration=CourierTuning::DurationBonus(Score.Elapsed);
        }
        ++Awards;
        RecordScore();
        Sound(TEXT("UI_Success"),0.72f,1.f);
        Sound(bBlown?TEXT("Delivered"):TEXT("Chime"),0.52f,1.f);
    }
    else
    {
        Sound(TEXT("Fail_Stinger"),0.72f,1.f);
    }
    Failure=Reason;
    FinishedAt=GetWorld()->GetTimeSeconds();
    FinishedRealAt=GetWorld()->GetRealTimeSeconds();
    ResultSkipOffset=0.;
    Deadline=0;
    Charge=0;
    bCharging=false;
    if(Body->IsSimulatingPhysics())
    {
        Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
        Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
        Body->SetSimulatePhysics(false);
    }
}

void ACourier::Resolve(double Now,float Dt,uint16 Down,uint16 Press,uint16 Release)
{
    const FVector Here=CabinetCenter();
    const FCollisionShape Cabinet=FCollisionShape::MakeBox(Body->GetUnscaledBoxExtent());
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CourierBody),false,this);
    Query.bFindInitialOverlaps=true;
    // Do not use the welded assembly bounds. Feet and flying parts cannot collect or score.
    TArray<FHitResult> Hits;
    GetWorld()->SweepMultiByObjectType(Hits,Previous,Here,GetActorQuat(),
        FCollisionObjectQueryParams(ECC_WorldDynamic),Cabinet,Query);
    // Process contacts in travel order. A pickup on the deadline still saves the run.
    Hits.StableSort([](const FHitResult& A,const FHitResult& B){ return A.Time<B.Time; });
    for(const auto& Hit: Hits)
    {
        if(Hit.GetComponent()==Goal) { Finish(bBlown?700:1000,TEXT("")); return; }
        if(bBlown) continue;
        const int32 Index=Rings.IndexOfByKey(Hit.GetComponent());
        if(Index==INDEX_NONE || Collected[Index]) continue;
        PopTimePickup(Index,Now);
        if(bClockEnabled) Deadline+=2.;
        else FrozenTime+=2.;
        BonusStart=Now;
        BonusUntil=Now+1.;
        Sound(TEXT("BubblePop"),0.72f,FMath::RandRange(0.96f,1.06f));
        Sound(TEXT("Bonus"),0.50f,1.f);
    }
    if(Here.Z < -210)
    {
        Finish(0,TEXT("코스 이탈"));
        return;
    }
    if(!bBlown)
    {
        if(bClockEnabled)
        {
            if(Now>=Deadline) { Detonate(Now); return; }
            const int Seconds=FMath::CeilToInt(Deadline-Now);
            if(Seconds<=3 && Seconds!=LastBeep)
                Sound(TEXT("Beep"),0.66f,Seconds==1 ? 1.24f : Seconds==2 ? 1.08f : 0.96f);
            LastBeep=Seconds;
        }
        Move(Dt,Now,Down,Press,Release);
        return;
    }
    // A near-zero upward sweep gap alone never counts as a stop in free flight.
    const bool Slow=Body->GetPhysicsLinearVelocity().Size()<10 &&
        Body->GetPhysicsAngularVelocityInDegrees().Size()<10;
    FHitResult Ground;
    const bool Resting=Slow && GetWorld()->SweepSingleByChannel(Ground,Here+FVector(0,0,4),Here-FVector(0,0,2.5),
        GetActorQuat(),ECC_Visibility,Cabinet,Query) && Ground.Normal.Z>0.65;
    Rest=Resting?Rest+Dt:0;
    if(Rest>=.75) Finish(0,TEXT("폭발 후 정지"));
    else if(Now-BurstAt>=5.) Finish(0,TEXT("폭발 후 5초 경과"));
}
