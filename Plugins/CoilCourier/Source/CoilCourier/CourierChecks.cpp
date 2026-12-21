#include "Courier.h"
#if !UE_BUILD_SHIPPING
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// Fixed delta, one process per rate. No hooks run in shipping builds.
void ACourier::DriveChecks(float Dt)
{
    static const bool Check=FParse::Param(FCommandLine::Get(),TEXT("CoilCheck"));
    static const bool Photo=FParse::Param(FCommandLine::Get(),TEXT("CoilPhoto"));
    if(!Check && !Photo) return;
    static int Step=0,F=0,Bad=0;
    ++F;
    if(Photo)
    {
        if(F==110) FScreenshotRequest::RequestScreenshot(false);
        if(F>130) FPlatformMisc::RequestExit(false);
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
                Expect(Anchors==3 && Feet[0]->IsWelded() && Feet[1]->IsWelded(),TEXT("Enhanced Input + welds"));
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
            if(F==Hz) Expect(!Anchors && GetActorLocation().Z>200 && LaunchCount==1,TEXT("liftoff"));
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
        default:
            UE_LOG(LogTemp,Display,TEXT("COIL END hz=%d failures=%d"),Hz,Bad);
            FPlatformMisc::RequestExit(false);
            break;
    }
}
#endif
