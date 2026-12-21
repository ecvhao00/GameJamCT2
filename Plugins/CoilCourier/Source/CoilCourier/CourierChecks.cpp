#include "Courier.h"
#include "CourierTuning.h"
#if !UE_BUILD_SHIPPING
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

// Fixed delta, one process per rate. No hooks run in shipping builds.
void ACourier::DriveChecks(float Dt)
{
    static const bool Check=FParse::Param(FCommandLine::Get(),TEXT("CoilCheck"));
    static const bool Photo=FParse::Param(FCommandLine::Get(),TEXT("CoilPhoto"));
    static const bool VistaPhoto=FParse::Param(FCommandLine::Get(),TEXT("CoilVistaPhoto"));
    static const bool CharPhoto=FParse::Param(FCommandLine::Get(),TEXT("CoilCharPhoto"));
    static const bool SlowClock=FParse::Param(FCommandLine::Get(),TEXT("CoilSlowClock"));
    if(!Check && !Photo && !VistaPhoto && !CharPhoto && !SlowClock) return;
    static int Step=0,F=0,Bad=0;
    static double Mark=0;
    static FVector AirStart;
    ++F;
    if(SlowClock)
    {
        // Run without -benchmark: compare the Shift interval against an independent wall clock.
        static double Start=0., LastSlowFrame=0.;
        const double WallNow=FPlatformTime::Seconds();
        if(F==40)
        {
            Start=WallNow;
            Held=Spring|SlowMotion;
        }
        else if(F>40 && (!bSlow || WallNow-Start>CourierTuning::SlowBudgetSeconds+2.))
        {
            // DriveChecks sees the switch back to normal one tick after it happened.
            const double Used=LastSlowFrame-Start;
            const bool Ok=!bSlow && SlowSecondsLeft==0. &&
                FMath::IsNearlyEqual(Used,CourierTuning::SlowBudgetSeconds,.1) &&
                FMath::IsNearlyEqual(UGameplayStatics::GetGlobalTimeDilation(this),1.f);
            UE_LOG(LogTemp,Display,TEXT("COIL CLOCK %s wall=%.4f game=%.4f left=%.4f"),
                Ok?TEXT("PASS"):TEXT("FAIL"),Used,GetWorld()->GetTimeSeconds()-StartedAt-Dt,SlowSecondsLeft);
            FPlatformMisc::RequestExit(false);
        }
        LastSlowFrame=WallNow;
        return;
    }
    if(CharPhoto)
    {
#if WITH_EDITOR
        if(F==25) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        // 4 showcase shots at 60 Hz:
        // 1) Idle front showcase (F=55)
        // 2) Full spring compression while charging (F=105)
        // 3) Mid-air spring extension right after launch (F=113)
        // 4) Mid-explosion with detached flying Head + Left/Right Muscular Arms + Springs! (F=205)
        Held=0;
        if(F==55) FScreenshotRequest::RequestScreenshot(false);
        if(F>=65 && F<=107) Held=Spring;
        if(F==106) FScreenshotRequest::RequestScreenshot(false);
        if(F==113) FScreenshotRequest::RequestScreenshot(false);
        if(F==150) Held=Retry;
        if(F==160) Held=Spring;
        if(F==162) Deadline=GetWorld()->GetTimeSeconds();
        if(F==184) FScreenshotRequest::RequestScreenshot(false);
        if(F>195) FPlatformMisc::RequestExit(false);
        return;
    }
    if(VistaPhoto)
    {
#if WITH_EDITOR
        if(F==25) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        Held=0;
        // 3 themes x 2 shots (ground + elevated mid-jump vista)
        if(F==60 || F==150 || F==240)
        {
            Vista=(F==60)?0:(F==150?1:2);
            ApplyVista();
            SetActorLocationAndRotation(FVector(0,0,StartHeight),FQuat::Identity,false,nullptr,ETeleportType::ResetPhysics);
        }
        if(F==85 || F==175 || F==265) FScreenshotRequest::RequestScreenshot(false);
        if(F==95 || F==185 || F==275)
            SetActorLocationAndRotation(FVector(0,0,660),FQuat::Identity,false,nullptr,ETeleportType::ResetPhysics);
        if(F==115 || F==205 || F==295) FScreenshotRequest::RequestScreenshot(false);
        if(F>310) FPlatformMisc::RequestExit(false);
        return;
    }
    if(Photo)
    {
#if WITH_EDITOR
        if(F==30) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        static int LaunchedAt=0;
        if(F==110 || F==200 || (LaunchedAt && F==LaunchedAt+5) || F==380 || F==1250 || F==1320)
            FScreenshotRequest::RequestScreenshot(false);
        Held=0;
        if(F>140 && F<385)
        {
            if(!LaunchCount && Tilt()<27.)
            {
                Held=Spring;
                if(F>155) Held|=ForwardLean;
            }
            else if(!LaunchedAt && LaunchCount) LaunchedAt=F;
        }
        if(F==390 || F==1260) Held=Retry;
        if(F>400 && F<=1001) Held=Spring;
        if(F==1270) Held=ToggleClock;
        if(F>1280 && F<1301) Held=TurnRight;
        if(F==1340) Held=Retry;
        if(F==1350) Held=ToggleClock;
        if(F>1360 && F<1660)
        {
            if(!LaunchCount && Tilt()<16.) Held=Spring|(F>1381?ForwardLean:0);
            else if(LaunchCount && !Flips) Held=ForwardLean;
            if(F>1470 && F<1560) Held|=SlowMotion;
            if(F==1540 || F==1650) FScreenshotRequest::RequestScreenshot(false);
        }
        if(F==1660) Held=Retry;
        if(F>=1670) Held=Spring|SlowMotion;
        if(F==1850 || F==2040) FScreenshotRequest::RequestScreenshot(false);
        if(F>2050) FPlatformMisc::RequestExit(false);
        return;
    }
    static const int Hz=FMath::RoundToInt(1.f/Dt);
    const double T=F*double(Dt);
    auto Expect=[&](bool OK,const TCHAR* Desc)
    {
        if(!OK) ++Bad;
        UE_LOG(LogTemp,Display,TEXT("COIL %s %02d %s dynamic=%d touch=%d tilt=%.2f yaw=%.2f pos=%s"),
            OK?TEXT("PASS"):TEXT("FAIL"),Step,Desc,int(Body->IsSimulatingPhysics()),int(Touch),Tilt(),GetActorRotation().Yaw,*GetActorLocation().ToString());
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
                Expect(!bStarted && !bCharging,TEXT("mouse clicks have no gameplay action"));
                Input(EKeys::LeftMouseButton,IE_Released); Input(EKeys::RightMouseButton,IE_Released);
                Input(EKeys::SpaceBar,IE_Pressed);
            }
            if(F==14)
            {
                Expect(bStarted && bCharging && Body->IsSimulatingPhysics() && Touch==BothFeet,
                    TEXT("Space starts dynamic run without mouse"));
                Input(EKeys::SpaceBar,IE_Released);
            }
            if(F==18) { Expect(LaunchCount==1,TEXT("Enhanced Input jump")); Next(); }
            break;
        }
        case 1: case 2:
            Held=Step==1?ForwardLean:BackLean;
            if(F==Hz/2)
            {
                Mark=Tilt();
                Expect(bStarted && Touch && Mark*(Step==1?1:-1)>8 && Body->IsSimulatingPhysics(),TEXT("lean from rest"));
            }
            if(F>=Hz/2) Held=0;
            if(F==Hz)
            {
                Expect(FMath::Abs(Tilt())>FMath::Abs(Mark)+.5 && Body->IsSimulatingPhysics(),TEXT("momentum after key release"));
                Next();
            }
            break;
        case 3: case 4:
            Held=T<.38 ? (Step==3?TurnRight:TurnLeft) : 0;
            if(T>.85)
            {
                Expect(Touch && GetActorRotation().Yaw*(Step==3?1:-1)>10 && Body->IsSimulatingPhysics(),TEXT("ground turn without a pivot"));
                Next();
            }
            break;
        case 5:
            Held=T<.8 || (T>1.1 && T<2 && F%2)?Spring:0;
            if(F==Hz) Expect(!Touch && GetActorLocation().Z>200 && LaunchCount==1 &&
                Feet[0]->IsWelded() && Feet[1]->IsWelded(),TEXT("liftoff + welds"));
            if(T>3.9)
            {
                Expect(LaunchCount==1 && Touch==BothFeet && Body->IsSimulatingPhysics(),TEXT("air spam ignored and dynamic landing"));
                Next();
            }
            break;
        case 6:
            Held=T<.6?Spring:0;
            if(F==Hz/3) Pose({0,0,510},{0,0,0});
            if(T>.72) { Expect(!bCharging && !LaunchCount && !Touch,TEXT("loss of contact cancels charge")); Next(); }
            break;
        case 7:
            Held=F<Hz?Spring:0;
            if(F==Hz)
            {
                const FRotator R(0,0,12);
                Pose(FVector(0,0,Radius)-R.RotateVector(Pad(1)),R);
            }
            if(F==Hz+1)
            {
                const double Added=Body->GetPhysicsLinearVelocity().Z-GetWorld()->GetGravityZ()*Dt;
                Expect(LaunchCount==1 && Added>390 && Added<485,TEXT("one foot impulse"));
                Next();
            }
            break;
        case 8:
            Held=Spring;
            if(F==3)
            {
                Expect(FMath::IsNearlyEqual(Deadline-Now+2*Dt,10.,.001),TEXT("ten second clock"));
                Rings[0]->SetWorldLocation(GetActorLocation());
                Deadline=Now;
            }
            if(F==4) Expect(!bBlown && Collected[0] && FMath::IsNearlyEqual(Deadline-Now+Dt,2.,.001),
                TEXT("pickup wins tie"));
            if(F==8)
            {
                Expect(FMath::IsNearlyEqual(Deadline-Now+5*Dt,2.,.001),TEXT("pickup once"));
                Held|=Retry;
            }
            if(F>=9)
            {
                Expect(!bStarted && !bCharging && Charge==0 && !Collected[0] && Deadline==0 && Rings[0]->GetVisibleFlag() && Rings[0]->GetChildComponent(0)->IsVisible(),
                    TEXT("reset charge with buttons still down"));
                Rings[0]->SetRelativeLocation({355,0,413});
                Next();
            }
            break;
        case 9:
            Held=Spring;
            if(F==Hz*10+1) Held=0;
            if(F==Hz*10+2)
            {
                bool AllFlying=Debris.Num()==5;
                for(const auto& Part:Debris)
                {
                    auto* Prim=Part?Cast<UPrimitiveComponent>(Part->GetRootComponent()):nullptr;
                    if(!Prim || !Prim->IsSimulatingPhysics() || Prim->GetPhysicsLinearVelocity().Size()<200.)
                        AllFlying=false;
                }
                Expect(bBlown && AllFlying && HeadMesh && !HeadMesh->IsVisible() &&
                    ArmMeshes[0] && !ArmMeshes[0]->IsVisible() && ArmMeshes[1] && !ArmMeshes[1]->IsVisible() &&
                    !LaunchCount && !Touch && !bCharging &&
                    FVector::DotProduct(Body->GetPhysicsLinearVelocity(),GetActorUpVector())>750 &&
                    Body->GetPhysicsLinearVelocity().Size()<790,
                    TEXT("natural 10 s + space = one burst + 5 flying parts"));
                Held=Retry|Spring;
            }
            if(F>=Hz*10+3)
            {
                Expect(!bStarted && !bBlown && !Deadline && Debris.IsEmpty() && !Flare && Touch==3 &&
                    HeadMesh && HeadMesh->IsVisible() && ArmMeshes[0] && ArmMeshes[0]->IsVisible() &&
                    ArmMeshes[1] && ArmMeshes[1]->IsVisible(),
                    TEXT("reset after burst restores head and arms"));
                Next();
            }
            break;
        case 10:
            Held=Spring;
            if(F==3)
            {
                Goal->SetWorldLocation(GetActorLocation());
                Deadline=Now;
            }
            if(F==7)
            {
                Expect(Score.Base==1000 && Awards==1 && !bBlown,TEXT("goal beats deadline, single award"));
                Goal->SetRelativeLocation({700,0,119});
                Next();
            }
            break;
        case 11:
            Held=Spring;
            if(F==3) Deadline=Now;
            if(F==4 && Debris.Num()==5)
            {
                Debris[0]->SetActorLocation(Goal->GetComponentLocation(),false,nullptr,ETeleportType::TeleportPhysics);
                Debris[2]->SetActorLocation(Goal->GetComponentLocation(),false,nullptr,ETeleportType::TeleportPhysics);
                Rings[0]->SetWorldLocation(GetActorLocation());
            }
            if(F==7)
            {
                Expect(!Score.Total() && !Collected[0] && bBlown && Debris.Num()==5 &&
                    FVector::Dist(Debris[0]->GetActorLocation(),Goal->GetComponentLocation())<95,TEXT("debris ignored, bonus disabled"));
                Rings[0]->SetRelativeLocation({355,0,413});
                Pose({700,0,150},{0,0,0});
            }
            if(F==11) { Expect(Score.Base==700 && Awards==1,TEXT("burst delivery")); Next(); }
            break;
        case 12:
            Held=Spring;
            if(F==3) { Pose({275,118,62},{-90,20,0}); Deadline=Now; }
            if(bBlown && !Finished())
            {
                HighestY=FMath::Max(HighestY,GetActorLocation().Y);
                if(Body->GetPhysicsLinearVelocity().Y < -10 && HighestY>132) Reversed=true;
            }
            if(T>1.65)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL REBOUND maxY=%.2f reversed=%d"),HighestY,int(Reversed));
                Expect(Reversed && Score.Base==700 && Awards==1,TEXT("side wall rebound then goal"));
                Next();
            }
            break;
        case 13: case 14:
            // Same 30 degree release. Run 13 measures unobstructed range at launch height.
            // Run 14 keeps the goal enabled and checks the actual cabinet sweep instead.
            Held=Spring;
            if(F==2 && Step==13) Goal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(F==Hz)
            {
                const FRotator Angle(-30,0,0);
                const double ArmLen=StartHeight-Radius;
                const FVector Start=FVector(0,0,Radius)+Angle.RotateVector({0,0,ArmLen});
                Pose(Start,Angle);
                Expect(Charge==1 && Touch==BothFeet,TEXT("30 degrees, fully charged"));
                Held=0;
            }
            if(F>Hz) Held=0;
            if(Step==13 && F>Hz+3 && GetActorLocation().Z<=Radius+(StartHeight-Radius)*FMath::Cos(UE_DOUBLE_PI/6)+1.0)
            {
                const double Range=GetActorLocation().X-(StartHeight-Radius)*0.5;
                UE_LOG(LogTemp,Display,TEXT("COIL RANGE hz=%d x=%.2f cm flight=%.3f s"),Hz,Range,Now-ReleasedAt);
                const double Expected=FMath::Square(CourierTuning::FullLaunch)*FMath::Sin(UE_DOUBLE_PI/3)/-GetWorld()->GetGravityZ();
                Expect(FMath::Abs(Range-Expected)<25 && Collected[0] && LaunchCount==1,TEXT("flight and airborne pickup"));
                Goal->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Next();
            }
            else if(T>3.6)
            {
                Expect(Step==14 && Score.Base==1000 && Awards==1 && LaunchCount==1,TEXT("30 degree delivery"));
                Goal->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Next();
            }
            break;
        case 15: case 16:
            Held=Spring;
            if(F==3 && Step==16) Deadline=Now;
            if(F==5) { Pose({3000,0,-250},{0,0,0}); }
            if(F==9) { Expect(Finished() && !Score.Total() && bBlown==(Step==16),TEXT("fall")); Next(); }
            break;
        case 17: case 18:
            Held=Spring;
            if(F==3) Deadline=Now;
            if(F==5)
            {
                if(Step==17) Pose({0,0,70},{0,0,0});
                else Pose({0,0,20000},{0,0,0});
            }
            if(T>(Step==17?1.6:5.4))
            {
                UE_LOG(LogTemp,Display,TEXT("COIL STOP rest=%.3f time=%.3f speed=%.3f"),Rest,Now-BurstAt,Body->GetPhysicsLinearVelocity().Size());
                Expect(Finished() && !Score.Total() && (Step==17?Rest>=.75:Rest==0),TEXT("rest / flight timeout"));
                Next();
            }
            break;
        case 19:
            Held=Spring;
            if(T>.25) Held|=ForwardLean;
            if(LaunchCount || Tilt()>=27.) Held=0;
            if(!LaunchCount && !Held) UE_LOG(LogTemp,Display,TEXT("COIL RELEASE tilt=%.2f charge=%.2f"),Tilt(),Charge);
            if(T>4.8)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL SCORE normal total=%d remaining=%.3f elapsed=%.3f speed=%.2f"),
                    Score.Total(),Score.SecondsLeft,Score.Elapsed,Score.ArrivalSpeed);
                Expect(Score.Base==1000 && LaunchCount==1 && Score.Total()==1500,TEXT("normal from controls"));
                Next();
            }
            break;
        case 20:
            Held=Spring;
            // The flat practice course permits a hands-off delivery after the cabinet falls forward.
            if(F==Hz || F==9*Hz)
                UE_LOG(LogTemp,Display,TEXT("COIL START t=%.2f tilt=%.3f x=%.3f"),T,Tilt(),GetActorLocation().X);
            if(F==10*Hz)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL BURST tilt=%.2f"),Tilt());
                Expect(!bBlown && !Touch && Tilt()>85. && !Airborne(),TEXT("lying forward before the natural blast"));
            }
            if(T>14.1)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL SCORE burst total=%d remaining=%.3f elapsed=%.3f speed=%.2f"),
                    Score.Total(),Score.SecondsLeft,Score.Elapsed,Score.ArrivalSpeed);
                Expect(Score.Base==700 && !LaunchCount && !Score.TimeLeft && Score.Duration==50 &&
                    !Flips && Awards==1,TEXT("practice lying burst delivery from controls"));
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
                Held=Spring;
                if(T<.42) Held|=TurnRight;
                if(T>0.61) Held|=ForwardLean;
                if(LaunchCount || Tilt()>=27.) Held=0;
                if(T>4.4)
                {
                    Expect(LaunchCount==1 && Score.Base==1000,TEXT("turn to right porch and deliver"));
                    Next();
                }
            }
            break;
        case 22:
            Held=Spring|ForwardLean;
            if(F>=8 && F<13) Held|=Retry;
            if(F==16)
            {
                Expect(bSide && !bStarted && !bCharging && Touch==BothFeet && Remaining()==10 &&
                    GetActorLocation().Equals({0,0,StartHeight},.01),TEXT("held keys blocked and route retained"));
                Held=0;
            }
            if(F==19) { Expect(bStarted && Touch==BothFeet && bCharging,TEXT("release and press re-arms")); Next(); }
            break;
        case 23:
            if(F==1) Held=ChangeRoute;
            else if(F<3) Held=0;
            else Held=(T<.8?Spring:0);
            if(F==Hz)
            {
                Expect(LaunchCount==1 && !Touch && !bSide,TEXT("airborne before fuse"));
                Mark=Body->GetPhysicsLinearVelocity().Z;
                Deadline=Now;
            }
            if(F==Hz+1)
            {
                const double Added=Body->GetPhysicsLinearVelocity().Z-Mark-GetWorld()->GetGravityZ()*Dt;
                Expect(bBlown && FMath::Abs(Added-CourierTuning::BurstSpeed)<2,TEXT("airborne additive impulse"));
                Next();
            }
            break;
        case 24:
            Held=Spring|ForwardLean|BackLean|TurnRight|TurnLeft;
            if(T>1.)
            {
                Expect(FMath::Abs(Tilt())<1 && Touch==BothFeet && Charge==1 && !LaunchCount,
                    TEXT("opposed axes and retained charge"));
                Next();
            }
            break;
        case 25:
            Held=Spring;
            if(F==3)
            {
                // Sweep past both narrow volumes within one resolution step.

                Pose({910,0,165},{0,0,0});
                Previous={300,0,165};
            }
            if(F==5)
            {
                Expect(Score.Base==1000 && Awards==1,TEXT("high speed cabinet sweep"));
                Next();
            }
            break;
        case 26:
            Held=F<Hz?Spring:0;
            if(F==Hz)
                Expect(Charge==1 && !LaunchCount && FMath::IsNearlyEqual(Housing->GetRelativeLocation().Z,-MaxDrop,.01) &&
                    FMath::IsNearlyEqual(Coils[0]->GetRelativeScale3D().Z*RestSpringLen,RestSpringLen-MaxDrop,.01) && Touch==BothFeet,TEXT("compressed coils"));
            if(F==Hz+Hz/10)
                Expect(Coils[0]->GetRelativeScale3D().Z>1.45 && !Touch && LaunchCount==1,TEXT("visible extension"));
            if(F==Hz+Hz/2)
            {
                Expect(Coils[0]->GetRelativeScale3D().Equals(FVector::OneVector,.01) &&
                    Housing->GetRelativeLocation().IsNearlyZero(),TEXT("spring returns to rest"));
                Next();
            }
            break;
        case 27: case 28:
            Held=Spring;
            if(F==4) Body->AddImpulse({Step==27?180.:-180.,0,0},NAME_None,true);
            if(F==Hz/2)
            {
                Expect(Touch && bCharging && Body->IsSimulatingPhysics() &&
                    GetActorLocation().X*(Step==27?1:-1)>22,TEXT("slides under impulse while charging"));
                Next();
            }
            break;
        case 29: case 30:
        {
            const int Sign=Step==29?1:-1;
            Held=(F<=Hz?Spring:0);
            if(F==Hz+4) AirStart=Body->GetPhysicsLinearVelocity();
            if(F>Hz+3 && F<=Hz+3+Hz/5)
                Held|=Sign>0?(ForwardLean|TurnRight):(BackLean|TurnLeft);
            if(F==Hz+4+Hz/5)
            {
                const FVector V=Body->GetPhysicsLinearVelocity();
                UE_LOG(LogTemp,Display,TEXT("COIL AIR vx=%.2f vy=%.2f vz=%.2f roll=%.2f"),V.X,V.Y,V.Z,GetActorRotation().Roll);
                Expect(Airborne() && (V.X-AirStart.X)*Sign>9 && (V.Y-AirStart.Y)*Sign>9 &&
                    Tilt()*Sign>6 && HeadingYaw()*Sign>6 && FMath::Abs(GetActorRotation().Roll)<3. &&
                    FMath::Abs(V.Z-(CourierTuning::FullLaunch+GetWorld()->GetGravityZ()*(F-Hz-1)*Dt))<4.,TEXT("air trim pitch yaw and planar speed, no lift"));
            }
            if(F>Hz+3+Hz/5 && F<=Hz+3+2*(Hz/5))
                Held|=Sign>0?(BackLean|TurnLeft):(ForwardLean|TurnRight);
            if(F==Hz*2)
                Expect(Airborne() && FMath::Abs(Tilt())<2. && FMath::Abs(GetActorRotation().Roll)<2.,
                    TEXT("air countersteer levels cabinet"));
            if(F==Hz*4)
            {
                Expect(LaunchCount==1 && Touch==BothFeet && !bBlown && FMath::Abs(Tilt())<4.,
                    TEXT("landed on both feet after air trim"));
                Next();
            }
            break;
        }
        case 31:
            Held=Spring;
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
                Expect(!bClockEnabled && !Finished() && FMath::IsNearlyEqual(Remaining(),Mark,.001) &&
                    !bBlown && Debris.IsEmpty(),TEXT("eleven seconds without a fuse"));
                Held|=ToggleClock;
            }
            if(F==14*Hz)
                Expect(bClockEnabled && FMath::IsNearlyEqual(Remaining(),Mark-1.,.002),
                    TEXT("resume old deadline from frozen balance"));
            if(F==22*Hz)
            {
                Expect(bBlown && Debris.Num()==5 && FMath::IsNearlyEqual(BurstAt-StartedAt,21.,.05),
                    TEXT("one resumed explosion after 11 frozen seconds"));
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
            if(F==9) Held=Spring;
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
            Held=Spring;
            if(F==3) { Pose({0,0,StartHeight},{0,0,0}); Deadline=Now; }
            if(F>3) Held=Spring|ForwardLean|TurnRight|ToggleClock;
            if(F==Hz/2)
            {
                Expect(bBlown && !Touch && !LaunchCount && bClockEnabled &&
                    Body->GetPhysicsLinearVelocity().Size2D()<.2 && FMath::Abs(Tilt())<.1,TEXT("no controls after blast"));
                Next();
            }
            break;
        case 34:
            Held=(F<=Hz?Spring:TurnRight);
            if(F==Hz*2+Hz/2)
                Expect(Airborne() && GetActorLocation().Y>20 && GetActorUpVector().Z>.98 &&
                    HeadingYaw()>100. && !Flips,TEXT("sustained world yaw in air without banking or flip points"));
            if(F==4*Hz)
            {
                Expect(LaunchCount==1 && Body->IsSimulatingPhysics() && GetActorLocation().Z<175,
                    TEXT("turning landing stays dynamic"));
                Next();
            }
            break;
        case 35:
            Held=Spring;
            if(F==2) { Pose({0,0,36},{-90,0,0}); Held=0; }
            if(F>2) Held=TurnRight;
            if(F==Hz)
            {
                Expect(!Airborne() && GetActorLocation().Y<1 && !Touch,TEXT("no air steering while on cabinet side"));
                Next();
            }
            break;
        case 36:
            // Full-height drops without a countersteer, three in a single run.
            Held=0;
            if(F==1) Held|=ToggleClock;
            // Isolate the landing solver from the deliberate one-time launch bias.
            if(F==2) Pose({0,0,StartHeight},{0,0,0});
            if(F%(4*Hz)<Hz) Held|=Spring;
            if(F==Hz*12-1)
            {
                Expect(!bClockEnabled && LaunchCount==3 && Touch==BothFeet &&
                    GetActorLocation().Equals(FVector(0,0,StartHeight),.1),TEXT("three stable launches in untimed mode"));
                Held|=ToggleClock;
            }
            if(F==Hz*12) Next();
            break;
        case 37:
            // Tipped sideways resting on a muscular clay arm: must NOT falsely report Airborne().
            Held=Spring;
            if(F==2) { Pose({0,0,104},{0,0,90}); Held=0; }
            if(F>2) Held=ForwardLean;
            if(F==Hz)
            {
                Expect(!Airborne() && !Touch && GetActorLocation().Z>70,TEXT("no air steering while resting on muscular arm"));
                Next();
            }
            break;
        case 38: case 39:
        {
            const bool Front=Step==38;
            Held=F<=Hz ? Spring : (Flips ? 0 : (Front?ForwardLean:BackLean));
            if(F==Hz)
                Expect(!Flips && GetActorLocation().X>.005 && GetActorLocation().X<2. && Tilt()>0. &&
                    Tilt()<1. && Touch==BothFeet,TEXT("slight forward start, previous tricks cleared"));
            if(F==2*Hz+Hz/5)
                Expect(GetActorUpVector().Z<-.7 && !Flips && FMath::Abs(CameraYaw)<5.,
                    TEXT("inverted with stable camera, partial turn unpaid"));
            if(F==3*Hz+Hz/3)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL LOOP dir=%d flips=%d remainder=%.3f"),Step,Flips,FlipDegrees);
                Expect(Flips==1 && Airborne() && FMath::Abs(FlipDegrees)<55.,TEXT("one signed somersault with landing allowance"));
                if(!Front) { Next(); break; }
                Goal->SetWorldLocation(GetActorLocation());
                Body->SetPhysicsLinearVelocity({600,0,0});
                Deadline=Now+8.;
            }
            if(F==3*Hz+Hz/3+2)
            {
                Expect(Score.Base==1000 && Score.Speed==200 && Score.Stunts==250 &&
                    Score.TimeLeft==300 && Score.Duration==200 && Score.Total()==1950 && Awards==1,
                    TEXT("complete flip plus inclusive speed and time tiers awarded once"));
                Goal->SetRelativeLocation({700,0,119});
                Next();
            }
            break;
        }
        case 40:
            Held=Spring;
            if(F==2)
            {
                using namespace CourierTuning;
                Expect(RemainingBonus(8)==300 && RemainingBonus(7.99)==200 && RemainingBonus(6)==200 &&
                    RemainingBonus(5.99)==100 && RemainingBonus(3)==100 && RemainingBonus(2.99)==0 &&
                    DurationBonus(4)==200 && DurationBonus(4.01)==100 && DurationBonus(8)==100 &&
                    DurationBonus(8.01)==50 && DurationBonus(14)==50 && !DurationBonus(14.01),TEXT("time tier boundaries"));
                Body->SetPhysicsLinearVelocity({599,0,0});
                Goal->SetWorldLocation(GetActorLocation());
                Deadline=Now+6.;
                StartedAt=Now-8.;
            }
            if(F==4)
            {
                Expect(!Score.Stunts && !Score.Speed && Score.TimeLeft==200 && Score.Duration==100 &&
                    Score.Total()==1300 && Awards==1,TEXT("below speed threshold, independent clocks"));
                Goal->SetRelativeLocation({700,0,119});
                Next();
            }
            break;
        case 41:
        {
            auto Shift=[&](EInputEvent Event)
            {
                CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(
                    nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::LeftShift,Event,FPlatformTime::Cycles64()));
            };
            if(F==1) Held=Spring;
            if(F==2) Shift(IE_Pressed);
            if(F==6)
            {
                Expect(bSlow && FMath::IsNearlyEqual(UGameplayStatics::GetGlobalTimeDilation(this),.25f),
                    TEXT("Left Shift slows the world through Enhanced Input"));
                Mark=Remaining();
            }
            if(F==Hz+6)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL TIME %d frames elapsed=%.4f remaining delta=%.4f"),Hz,Now-StartedAt,Mark-Remaining());
                Expect(FMath::IsNearlyEqual(Mark-Remaining(),.25,.002) &&
                    FMath::IsNearlyEqual(Now-StartedAt,10.-Remaining(),.002) &&
                    FMath::IsNearlyEqual(Charge,(Now-Dt-StartedAt)/.6,.005),TEXT("quarter speed countdown, elapsed and charge"));
                Held&=~Spring;
            }
            if(F==Hz+7) Mark=Body->GetPhysicsLinearVelocity().Z;
            if(F==2*Hz+7)
            {
                Expect(LaunchCount==1 && Airborne() &&
                    FMath::IsNearlyEqual(Body->GetPhysicsLinearVelocity().Z-Mark,GetWorld()->GetGravityZ()*.25,2.),
                    TEXT("quarter speed airborne gravity"));
                Shift(IE_Released);
            }
            if(F==2*Hz+12)
            {
                Expect(!bSlow && FMath::IsNearlyEqual(Dt,1.f/Hz,.0001f),TEXT("release restores full speed"));
                Next();
            }
            break;
        }
        case 42:
            Held=SlowMotion|Spring;
            if(F==1) Held|=ToggleClock;
            if(F==4) Goal->SetWorldLocation(GetActorLocation());
            if(F==6)
            {
                Expect(!bTimeEligible && Score.Total()==1000 && !bSlow &&
                    FMath::IsNearlyEqual(Dt,1.f/Hz,.0001f),TEXT("practice excludes clock bonuses, delivery exits slow motion"));
                Goal->SetRelativeLocation({700,0,119});
                Next();
            }
            break;
        case 43:
            Held=SlowMotion|Spring;
            if(F==1) Held|=ToggleClock;
            if(F==5) Held|=Retry;
            if(F==7)
            {
                Expect(!bSlow && SlowSecondsLeft==6. && !bStarted && bClockEnabled && !Score.Total() &&
                    FMath::IsNearlyEqual(Dt,1.f/Hz,.0001f),TEXT("reset restores full speed and blocks held Shift"));
                Next();
            }
            break;
        case 44:
            Held=F<=Hz ? Spring : 0;
            if(F>Hz && F<=Hz*2) Held=ForwardLean;
            if(F>Hz*2 && F<=3*Hz) Held=BackLean;
            if(F==3*Hz+Hz/3)
            {
                Expect(!Flips && FMath::Abs(FlipDegrees)<30.,TEXT("opposite half turns cancel"));
                Next();
            }
            break;
        case 45:
            Held=0;
            if(!LaunchCount && Tilt()<16.) Held=Spring|(T>.35?ForwardLean:0);
            else if(LaunchCount && !Flips) Held=ForwardLean;
            if(F==Hz*5)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL SCORE trick total=%d flips=%d remaining=%.3f elapsed=%.3f speed=%.2f"),Score.Total(),Flips,Score.SecondsLeft,Score.Elapsed,Score.ArrivalSpeed);
                Expect(LaunchCount==1 && Flips==1 && Score.Stunts==250 && Score.Total()==1950 &&
                    Awards==1,TEXT("one jump somersault delivery from controls"));
                Next();
            }
            break;
        case 46:
            // Extra drop height gives enough time to earn two flip bonuses in one flight.
            Held=F<=Hz ? Spring : ForwardLean;
            if(F==Hz+2) Pose({0,0,8000},{0,0,0});
            if(F==Hz*5+Hz/3)
            {
                Expect(LaunchCount==1 && Airborne() && Flips==2,TEXT("two flip bonuses in a single flight"));
                Pose({3000,0,-250},{0,0,0});
            }
            if(F==Hz*5+Hz/3+2)
            {
                Expect(Finished() && !Score.Total() && !Awards,TEXT("failed delivery forfeits all pending flips"));
                Next();
            }
            break;
        case 47:
            Held=Spring;
            if(F==3 || F==6) Held|=ToggleClock;
            if(F==8) Goal->SetWorldLocation(GetActorLocation());
            if(F==10)
            {
                Expect(bClockEnabled && !bTimeEligible && Score.Total()==1000 && !Flips,
                    TEXT("turning clock back on does not grant practice time bonuses"));
                Goal->SetRelativeLocation({700,0,119});
                Next();
            }
            break;
        case 48: case 49:
        {
            // Exercise the inclusive threshold without quantizing it to a physics frame.
            const double Sign=Step==48 ? 1. : -1.;
            Held=F<=Hz ? Spring : 0;
            const int Offset=F-Hz;
            if(Offset==5 || Offset==6 || Offset==7)
            {
                if(Offset==6) Expect(Airborne() && bTrackingJump && !Flips,TEXT("299.99 degrees is below threshold"));
                if(Offset==7) Expect(Flips==1 && FMath::IsNearlyZero(FlipDegrees,.001),TEXT("300 degrees pays exactly once"));
                FlipDegrees=Sign*(Offset==5 ? 299.99 : Offset==6 ? 300. : 315.);
                LastFlightRotation=GetActorQuat();
            }
            if(Offset==8)
            {
                Expect(Flips==2 && FMath::IsNearlyEqual(FlipDegrees,Sign*15.,.001),TEXT("next 300 pays again and preserves excess"));
                Next();
            }
            break;
        }
        case 50:
        {
            // Hold Shift in the ready state, then keep holding it past exhaustion.
            Held=SlowMotion;
            if(F==Hz+1)
            {
                Expect(!bStarted && !bSlow && SlowSecondsLeft==6.,TEXT("ready Shift preserves the six second reserve"));
                Mark=GetWorld()->GetRealTimeSeconds();
            }
            if(F>Hz) Held|=Spring;
            if(F==7*Hz+1)
                Expect(bSlow && SlowSecondsLeft>0. && FMath::IsNearlyEqual(Now-StartedAt,1.5,.001),
                    TEXT("six real seconds advance game clock by 1.5 seconds"));
            if(F==7*Hz+2)
            {
                UE_LOG(LogTemp,Display,TEXT("COIL RESERVE hz=%d used=%.4f left=%.4f game=%.4f"),
                    Hz,GetWorld()->GetRealTimeSeconds()-Mark-1./Hz,SlowSecondsLeft,Now-StartedAt-Dt);
                Expect(!bSlow && SlowSecondsLeft==0. && FMath::IsNearlyEqual(Dt,1.f/Hz,.0001f),
                    TEXT("automatic normal speed at zero while held"));
                Held=Spring;
            }
            if(F==7*Hz+6)
            {
                Expect(!bSlow && !SlowSecondsLeft,TEXT("repress cannot refill or reactivate"));
                Held|=Retry;
            }
            if(F==7*Hz+7)
            {
                Expect(!bStarted && !bSlow && SlowSecondsLeft==6.,TEXT("R refills exhausted reserve"));
                Held=0;
            }
            if(F==7*Hz+10)
            {
                Expect(bStarted && bSlow && SlowSecondsLeft>5. && SlowSecondsLeft<6.,TEXT("refilled reserve can be used"));
                Next();
            }
            break;
        }
        case 51:
            Held=Spring;
            if(F<=2*Hz || F>3*Hz) Held|=SlowMotion;
            if(F==Hz) Rings[0]->SetWorldLocation(CabinetCenter());
            if(F==Hz+1) Rings[0]->SetRelativeLocation({355,0,413});
            if(F==2*Hz+1) Held|=ToggleClock;
            if(F==2*Hz+2)
                Expect(!bSlow && !bClockEnabled && Collected[0] && FMath::IsNearlyEqual(SlowSecondsLeft,4.,.001),
                    TEXT("two seconds spent and no slow refill from pickup or F6"));
            if(F==3*Hz+1)
                Expect(!bSlow && FMath::IsNearlyEqual(SlowSecondsLeft,4.,.001),
                    TEXT("released Shift preserves remaining seconds"));
            if(F==4*Hz+2)
                Expect(bSlow && !bClockEnabled && FMath::IsNearlyEqual(SlowSecondsLeft,3.,.001),
                    TEXT("practice drains the same reserve after resume"));
            if(F==7*Hz+2)
            {
                Expect(!bSlow && !SlowSecondsLeft && !bBlown && FMath::IsNearlyEqual(Dt,1.f/Hz,.0001f),
                    TEXT("two plus four seconds exhaust the same reserve"));
                Held|=ToggleClock;
            }
            if(F==7*Hz+3) Next();
            break;
        case 52:
            Held=Spring|SlowMotion;
            if(F==Hz) Deadline=Now;
            if(F==2*Hz+2)
                Expect(bBlown && bSlow && FMath::IsNearlyEqual(SlowSecondsLeft,4.,.001),
                    TEXT("blast continues current slow reserve"));
            if(F==6*Hz+2)
            {
                Expect(bBlown && !Finished() && !bSlow && !SlowSecondsLeft && FMath::IsNearlyEqual(Dt,1.f/Hz,.0001f),
                    TEXT("slow expires during post-blast flight"));
                Next();
            }
            break;
        default:
            const int32 CampaignBad=RunStageChecks(Dt);
            if(CampaignBad<0) return;
            UE_LOG(LogTemp,Display,TEXT("COIL END hz=%d failures=%d"),Hz,Bad+CampaignBad);
            FPlatformMisc::RequestExit(false);
            break;
    }
}
#endif
