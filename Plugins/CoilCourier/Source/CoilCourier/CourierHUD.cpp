#include "Courier.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Components/BoxComponent.h"

void ACourierHUD::DrawHUD()
{
    Super::DrawHUD();
    ACourier* P=Cast<ACourier>(GetOwningPawn());
    if(!P || !P->Goal || !Canvas) return;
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
    const float Bottom=H/U;
    const auto Red=FLinearColor(1.f,.16f,.07f);
    if(!P->Finished())
    {
        Box(0,18,226,67,Ink);
        const bool Timed=P->bClockEnabled;
        const double Clock=FMath::CeilToDouble(P->Remaining()*10.)/10.;
        Box(0,18,226,4,!Timed?Mint:Clock<=3?Red:Gold);
        if(Timed) Label(FString::Printf(TEXT("%04.1f  s"),Clock),0,51,1.95f,Clock<=3?Red:White);
        else Label(TEXT("시간 무제한"),0,51,1.4f,Mint);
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
    Label(P->bSide?TEXT("02   /   오른쪽 30°"):TEXT("01   /   정면 7 m"),-463,52,1.2f,White);
    Box(480,25,270,54,Ink);
    const double Angle=FMath::Abs(P->Tilt())<0.05?0.:P->Tilt();
    Label(FString::Printf(TEXT("기울기  %.1f°"),Angle),480,52,1.26f,White);
    if(P->bSide && !P->Finished())
    {
        const double Yaw=FRotator::NormalizeAxis(P->CameraYaw);
        Box(480,82,270,40,Ink);
        Label(FString::Printf(TEXT("방향  %.1f°  /  30°"),Yaw),480,102,1.f,
            FMath::Abs(Yaw-30)<6?Mint:White);
    }
    if(P->Finished())
    {
        Box(0,20,558,93,Ink);
        Box(0,20,558,6,P->Score?Mint:Red);
        const FString Result=P->Score?FString::Printf(TEXT("%s   +%s"),P->Score==700?TEXT("폭발 배달"):TEXT("일반 배달"),
            P->Score==700?TEXT("700"):TEXT("1,000")):FString(TEXT("배달 실패  /  "))+P->Failure;
        Label(Result,0,68,1.64f,P->Score?Mint:Red);
        Box(0,Bottom-96,380,62,Ink);
        Label(TEXT("R 키로 다시 도전"),0,Bottom-65,1.23f,White);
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
        Label(TEXT("WASD 또는 Space로 출발"),0,Bottom-146,1.21f,Mint);
        Label(TEXT("A/D 회전    ·    W/S 기울이기    ·    Space 충전 후 놓기"),0,Bottom-117,.93f,White);
    }
    if(P->Airborne())
    {
        Box(0,Bottom-151,606,47,Ink);
        Label(TEXT("공중 조절     W/S 앞뒤    ·    A/D 좌우    ·    발부터 착지"),0,Bottom-128,1.f,Mint);
    }
    else if(P->bStarted && !P->Finished() && !P->bBlown)
    {
        Box(0,Bottom-151,572,47,Ink);
        if(!P->Touch) Label(TEXT("본체가 넘어졌어요   ·   R 재시작"),0,Bottom-128,1.05f,Gold);
        else if(P->Touch!=ACourier::BothFeet)
            Label(TEXT("한 발 접지    ·    발사 속력 70%"),0,Bottom-128,1.05f,Gold);
        else Label(TEXT("W/S 기울이기   ·   A/D 회전   ·   Space 놓아 발사"),0,Bottom-128,1.05f,White);
    }
    if(P->bBlown)
    {
        Box(0,Bottom-162,460,48,Ink);
        Label(TEXT("폭발!   본체가 도착하면 700점"),0,Bottom-138,1.14f,Gold);
    }
    Box(-529,Bottom-79,168,47,Ink);
    Label(TEXT("R   재시작"),-529,Bottom-55,1.05f,White);
    if(!P->bStarted)
    {
        Box(520,Bottom-79,189,47,Ink);
        Label(TEXT("T   코스 전환"),520,Bottom-55,1.05f,White);
    }
}
