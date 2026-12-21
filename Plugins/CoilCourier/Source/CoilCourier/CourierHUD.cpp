#include "Courier.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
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
    Box(-463,25,308,54,Ink);
    Box(-614,25,6,54,Mint);
    Label(P->bSide?TEXT("02   /   오른쪽 30°"):TEXT("01   /   정면 7 m"),-463,52,1.2f,White);
    Box(480,25,270,54,Ink);
    Label(FString::Printf(TEXT("기울기  %+.1f°"),P->Tilt()),480,52,1.2f,White);
    Box(0,Bottom-92,696,67,Ink);
    for(int I=0;I<2;++I)
    {
        const int Bit=1<<I;
        const TCHAR* T=(P->Anchors&Bit)?TEXT("고정"):(P->Touch&Bit)?TEXT("닿음"):TEXT("공중");
        Label(FString::Printf(TEXT("%s   %s"),I?TEXT("우클릭"):TEXT("좌클릭"),T),I?244:-244,
            Bottom-58,1.12f,(P->Anchors&Bit)?Mint:White);
    }
    Label(FString::Printf(TEXT("SPACE    %d%%"),FMath::RoundToInt(P->Charge*100)),0,Bottom-70,.91f,Gold);
    Box(0,Bottom-51,252,10,FLinearColor(.1f,.16f,.24f));
    if(P->Charge>0) Box(126*(P->Charge-1),Bottom-51,252*P->Charge,10,Gold);
    if(!P->bStarted)
    {
        Box(0,Bottom-186,668,80,Ink);
        Label(TEXT("양쪽 클릭으로 발 고정"),0,Bottom-161,1.31f,Mint);
        Label(TEXT("한 발  A/D 회전    ·    W/S 기울이기    ·    Space 충전 후 놓기"),0,Bottom-128,.93f,White);
    }
    Label(TEXT("R   재시작"),-529,Bottom-55,1,White);
    if(!P->bStarted) Label(TEXT("T   코스 전환"),520,Bottom-55,1,White);
}
