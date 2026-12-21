#include "Courier.h"
#include "CourierTuning.h"
#if !UE_BUILD_SHIPPING
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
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
    static const bool VistaPhoto=FParse::Param(FCommandLine::Get(),TEXT("CoilVistaPhoto"));
    static const bool CharPhoto=FParse::Param(FCommandLine::Get(),TEXT("CoilCharPhoto"));
    if(!Check && !Photo && !VistaPhoto && !CharPhoto) return;
    static int Step=0,F=0,Bad=0;
    static double Mark=0;
    ++F;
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
        if(F>400 && F<=1001) Held=Spring|(F>960 ? ForwardLean:0);
        if(F==1270) Held=ToggleClock;
        if(F>1280 && F<1301) Held=TurnRight;
        if(F>1330) FPlatformMisc::RequestExit(false);
        return;
    }
    const int Hz=FMath::RoundToInt(1.f/Dt);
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
                    Body->GetPhysicsLinearVelocity().Z>750 && Body->GetPhysicsLinearVelocity().Z<790,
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
                Expect(Score==1000 && Awards==1 && !bBlown,TEXT("goal beats deadline, single award"));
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
                Pickup->SetWorldLocation(GetActorLocation());
            }
            if(F==7)
            {
                Expect(!Score && !bConsumed && bBlown && Debris.Num()==5 &&
                    FVector::Dist(Debris[0]->GetActorLocation(),Goal->GetComponentLocation())<95,TEXT("debris ignored, bonus disabled"));
                Pickup->SetRelativeLocation({355,0,413});
                Pose({700,0,150},{0,0,0});
            }
            if(F==11) { Expect(Score==700 && Awards==1,TEXT("burst delivery")); Next(); }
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
                Expect(Reversed && Score==700 && Awards==1,TEXT("side wall rebound then goal"));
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
                UE_LOG(LogTemp,Display,TEXT("COIL RANGE hz=%d x=%.2f cm"),Hz,Range);
                Expect(FMath::Abs(Range-723.9)<25 && bConsumed && LaunchCount==1,TEXT("flight and airborne pickup"));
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
            Held=Spring;
            if(F==3 && Step==16) Deadline=Now;
            if(F==5) { Pose({3000,0,-250},{0,0,0}); }
            if(F==9) { Expect(Finished() && !Score && bBlown==(Step==16),TEXT("fall")); Next(); }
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
                Expect(Finished() && !Score && (Step==17?Rest>=.75:Rest==0),TEXT("rest / flight timeout"));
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
                Expect(Score==1000 && LaunchCount==1,TEXT("normal from controls"));
                Next();
            }
            break;
        case 20:
            Held=Spring;
            if(T>9.34) Held|=ForwardLean;
            if(!bBlown && F==10*Hz) UE_LOG(LogTemp,Display,TEXT("COIL BURST tilt=%.2f"),Tilt());
            if(T>14.1)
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
                Held=Spring;
                if(T<.42) Held|=TurnRight;
                if(T>0.61) Held|=ForwardLean;
                if(LaunchCount || Tilt()>=27.) Held=0;
                if(T>4.4)
                {
                    Expect(LaunchCount==1 && Score==1000,TEXT("turn to right porch and deliver"));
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
                Expect(Score==1000 && Awards==1,TEXT("high speed cabinet sweep"));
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
            if(F>Hz+3 && F<=Hz+3+Hz/5)
                Held|=Sign>0?(ForwardLean|TurnRight):(BackLean|TurnLeft);
            if(F==Hz+4+Hz/5)
            {
                const FVector V=Body->GetPhysicsLinearVelocity();
                UE_LOG(LogTemp,Display,TEXT("COIL AIR vx=%.2f vy=%.2f vz=%.2f roll=%.2f"),V.X,V.Y,V.Z,GetActorRotation().Roll);
                Expect(Airborne() && V.X*Sign>11 && V.Y*Sign>11 &&
                    Tilt()*Sign>6 && GetActorRotation().Roll*Sign>6 &&
                    FMath::Abs(V.Z-(CourierTuning::FullLaunch+GetWorld()->GetGravityZ()*(F-Hz-1)*Dt))<4.,TEXT("air trim pitch roll and planar speed, no lift"));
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
                Expect(!bClockEnabled && Touch==BothFeet && FMath::IsNearlyEqual(Remaining(),Mark,.001) &&
                    !bBlown && Debris.IsEmpty(),TEXT("eleven seconds without a fuse"));
                Held|=ToggleClock;
            }
            if(F==14*Hz)
                Expect(bClockEnabled && FMath::IsNearlyEqual(Remaining(),Mark-1.,.002),
                    TEXT("resume old deadline from frozen balance"));
            if(F==22*Hz)
            {
                Expect(bBlown && !Finished() && Debris.Num()==5,TEXT("one resumed explosion"));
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
            if(F==3) Deadline=Now;
            if(F>3) Held=Spring|ForwardLean|TurnRight|ToggleClock;
            if(F==Hz/2)
            {
                Expect(bBlown && !Touch && !LaunchCount && bClockEnabled &&
                    Body->GetPhysicsLinearVelocity().Size2D()<.2 && FMath::Abs(Tilt())<.1,TEXT("no controls after blast"));
                Next();
            }
            break;
        case 34:
            // Maintain lateral input for the entire flight. A missing angular
            // limit would roll a full-charge jump almost upside down.
            Held=(F<=Hz?Spring:TurnRight);
            if(F==Hz*2+Hz/2)
                Expect(Airborne() && GetActorLocation().Y>100 && GetActorUpVector().Z>.56 &&
                    GetActorRotation().Roll>48,TEXT("sustained steering without rollover"));
            if(F==4*Hz)
            {
                Expect(LaunchCount==1 && Body->IsSimulatingPhysics() && GetActorLocation().Z<175,
                    TEXT("skew landing stays dynamic"));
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
        default:
            UE_LOG(LogTemp,Display,TEXT("COIL END hz=%d failures=%d"),Hz,Bad);
            FPlatformMisc::RequestExit(false);
            break;
    }
}
#endif
