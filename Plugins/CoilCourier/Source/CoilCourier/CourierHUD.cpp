#include "Courier.h"
#include "StageData.h"
#include "CourierTuning.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Components/BoxComponent.h"

void ACourierHUD::DrawHUD()
{
    Super::DrawHUD();
#if !UE_BUILD_SHIPPING
    static const bool Overview=FParse::Param(FCommandLine::Get(),TEXT("CoilOverview"));
    if(Overview) return;
#endif
    ACourier* P=Cast<ACourier>(GetOwningPawn());
    if(!P || !P->Goal || !Canvas || P->bHideHUD) return;
    float W=Canvas->SizeX,H=Canvas->SizeY,U=FMath::Min(W/1280,H/720);
    const FLinearColor Ink(.009f,.018f,.049f,.94f),Mint(.08f,1,.66f),Gold(1,.63f,.06f),White(.97f,.98f,1);
    auto Box=[&](float X,float Y,float B,float D,FLinearColor C)
    { DrawRect(C,W/2+(X-B/2)*U,Y*U,B*U,D*U); };
    auto Label=[&](FString S,float X,float Y,float Scale,FLinearColor C)
    {
        float A,B; auto* Font=GEngine->GetLargeFont();
        GetTextSize(S,A,B,Font,Scale*U);
        DrawText(S,C,W/2+X*U-A/2,Y*U-B/2,Font,Scale*U);
    };
    const Stages::FStage* Course=P->Stage ? &Stages::Layouts[P->Stage-1] : nullptr;
    const float Bottom=H/U;
    if(Course && (P->Held&ViewMap))
    {
        Box(0,20,512,47,Ink);
        Label(FString::Printf(TEXT("STAGE %02d   /   %s"),P->Stage,Course->Title),0,43,1.16f,Mint);
        Box(0,Bottom-82,672,59,Ink);
        Label(Course->Hint,0,Bottom-63,1.03f,White);
        const FString Status=P->bStarted && !P->Finished() && P->bClockEnabled
            ? FString::Printf(TEXT("남은 시간  %.1f초     ·     Tab 떼기   돌아가기"),P->Remaining())
            : FString(TEXT("Tab 떼기   돌아가기"));
        Label(Status,0,Bottom-37,.95f,Gold);
        return;
    }
    const auto Red=FLinearColor(1.f,.16f,.07f);
    constexpr float FlipY=193.f;
    const bool ShowFlips=P->Flips || P->Airborne();
    if(!P->Finished())
    {
        Box(0,18,226,67,Ink);
        const bool Timed=P->bClockEnabled;
        const double Clock=FMath::CeilToDouble(P->Remaining()*10.)/10.;
        Box(0,18,226,4,!Timed?Mint:Clock<=3?Red:Gold);
        if(Timed) Label(FString::Printf(TEXT("%04.1f  s"),Clock),0,51,1.95f,Clock<=3?Red:White);
        else Label(TEXT("시간 무제한"),0,51,1.4f,Mint);
        const double Speed=P->Body->GetPhysicsLinearVelocity().Size();
        Box(480,82,270,40,Ink);
        Label(FString::Printf(TEXT("속력  %.2f  /  %.0f m/s"),Speed*.01,CourierTuning::FastArrival*.01),
            480,102,1.f,Speed>=CourierTuning::FastArrival?Gold:White);
        // The slow-motion reserve uses real seconds, separate from the bomb clock.
        const double Left=P->SlowSecondsLeft;
        const bool Empty=Left<=0.;
        const FLinearColor Gauge=Left<=1. ? Red : P->bSlow ? Gold : Mint;
        const FString SlowText=Empty ? TEXT("슬로우 소진") : P->bSlow
            ? FString::Printf(TEXT("슬로우  ×%.2f"),CourierTuning::SlowFactor)
            : FString(TEXT("왼쪽 Shift  슬로우"));
        Box(480,125,270,65,Ink);
        Label(SlowText,447,145,1.f,Empty || P->bSlow ? Gauge : White);
        Label(FString::Printf(TEXT("%.1f초"),FMath::CeilToDouble(Left*10.)/10.),572,145,1.1f,Gauge);
        constexpr float Width=238.f;
        constexpr double Capacity=CourierTuning::SlowBudgetSeconds;
        static_assert(Capacity>0.);
        const float Fill=Width*FMath::Clamp(Left/Capacity,0.,1.);
        Box(480,165,Width,12,FLinearColor(.085f,.14f,.21f));
        if(Fill>0) Box(480-(Width-Fill)/2,165,Fill,12,Gauge);
        for(int I=1;I<Capacity;++I)
            Box(480-Width/2+Width*I/Capacity,165,2,12,Ink);
        if(ShowFlips)
        {
            Box(480,FlipY,270,46,Ink);
            Label(FString::Printf(TEXT("공중제비   %d회   +%d"),P->Flips,P->Flips*CourierTuning::FlipPoints),
                480,FlipY+20,1.05f,Mint);
            if(P->bTrackingJump && !P->bBlown)
            {
                const float FlipFill=270.f*FMath::Abs(P->FlipDegrees)/CourierTuning::DegreesPerFlip;
                Box(345+FlipFill/2,FlipY+41,FlipFill,5,Gold);
            }
        }
        if(!P->bBlown)
        {
            Box(-463,82,308,40,Ink);
            Label(Timed?TEXT("F6   시간제한 끄기"):
                FString::Printf(TEXT("F6   시간제한 켜기  ·  %.1f초"),Clock),-463,102,1.f,Timed?White:Mint);
            static const TCHAR* VistaNames[]={TEXT("도시  낮"),TEXT("숲·호수  오전"),TEXT("사막  석양")};
            Box(-463,125,308,38,Ink);
            Label(FString::Printf(TEXT("V   배경  ·  %s"),VistaNames[FMath::Clamp(P->Vista,0,2)]),-463,144,.95f,Gold);
        }
        if(GetWorld()->GetTimeSeconds()<P->BonusUntil && !P->bBlown)
        {
            Box(0,107,178,52,Ink);
            Label(TEXT("+ 2.0 s"),0,133,1.4f,Mint);
        }
    }
    const FVector Door=P->Goal->GetComponentLocation();
    FVector2D XY;
    const bool Visible=PlayerOwner->ProjectWorldLocationToScreen(Door,XY,true);
    if(!P->Finished() && (!Visible || XY.X<=0 || XY.X>=W || XY.Y<=0 || XY.Y>=H))
    {
        const FVector Dir=FRotator(0,P->CameraYaw-21,0).UnrotateVector(Door-P->GetActorLocation());
        const float Side=Dir.Y>=0 ? 1.f:-1.f;
        const float X=Side*(W/U/2-85);
        Box(X,Bottom/2-26,144,52,Ink);
        Label(Side>0?TEXT("현관  >>"):TEXT("<<  현관"),X,Bottom/2,1.3f,Mint);
    }
    Box(-463,25,308,54,Ink);
    Box(-614,25,6,54,Mint);
    if(Course)
    {
        Label(FString::Printf(TEXT("STAGE %02d   /   %s"),P->Stage,Course->Title),
            -463,52,P->Stage==10?.84f:.99f,White);
        if(!P->Finished() && !P->bBlown)
        {
            int32 Count=0;
            for(bool Taken:P->Collected) Count+=Taken;
            Box(-463,166,308,38,Ink);
            Label(FString::Printf(TEXT("회중시계   %d / %d     ·     +2초"),Count,P->Rings.Num()),-463,185,.98f,Mint);
        }
    }
    else Label(P->bSide?TEXT("연습   /   오른쪽 30°"):TEXT("연습   /   정면 7 m"),-463,52,1.2f,White);
    Box(480,25,270,54,Ink);
    const double Angle=FMath::Abs(P->Tilt())<0.05?0.:P->Tilt();
    Label(FString::Printf(TEXT("기울기  %.1f°"),Angle),480,52,1.26f,White);
    if((P->bSide || (Course && P->Stage>1)) && !P->Finished())
    {
        const double Yaw=FRotator::NormalizeAxis(P->CameraYaw);
        const float Y=ShowFlips ? FlipY+49 : FlipY;
        Box(480,Y,270,40,Ink);
        if(Course)
            Label(FString::Printf(TEXT("방향  %+.1f°"),Yaw),480,Y+20,1.f,White);
        else
            Label(FString::Printf(TEXT("방향  %.1f°  /  30°"),Yaw),480,Y+20,1.f,
                FMath::Abs(Yaw-30)<6?Mint:White);
    }
    if(P->Finished())
    {
        const FCourierScore& S=P->Score;
        Box(0,20,558,85,Ink);
        Box(0,20,558,5,S.Base?Mint:Red);
        if(S.Base)
        {
            Label(FString::Printf(TEXT("%s     %d점"),P->bBlown?TEXT("폭발 배달"):TEXT("일반 배달"),S.Total()),
                0,63,1.75f,Mint);
            Box(-437,100,360,250,Ink);
            Box(-437,100,360,4,Gold);
            Label(TEXT("점수 내역"),-437,126,1.08f,Mint);
            Box(-437,145,320,1,FLinearColor(.22f,.29f,.37f));
            auto Row=[&](int I,const FString& Text,int32 Points)
            {
                Label(Text,-478,168+39*I,1.04f,White);
                Label(FString::Printf(TEXT("+%d"),Points),-314,168+39*I,1.1f,Points?Gold:White);
            };
            Row(0,TEXT("기본 배달"),S.Base);
            Row(1,FString::Printf(TEXT("공중제비  %d회"),P->Flips),S.Stunts);
            Row(2,P->bTimeEligible?FString::Printf(TEXT("남은 시간  %.2f초"),S.SecondsLeft):FString(TEXT("남은 시간  ·  연습")),S.TimeLeft);
            Row(3,FString::Printf(TEXT("소요 시간  %.2f초"),S.Elapsed),S.Duration);
            Row(4,FString::Printf(TEXT("도착 속력  %.2f m/s"),S.ArrivalSpeed*.01),S.Speed);
        }
        else Label(FString(TEXT("배달 실패  /  "))+P->Failure,0,63,1.6f,Red);
        Box(0,Bottom-96,Course && P->Score.Base ? 580 : 380,62,Ink);
        Label(Course && P->Score.Base ? (P->Stage==10 ? TEXT("마지막 배달 완료!    Enter   처음부터    ·    R   다시 도전")
            : TEXT("Enter   다음 스테이지    ·    R   다시 도전")) : TEXT("R 키로 다시 도전"),0,Bottom-65,1.1f,White);
        return;
    }
    Box(0,Bottom-92,696,67,Ink);
    for(int I=0;I<2;++I)
    {
        const int Bit=1<<I;
        const bool Contact=(P->Touch&Bit)!=0;
        const TCHAR* T=P->bBlown?TEXT("분리"):Contact?TEXT("접지"):TEXT("공중");
        Label(FString::Printf(TEXT("%s   %s"),I?TEXT("오른발"):TEXT("왼발"),T),I?244:-244,
            Bottom-58,1.12f,Contact?Mint:White);
    }
    Label(FString::Printf(TEXT("SPACE    %d%%"),FMath::RoundToInt(P->Charge*100)),0,Bottom-70,.91f,Gold);
    Box(0,Bottom-51,252,10,FLinearColor(.1f,.16f,.24f));
    if(P->Charge>0) Box(126*(P->Charge-1),Bottom-51,252*P->Charge,10,Gold);
    if(!P->bStarted)
    {
        Box(0,Bottom-165,668,63,Ink);
        Label(Course?Course->Hint:TEXT("WASD 또는 Space로 출발"),0,Bottom-146,1.12f,Mint);
        Label(TEXT("A/D 회전    ·    W/S 기울이기    ·    Space 충전 후 놓기"),0,Bottom-117,.93f,White);
    }
    if(P->Airborne())
    {
        Box(0,Bottom-151,606,47,Ink);
        Label(FString::Printf(TEXT("W/S 길게   공중제비 %.0f°    ·    A/D 좌우 회전"),CourierTuning::DegreesPerFlip),0,Bottom-128,1.f,Mint);
    }
    else if(P->bStarted && !P->Finished() && !P->bBlown)
    {
        Box(0,Bottom-151,572,47,Ink);
        if(!P->Touch) Label(P->bClockEnabled ? (Course ? TEXT("폭발하면 몸통만 날아갑니다") : TEXT("누워서 폭발 배달을 노려보세요!"))
            : TEXT("F6으로 시간을 켜서 폭발 배달에 도전하세요"),0,Bottom-128,1.05f,Gold);
        else if(P->Touch!=ACourier::BothFeet)
            Label(TEXT("한 발 접지    ·    발사 속력 70%"),0,Bottom-128,1.05f,Gold);
        else Label(TEXT("W/S 기울이기   ·   A/D 회전   ·   Space 놓아 발사"),0,Bottom-128,1.05f,White);
    }
    if(P->bBlown)
    {
        Box(0,Bottom-162,460,48,Ink);
        Label(TEXT("폭발!   본체가 도착하면 기본 700점"),0,Bottom-138,1.14f,Gold);
    }
    Box(-529,Bottom-79,168,47,Ink);
    Label(TEXT("R   재시작"),-529,Bottom-55,1.05f,White);
    if(!P->bStarted)
    {
        Box(495,Bottom-92,238,67,Ink);
        Label(Course?TEXT("T   다음  ·  1~0   선택"):TEXT("T   연습 코스 전환"),495,Bottom-70,.98f,White);
        Label(Course?TEXT("Tab   지도   ·   C   연습장"):TEXT("C   캠페인"),495,Bottom-45,.92f,Mint);
    }
}
