#include "Courier.h"
#if !UE_BUILD_SHIPPING
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

// Fixed delta, one process per rate. No hooks run in shipping builds.
void ACourier::DriveChecks(float Dt)
{
    static const bool Check=FParse::Param(FCommandLine::Get(),TEXT("CoilCheck"));
    static const bool Photo=FParse::Param(FCommandLine::Get(),TEXT("CoilPhoto"));
    if(!Check && !Photo) return;
    static int Step=0,F=0,Bad=0;
    static double Mark=0;
    ++F;
    if(Photo)
    {
#if WITH_EDITOR
        if(F==30) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        if(F==110 || F==184 || F==199 || F==245 || F==325 || F==1100 || F==1160)
            FScreenshotRequest::RequestScreenshot(false);
        if(F>140 && F<350)
        {
            Held=BothPads|Spring;
            if(F>142 && Tilt()<30.) Held|=ForwardLean;
            if(F>=193) Held=BothPads;
        }
        if(F==350) Held=Retry;
        if(F==351) Held=0;
        if(F>360) Held=BothPads|(F>939 && Tilt()<16.?ForwardLean:0);
        if(F==1120) Held=Retry;
        if(F==1121) Held=0;
        if(F==1122) Held=ToggleClock;
        if(F>1122) Held=LeftPad|TurnRight;
        if(F>1170) FPlatformMisc::RequestExit(false);
        return;
    }
    const int Hz=FMath::RoundToInt(1.f/Dt);
    const double T=F*double(Dt);
    auto Expect=[&](bool OK,const TCHAR* Desc)
    {
        if(!OK) ++Bad;
        UE_LOG(LogTemp,Display,TEXT("COIL %s %02d %s pads=%d touch=%d tilt=%.2f yaw=%.2f pos=%s"),
            OK?TEXT("PASS"):TEXT("FAIL"),Step,Desc,int(Anchors),int(Touch),Tilt(),GetActorRotation().Yaw,*GetActorLocation().ToString());
    };
    auto Next=[&](){ ++Step; F=-1; Held=Retry; };
    if(F==0){ Held=0; return; }
    const double Now=GetWorld()->GetTimeSeconds();
    auto Pose=[&](FVector Pos,FRotator Ang)
    {
        if(Body->IsSimulatingPhysics())
        {
            Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
            Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
        }
        Body->SetWorldLocationAndRotation(Pos,Ang,false,nullptr,ETeleportType::TeleportPhysics);
        Previous=Pos;
    };
    static double HighestY=0;
    static bool Reversed=false;
    switch(Step)
    {
        case 0:
        {
            auto Input=[&](FKey Key,EInputEvent Event)
            {
                CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(
                    nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Event,FPlatformTime::Cycles64()));
            };
            if(F==6)
            {
                Expect(!bStarted && Touch==3,TEXT("ready"));
                Input(EKeys::LeftMouseButton,IE_Pressed); Input(EKeys::RightMouseButton,IE_Pressed);
            }
            if(F==10)
            {
                Expect(Anchors==3 && !Body->IsSimulatingPhysics(),TEXT("Enhanced Input and stable lock"));
                Input(EKeys::LeftMouseButton,IE_Released); Input(EKeys::RightMouseButton,IE_Released);
            }
            if(F==14) Next();
            break;
        }
        case 1: case 2:
            Held=BothPads|(Step==1?TurnLeft:TurnRight);
            if(T>0.4) Held|=(Step==1?ForwardLean:BackLean);
            if(T>1.24)
            {
                Expect(Anchors==3 && FMath::Abs(GetActorRotation().Yaw)<0.5 &&
                    Tilt()*(Step==1?1:-1)>6,TEXT("locked heading + tilt"));
                Next();
            }
            break;
        case 3: case 4:
            Held=T<0.36 ? (Step==3?LeftPad|TurnRight:RightPad|TurnLeft) : BothPads;
            if(T>.7)
            {
                Expect(Anchors==3 && GetActorRotation().Yaw*(Step==3?1:-1)>4,TEXT("single pivot and relock"));
                Next();
            }
            break;
        case 5:
            Held=BothPads;
            if((F>1 && T<.85) || (T>1.1 && T<2 && F%2)) Held|=Spring;
            if(F==Hz) Expect(!Anchors && GetActorLocation().Z>200 && LaunchCount==1 && Feet[0]->IsWelded() && Feet[1]->IsWelded(),TEXT("liftoff + welds"));
            if(T>3.35)
            {
                Expect(LaunchCount==1 && Anchors==3,TEXT("air spam ignored and landing"));
                Next();
            }
            break;
        case 6:
            Held=T<.48?BothPads|Spring:T<.6?Spring:0;
            if(T>.72) { Expect(!bCharging && !LaunchCount && !Anchors,TEXT("cancel")); Next(); }
            break;
        case 7:
            Held=T<.75?LeftPad|Spring:0;
            if(T>.9) { Expect(LaunchCount==1 && GetActorLocation().Z>178,TEXT("simultaneous release")); Next(); }
            break;
        case 8:
            Held=BothPads|Spring;
            if(F==3)
            {
                Expect(FMath::IsNearlyEqual(Deadline-Now+2*Dt,10.,.001),TEXT("ten second clock"));
                Pickup->SetWorldLocation(GetActorLocation());
                Deadline=Now;
            }
            if(F==4) Expect(!bBlown && bConsumed && FMath::IsNearlyEqual(Deadline-Now+Dt,2.,.001),
                TEXT("pickup wins tie"));
            if(F==8)
            {
                Expect(FMath::IsNearlyEqual(Deadline-Now+5*Dt,2.,.001),TEXT("pickup once"));
                Held|=Retry;
            }
            if(F>=9)
            {
                Expect(!bStarted && !bCharging && Charge==0 && !bConsumed && Deadline==0 && Pickup->GetVisibleFlag() && Pickup->GetChildComponent(0)->IsVisible(),
                    TEXT("reset charge with buttons still down"));
                Pickup->SetRelativeLocation({355,0,413});
                Next();
            }
            break;
        case 9:
            Held=BothPads|Spring;
            if(F==Hz*10+1) Held=BothPads;
            if(F==Hz*10+2)
            {
                Expect(bBlown && Debris.Num()==2 && !LaunchCount && !Anchors && !bCharging &&
                    Body->GetPhysicsLinearVelocity().Z>1000 && Body->GetPhysicsLinearVelocity().Z<1110,
                    TEXT("natural 10 s + space = one burst"));
                Held=Retry|BothPads;
            }
            if(F>=Hz*10+3)
            {
                Expect(!bStarted && !bBlown && !Deadline && Debris.IsEmpty() && !Flare && Touch==3,
                    TEXT("reset after burst"));
                Next();
            }
            break;
        case 10:
            Held=BothPads;
            if(F==3)
            {
                Goal->SetWorldLocation(GetActorLocation());
                Deadline=Now;
            }
            if(F==7)
            {
                Expect(Score==1000 && Awards==1 && !bBlown,TEXT("goal beats deadline, single award"));
                Goal->SetRelativeLocation({700,0,119});
                Next();
            }
            break;
        case 11:
            Held=BothPads;
            if(F==3) Deadline=Now;
            if(F==4 && Debris.Num()==2)
            {
                Debris[0]->SetActorLocation(Goal->GetComponentLocation(),false,nullptr,ETeleportType::TeleportPhysics);
                Pickup->SetWorldLocation(GetActorLocation());
            }
            if(F==7)
            {
                Expect(!Score && !bConsumed && bBlown && Debris.Num()==2 &&
                    FVector::Dist(Debris[0]->GetActorLocation(),Goal->GetComponentLocation())<95,TEXT("debris ignored, bonus disabled"));
                Pickup->SetRelativeLocation({355,0,413});
                Pose({700,0,150},{0,0,0});
            }
            if(F==11) { Expect(Score==700 && Awards==1,TEXT("burst delivery")); Next(); }
            break;
        case 12:
            Held=BothPads;
            if(F==3) { Pin(0); Pose({300,105,62},{-90,15,0}); Deadline=Now; }
            if(bBlown && !Finished())
            {
                HighestY=FMath::Max(HighestY,GetActorLocation().Y);
                if(Body->GetPhysicsLinearVelocity().Y < -10 && HighestY>140) Reversed=true;
            }
            if(T>1.65)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL REBOUND maxY=%.2f reversed=%d"),HighestY,int(Reversed));
                Expect(Reversed && Score==700 && Awards==1,TEXT("side wall rebound then goal"));
                Next();
            }
            break;
        case 13: case 14:
            // Same 30 degree release. Run 13 measures unobstructed range at launch height.
            // Run 14 keeps the goal enabled and checks the actual cabinet sweep instead.
            Held=BothPads|Spring;
            if(F==2 && Step==13) Goal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(F==Hz)
            {
                const FRotator Angle(-30,0,0);
                const FVector Start=FVector(0,0,Radius)+Angle.RotateVector({0,0,125});
                Pose(Start,Angle);
                Expect(Charge==1 && Anchors==3,TEXT("30 degrees, fully charged"));
                Held=0;
            }
            if(F>Hz) Held=0;
            if(Step==13 && F>Hz+3 && GetActorLocation().Z<=Radius+125*FMath::Cos(UE_DOUBLE_PI/6)+1.0)
            {
                const double Range=GetActorLocation().X-62.5;
                UE_LOG(LogTemp,Display,TEXT("COIL RANGE hz=%d x=%.2f cm"),Hz,Range);
                Expect(FMath::Abs(Range-715.8)<25 && bConsumed && LaunchCount==1,TEXT("flight and airborne pickup"));
                Goal->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Next();
            }
            else if(T>3.6)
            {
                Expect(Step==14 && Score==1000 && Awards==1 && LaunchCount==1,TEXT("30 degree delivery"));
                Goal->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Next();
            }
            break;
        case 15: case 16:
            Held=BothPads;
            if(F==3 && Step==16) Deadline=Now;
            if(F==5) { Pin(0); Pose({3000,0,-250},{0,0,0}); }
            if(F==9) { Expect(Finished() && !Score && bBlown==(Step==16),TEXT("fall")); Next(); }
            break;
        case 17: case 18:
            Held=BothPads;
            if(F==3) Deadline=Now;
            if(F==5)
            {
                if(Step==17) Pose({0,0,82},{0,0,0});
                else Pose({0,0,20000},{0,0,0});
            }
            if(T>(Step==17?1.6:5.4))
            {
                UE_LOG(LogTemp,Display,TEXT("COIL STOP rest=%.3f time=%.3f speed=%.3f"),Rest,Now-BurstAt,Body->GetPhysicsLinearVelocity().Size());
                Expect(Finished() && !Score && (Step==17?Rest>=.75:Rest==0),TEXT("rest / flight timeout"));
                Next();
            }
            break;
        case 19:
            Held=BothPads|Spring;
            if(T>0.2) Held|=ForwardLean;
            if(LaunchCount || Tilt()>=29.9) Held=BothPads;
            if(T>4.5)
            {
                Expect(Score==1000 && LaunchCount==1,TEXT("normal from controls"));
                Next();
            }
            break;
        case 20:
            Held=BothPads;
            if(T>9.65 && Tilt()<16.) Held|=ForwardLean;
            if(T>13.8)
            {
                Expect(Score==700 && !LaunchCount,TEXT("burst from controls"));
                Next();
            }
            break;
        case 21:
            if(F==1) Held=ChangeRoute;
            else if(F==2)
            {
                const FVector Door=Goal->GetComponentLocation();
                Expect(bSide && FMath::Abs(Door.Size2D()-700)<.01 &&
                    FMath::Abs(Door.Rotation().Yaw-30)<.01,TEXT("right porch"));
                Held=0;
            }
            else
            {
                if(T<.48) Held=LeftPad|TurnRight|Spring;
                else Held=BothPads|Spring|ForwardLean;
                if(T>.45 && Tilt()>=29.9) Held=BothPads;
                if(LaunchCount) Held=BothPads;
                if(T>4.)
                {
                    Expect(LaunchCount==1 && Score==1000,TEXT("turn to right porch and deliver"));
                    Next();
                }
            }
            break;
        case 22:
            Held=BothPads|Spring|ForwardLean;
            if(F>=8 && F<13) Held|=Retry;
            if(F==16)
            {
                Expect(bSide && !bStarted && !bCharging && !Anchors && Remaining()==10 &&
                    GetActorLocation().Equals({0,0,138},.01),TEXT("held keys blocked and route retained"));
                Held=0;
            }
            if(F==19) { Expect(bStarted && Anchors==3 && bCharging,TEXT("release and press re-arms")); Next(); }
            break;
        case 23:
            if(F==1) Held=ChangeRoute;
            else if(F<3) Held=0;
            else Held=BothPads|(T<.8?Spring:0);
            if(F==Hz)
            {
                Expect(LaunchCount==1 && !Anchors && !Touch && !bSide,TEXT("airborne before fuse"));
                Mark=Body->GetPhysicsLinearVelocity().Z;
                Deadline=Now;
            }
            if(F==Hz+1)
            {
                const double Added=Body->GetPhysicsLinearVelocity().Z-Mark+980.*Dt;
                Expect(bBlown && FMath::Abs(Added-1100)<2,TEXT("airborne additive impulse"));
                Next();
            }
            break;
        case 24:
            Held=BothPads|Spring|ForwardLean|BackLean|TurnRight|TurnLeft;
            if(T>.84) Held=LeftPad|Spring;
            if(T>1.)
            {
                Expect(FMath::Abs(Tilt())<1 && Anchors==LeftPad && Charge==1 && !LaunchCount,
                    TEXT("opposed axes and retained charge"));
                Next();
            }
            break;
        case 25:
            Held=BothPads;
            if(F==3)
            {
                // Sweep past both narrow volumes within one resolution step.
                Pin(0);
                Pose({910,0,165},{0,0,0});
                Previous={300,0,165};
            }
            if(F==5)
            {
                Expect(Score==1000 && Awards==1,TEXT("high speed cabinet sweep"));
                Next();
            }
            break;
        case 26:
        {
            Held=BothPads|Spring;
            if(F<=Hz/2) Held|=ForwardLean;
            if(F==Hz)
            {
                Expect(FMath::Abs(Tilt()-24.)<.1 && Charge==1 && !LaunchCount &&
                    FMath::IsNearlyEqual(Housing->GetRelativeLocation().Z,-26.,.01) &&
                    FMath::IsNearlyEqual(Coils[0]->GetRelativeScale3D().Z*38.,12.,.01) &&
                    FMath::Abs(Legs[1]->GetComponentLocation().Z-Radius)<.05,TEXT("held 24 degrees with compressed coils"));
            }
            if(F>=Hz && F<Hz*2) Held|=BackLean;
            if(F==Hz*2)
            {
                Expect(FMath::Abs(Tilt()+24.)<.1 && Anchors==3,TEXT("reverse to -24 without unpinning"));
                Held=BothPads;
            }
            if(F>Hz*2) Held=BothPads;
            if(F==Hz*2+Hz/10)
                Expect(Coils[0]->GetRelativeScale3D().Z>1.45 && !Touch && LaunchCount==1 &&
                    Body->GetPhysicsLinearVelocity().X < -340,TEXT("visible extension and backward launch"));
            if(F==Hz*2+Hz/2)
            {
                Expect(Coils[0]->GetRelativeScale3D().Equals(FVector::OneVector,.01) &&
                    Housing->GetRelativeLocation().IsNearlyZero(),TEXT("spring returns to rest"));
                Next();
            }
            break;
        }
        case 27: case 28:
        {
            const bool Left=Step==27;
            const int Index=Left?0:1;
            Held=(Left?LeftPad:RightPad);
            if(F<=Hz*3) Held|=(Left?TurnRight:TurnLeft);
            if(F==2*Hz)
                Expect(FMath::Abs(Tilt())<.05 && FMath::Abs(GetActorRotation().Roll)<.05 &&
                    FMath::Abs(GetActorRotation().Yaw)>140 &&
                    FVector::Dist(PadWorld(Index),FVector(0,Pad(Index).Y,Radius))<.1,
                    TEXT("stationary support while turning"));
            if(F==4*Hz)
            {
                Expect(FMath::Abs(Tilt())<.05 && TurnSpeed==0 && Touch==3 &&
                    FVector::Dist(PadWorld(Index),FVector(0,Pad(Index).Y,Radius))<.1,TEXT("coast stops without tipping"));
                Held=BothPads;
            }
            if(F==4*Hz+1) { Expect(Anchors==3,TEXT("relock after long turn")); Next(); }
            break;
        }
        case 29: case 30:
        {
            const int Sign=Step==29?1:-1;
            Held=BothPads|(F<=Hz?Spring:0);
            if(F>Hz+3 && F<=Hz+3+Hz/5)
                Held|=Sign>0?(ForwardLean|TurnRight):(BackLean|TurnLeft);
            if(F==Hz+4+Hz/5)
            {
                const FVector V=Body->GetPhysicsLinearVelocity();
                UE_LOG(LogTemp,Display,TEXT("COIL AIR vx=%.2f vy=%.2f vz=%.2f roll=%.2f"),V.X,V.Y,V.Z,GetActorRotation().Roll);
                Expect(Airborne() && V.X*Sign>16 && V.Y*Sign>16 &&
                    Tilt()*Sign>6 && GetActorRotation().Roll*Sign>6 &&
                    FMath::Abs(V.Z-(900.-980.*(F-Hz-1)*Dt))<4.,TEXT("air trim pitch roll and planar speed, no lift"));
            }
            if(F>Hz+3+Hz/5 && F<=Hz+3+2*(Hz/5))
                Held|=Sign>0?(BackLean|TurnLeft):(ForwardLean|TurnRight);
            if(F==Hz*2)
                Expect(Airborne() && FMath::Abs(Tilt())<2. && FMath::Abs(GetActorRotation().Roll)<2.,
                    TEXT("air countersteer levels cabinet"));
            if(F==Hz*3+Hz/2)
            {
                Expect(LaunchCount==1 && Anchors==3 && !bBlown && FMath::Abs(Tilt())<4.,
                    TEXT("relocked both pads after air trim"));
                Next();
            }
            break;
        }
        case 31:
            Held=BothPads;
            if(F==2*Hz)
            {
                Mark=Remaining();
                Held|=ToggleClock;
            }
            if(F==3*Hz)
                Expect(!bClockEnabled && !Deadline && !bBlown && FMath::IsNearlyEqual(Remaining(),Mark,.001),
                    TEXT("freeze clock in run"));
            if(F==13*Hz)
            {
                Expect(!bClockEnabled && Anchors==3 && FMath::IsNearlyEqual(Remaining(),Mark,.001) &&
                    !bBlown && Debris.IsEmpty(),TEXT("eleven seconds without a fuse"));
                Held|=ToggleClock;
            }
            if(F==14*Hz)
                Expect(bClockEnabled && FMath::IsNearlyEqual(Remaining(),Mark-1.,.002),
                    TEXT("resume old deadline from frozen balance"));
            if(F==22*Hz)
            {
                Expect(bBlown && !Finished() && Debris.Num()==2,TEXT("one resumed explosion"));
                Next();
            }
            break;
        case 32:
        {
            auto Key=[&](EInputEvent Event)
            {
                CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(
                    nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::F6,Event,FPlatformTime::Cycles64()));
            };
            if(F==2) Key(IE_Pressed);
            if(F==6) { Expect(!bClockEnabled && !bStarted,TEXT("F6 through Enhanced Input")); Key(IE_Released); }
            if(F==9) Held=BothPads;
            if(F==12) { Expect(!Deadline && !bClockEnabled && bStarted,TEXT("start untimed")); Held=Retry; }
            if(F==13) Held=0;
            if(F==14)
            {
                Expect(!bStarted && !bClockEnabled && Remaining()==10,TEXT("R retains untimed mode"));
                Key(IE_Pressed);
            }
            if(F==17) Key(IE_Released);
            if(F==20) { Expect(bClockEnabled && Remaining()==10,TEXT("F6 restored")); Next(); }
            break;
        }
        case 33:
            Held=BothPads;
            if(F==3) Deadline=Now;
            if(F>3) Held=Spring|ForwardLean|TurnRight|ToggleClock;
            if(F==Hz/2)
            {
                Expect(bBlown && !Anchors && !LaunchCount && bClockEnabled &&
                    Body->GetPhysicsLinearVelocity().Size2D()<.2 && FMath::Abs(Tilt())<.1,TEXT("no controls after blast"));
                Next();
            }
            break;
        case 34:
            // Maintain lateral input for the entire flight. A missing angular
            // limit would roll a full-charge jump almost upside down.
            Held=BothPads|(F<=Hz?Spring:TurnRight);
            if(F==Hz*2+Hz/2)
                Expect(Airborne() && GetActorLocation().Y>100 && GetActorUpVector().Z>.56 &&
                    GetActorRotation().Roll>48,TEXT("sustained steering without rollover"));
            if(F==4*Hz)
            {
                Expect(LaunchCount==1 && Anchors==BothPads && FMath::Abs(GetActorRotation().Roll)<1 &&
                    FMath::Abs(GetActorRotation().Yaw)<2.,TEXT("settle second foot without unwanted turn"));
                Next();
            }
            break;
        case 35:
            Held=BothPads;
            if(F==2) { Pin(0); Pose({0,0,34},{-90,0,0}); Held=0; }
            if(F>2) Held=TurnRight;
            if(F==Hz)
            {
                Expect(!Airborne() && GetActorLocation().Y<1 && !Anchors,TEXT("no air steering while on cabinet side"));
                Next();
            }
            break;
        case 36:
            // Full-height drops without a countersteer, three in a single run.
            Held=BothPads;
            if(F==1) Held|=ToggleClock;
            if(F%(3*Hz)<Hz) Held|=Spring;
            if(F==Hz*9-1)
            {
                Expect(!bClockEnabled && LaunchCount==3 && Anchors==3 &&
                    GetActorLocation().Equals(FVector(0,0,StartHeight),.1),TEXT("three stable launches in untimed mode"));
                Held|=ToggleClock;
            }
            if(F==Hz*9) Next();
            break;
        default:
            UE_LOG(LogTemp,Display,TEXT("COIL END hz=%d failures=%d"),Hz,Bad);
            FPlatformMisc::RequestExit(false);
            break;
    }
}
#endif
