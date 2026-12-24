#include "Courier.h"
#include "CourierMenuLayout.h"
#include "CourierTuning.h"
#include "StageData.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"

namespace CourierMenu
{
static FLinearColor Color(uint32 RGB)
{
    return FLinearColor::FromSRGBColor(FColor(RGB>>16,RGB>>8,RGB));
}

static const FLinearColor Ink=Color(0x111933), Cream=Color(0xfffdf5), Red=Color(0xff2438),
    Mint=Color(0x00f5b8), Gold=Color(0xffd21a), Panel=Color(0x1b2950);

static UTexture2D* MakeSunburst()
{
    constexpr int W=1280,H=720;
    TArray64<uint8> Data;
    Data.SetNumUninitialized(W*H*4);
    for(int Y=0;Y<H;++Y)
    {
        for(int X=0;X<W;++X)
        {
            const float DX=X-962.f,DY=Y-398.f;
            const float Radius=FMath::Sqrt(DX*DX+DY*DY);
            const float Warm=FMath::Clamp(1.34f-Radius/845.f,0.f,1.f);
            const float Alt=FMath::Sin(FMath::Atan2(DY,DX)*18.f);
            const float Ray=FMath::Clamp(Alt*18.f,0.f,1.f);
            float R=FMath::Lerp(57.f,255.f,Warm)+Ray*31;
            float G=FMath::Lerp(164.f,222.f,Warm)+Ray*23;
            float B=FMath::Lerp(245.f,121.f,Warm)+Ray*29;
            const float Dot=FMath::Square(X%24-12)+FMath::Square(Y%24-12);
            const float Shade=1.f-.115f*FMath::Clamp((18.f-Dot)*.13f,0.f,1.f);
            FColor Pixel(FMath::Min(255.f,R*Shade),FMath::Min(255.f,G*Shade),FMath::Min(255.f,B*Shade));
            if(Radius<281.f) Pixel=Radius<273.f ? FColor(255,250,217) : FColor(17,25,51);
            FMemory::Memcpy(Data.GetData()+4*(Y*W+X),&Pixel,4);
        }
    }
    UTexture2D* Tex=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Data);
    Tex->SRGB=true;
    Tex->UpdateResource();
    return Tex;
}

static void Star(TArray<FCanvasUVTri>& Mesh,FVector2D Center,float R,FLinearColor Tint,int Tips=5)
{
    auto Point=[&](int I)
    {
        const float Angle=UE_PI*I/Tips-UE_HALF_PI;
        return Center+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*(I%2 ? R*.5f : R);
    };
    for(int I=0; I<2*Tips; ++I)
    {
        FCanvasUVTri& T=Mesh.AddDefaulted_GetRef();
        T.V0_Pos=Center; T.V1_Pos=Point(I); T.V2_Pos=Point(I+1);
        T.V0_Color=T.V1_Color=T.V2_Color=Tint;
        T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
    }
}

struct FPainter
{
    UCanvas* Canvas;
    ACourierHUD* Hud;
    UFont* Bold;
    UFont* Body;
    FMenuFrame Frame;
    TSharedRef<FSlateFontMeasure> Measure;
    FVector2D At(float X,float Y) const { return Frame.Origin+FVector2D(X,Y)*Frame.Scale; }
    void Box(float X,float Y,float W,float H,FLinearColor Tint)
    {
        FVector2D P=At(X,Y);
        Hud->DrawRect(Tint,P.X,P.Y,W*Frame.Scale,H*Frame.Scale);
    }
    void Badge(FMenuRect B,FLinearColor Tint,FLinearColor Edge=Ink,float Border=5.f,float Shadow=6.f)
    {
        if(Shadow>0) Box(B.X+Shadow,B.Y+Shadow,B.W,B.H,Ink);
        Box(B.X,B.Y,B.W,B.H,Edge);
        Box(B.X+Border,B.Y+Border,B.W-Border*2,B.H-Border*2,Tint);
    }
    void Image(UTexture2D* Tex,FMenuRect B,bool Crop=false,FLinearColor Tint=FLinearColor::White,float Angle=0)
    {
        if(!Tex) return;
        FVector2D UV(1,1);
        if(Crop)
        {
            const float Ratio=(B.W/B.H)*Tex->GetSizeY()/FMath::Max(1,Tex->GetSizeX());
            UV=FVector2D(FMath::Min(1.f,Ratio),FMath::Min(1.f,1.f/Ratio));
        }
        Canvas->K2_DrawTexture(Tex,At(B.X,B.Y),FVector2D(B.W,B.H)*Frame.Scale,
            (FVector2D(1,1)-UV)*.5,UV,Tint,BLEND_Translucent,Angle,FVector2D(.5,.5));
    }
    void Text(const FString& Str,float X,float Y,float Size,float Width,FLinearColor Fill,
              bool Display=false,float Anchor=0.f,float Outline=0.f,FLinearColor Shadow=Ink)
    {
        FSlateFontInfo Info(Display?Bold:Body,FMath::RoundToInt(Size*.75f*Frame.Scale),FName(TEXT("Regular")));
        FVector2D Dims=Measure->Measure(Str,Info);
        const float Limit=Width*Frame.Scale;
        if(Dims.X>Limit)
        {
            Info.Size=FMath::Max(1,FMath::FloorToInt(Info.Size*Limit/Dims.X));
            Dims=Measure->Measure(Str,Info);
        }
        const FVector2D Pos=At(X,Y)-FVector2D(Dims.X*Anchor,Dims.Y*.5);
        const FText Label=FText::FromString(Str);
        auto Stamp=[&](FVector2D Offset,FLinearColor Tint)
        {
            FCanvasTextItem Item(Pos+Offset,Label,Info,Tint);
            Canvas->DrawItem(Item);
        };
        if(Outline>0)
        {
            const float Rad=Outline*Frame.Scale;
            for(int Pass=0;Pass<2;Pass++)
            {
                const FVector2D Offset=Pass==0 ? FVector2D(.9,1.16)*Rad : FVector2D::ZeroVector;
                for(int I=0; I<12; ++I)
                {
                    float A=I*UE_PI/6.f;
                    Stamp(Offset+FVector2D(FMath::Cos(A),FMath::Sin(A))*Rad,Pass==0 ? Shadow : Ink);
                }
                Stamp(Offset,Pass==0 ? Shadow : Ink);
            }
        }
        Stamp(FVector2D::ZeroVector,Fill);
    }
    void Tilt(float X,float Y,float Degrees)
    {
        const FVector2D P=At(X,Y);
        Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(FVector(-P.X,-P.Y,0)) *
            FRotationMatrix(FRotator(0,Degrees,0)) * FTranslationMatrix(FVector(P.X,P.Y,0)));
    }
    void EndTilt() { Canvas->Canvas->PopTransform(); }
    void Lock(float X,float Y,float S)
    {
        auto Bar=[&](float DX,float DY,float W,float H,FLinearColor Col)
        {
            Box(X+DX*S,Y+DY*S,W*S,H*S,Col);
        };
        Bar(-21,-34,42,37,Ink);
        Bar(-17,-30,34,29,Cream);
        Bar(-10,-23,20,20,Ink);
        Bar(-30,-12,64,52,Ink);
        Bar(-26,-8,52,40,Gold);
        Bar(-26,25,52,7,Color(0xff9426));
        Bar(-21,-5,30,4,Cream);
        Bar(-6,3,12,11,Ink);
        Bar(-3,12,6,8,Ink);
    }
    void LockedCard(FMenuRect B,int32 Number,UTexture2D* Thumb)
    {
        Badge(B,Color(0x202947),Ink,4,5);
        Image(Thumb,{B.X+4,B.Y+4,B.W-8,118},true,Color(0x444e72));
        Box(B.X+4,B.Y+4,B.W-8,118,FLinearColor(.01f,.016f,.05f,.45f));
        Text(FString::Printf(TEXT("%02d"),Number),B.X+14,B.Y+23,22,44,Cream,true);
        const float CX=B.X+B.W/2;
        Tilt(CX,B.Y+74,-6);
        Lock(CX,B.Y+74,0.95f);
        EndTilt();
        Tilt(CX,B.Y+148,-4);
        Badge({B.X+22,B.Y+128,B.W-44,38},Gold,Ink,3,4);
        Text(TEXT("LOCKED"),CX,B.Y+147,19,120,Ink,true,.5f);
        EndTilt();
        Text(FString::Printf(TEXT("%02d 클리어 후 잠금 해제"),Number-1),CX,B.Y+206,16,B.W-20,Color(0xbcc5dc),false,.5f);
    }
    void Iris(UTexture2D* Background,float Radius)
    {
        const FVector2D Center(962,398);
        TArray<FCanvasUVTri> Mesh;
        auto Tri=[&](FVector2D A,FVector2D B,FVector2D C)
        {
            FCanvasUVTri& T=Mesh.AddDefaulted_GetRef();
            T.V0_Pos=At(A.X,A.Y); T.V1_Pos=At(B.X,B.Y); T.V2_Pos=At(C.X,C.Y);
            const FVector2D Size(1280,720);
            T.V0_UV=A/Size; T.V1_UV=B/Size; T.V2_UV=C/Size;
            T.V0_Color=T.V1_Color=T.V2_Color=FLinearColor::White;
        };
        const FVector2D Corner[]={{0,0},{1280,0},{1280,720},{0,720},{0,0}};
        auto Inner=[&](FVector2D V)
        {
            const FVector2D Delta=V-Center;
            return Center+Delta*FMath::Min(1.,Radius/Delta.Size());
        };
        for(int Side=0;Side<4;Side++)
        {
            FVector2D A=Corner[Side];
            for(int I=1;I<=96;I++)
            {
                const FVector2D B=FMath::Lerp(Corner[Side],Corner[Side+1],I/96.);
                Tri(A,B,Inner(B));
                Tri(A,Inner(B),Inner(A));
                A=B;
            }
        }
        Canvas->K2_DrawTriangle(Background,MoveTemp(Mesh));
    }
    void Stars(float X,float Y,float R,int32 N)
    {
        const FVector2D P=At(X,Y);
        Hud->DrawStars(P.X,P.Y,R*Frame.Scale,N);
    }
    void Circle(float CX,float CY,float R,FLinearColor Tint,int32 Segs=24)
    {
        TArray<FCanvasUVTri> Mesh;
        Mesh.Reserve(Segs);
        const FVector2D C=At(CX,CY);
        const float Rad=R*Frame.Scale;
        for(int32 I=0; I<Segs; ++I)
        {
            const float A0=2.f*UE_PI*I/Segs;
            const float A1=2.f*UE_PI*(I+1)/Segs;
            FCanvasUVTri& T=Mesh.AddDefaulted_GetRef();
            T.V0_Pos=C;
            T.V1_Pos=C+FVector2D(FMath::Cos(A0),FMath::Sin(A0))*Rad;
            T.V2_Pos=C+FVector2D(FMath::Cos(A1),FMath::Sin(A1))*Rad;
            T.V0_Color=T.V1_Color=T.V2_Color=Tint;
            T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
        }
        Canvas->K2_DrawTriangle(nullptr,MoveTemp(Mesh));
    }
    void Keycap(float X,float Y,float W,float H,const FString& Label,FLinearColor Fill=Cream,FLinearColor TextCol=Ink)
    {
        Badge({X,Y,W,H},Fill,Ink,4.f,5.f);
        Box(X+4,Y+H-10,W-8,6,FLinearColor(0.f,0.f,0.f,0.16f));
        Text(Label,X+W*.5f,Y+H*.5f-2.f,H>42.f?22.f:18.f,W-16.f,TextCol,true,.5f);
    }
    void ObjectIcon(int32 Kind,float CX,float CY)
    {
        Badge({CX-44,CY-44,88,88},Color(0x131d3a),Ink,4,4);
        if(Kind==0)
        {
            Box(CX-28,CY+22,56,10,Color(0x138878));
            Box(CX-30,CY+18,60,5,Mint);
            Box(CX-24,CY-14,48,34,Cream);
            Box(CX-16,CY-6,32,26,Color(0x19a896));
            Box(CX-28,CY-20,7,42,Mint);
            Box(CX+21,CY-20,7,42,Mint);
            Box(CX-28,CY-22,56,7,Mint);
            Tilt(CX,CY-32,45); Box(CX-7,CY-34,14,5,Mint); EndTilt();
            Tilt(CX,CY-32,-45); Box(CX-7,CY-34,14,5,Mint); EndTilt();
        }
        else if(Kind==1)
        {
            Circle(CX,CY,35,FLinearColor(.30f,.92f,1.f,.26f),28);
            Circle(CX-15,CY-16,7,FLinearColor(1,1,1,.65f),14);
            Box(CX-6,CY-32,12,8,Gold);
            Circle(CX,CY+3,23,Ink,24);
            Circle(CX,CY+3,19,Gold,24);
            Circle(CX,CY+3,14,Cream,24);
            Box(CX-2,CY-7,4,11,Ink);
            Box(CX-1,CY+1,11,4,Red);
        }
        else if(Kind==2)
        {
            Box(CX-28,CY-8,8,38,Ink);
            Box(CX+20,CY-8,8,38,Ink);
            Circle(CX-24,CY-14,7,Gold,14);
            Circle(CX+24,CY-14,7,Gold,14);
            Badge({CX-34,CY-10,68,20},Cream,Ink,3,0);
            for(int I=0;I<3;++I)
            {
                const float SX=CX-20+I*20;
                Tilt(SX,CY,24); Box(SX-4,CY-7,9,14,Red); EndTilt();
            }
        }
        else if(Kind==3)
        {
            Tilt(CX+8,CY+8,-36);
            Badge({CX-26,CY-2,64,20},Color(0xff7438),Ink,3,3);
            Box(CX-23,CY+1,58,5,Gold);
            EndTilt();
            Tilt(CX-10,CY-16,32);  Box(CX-24,CY-19,24,6,Mint); EndTilt();
            Tilt(CX-4,CY-24,-32);  Box(CX-10,CY-27,26,6,Mint); EndTilt();
            Circle(CX+10,CY-29,5,Gold,12);
        }
        else if(Kind==4)
        {
            Badge({CX-34,CY-6,68,26},Color(0x6be2ff),Ink,3,3);
            Tilt(CX-16,CY+7,-32); Box(CX-22,CY+4,16,4,Cream); EndTilt();
            Tilt(CX-4,CY+7,-32);  Box(CX-8,CY+4,14,4,Cream);  EndTilt();
            Box(CX+10,CY-3,21,20,Color(0x9c5a34));
            Box(CX+13,CY+1,15,3,Gold);
            Box(CX+13,CY+7,15,3,Gold);
            Box(CX+13,CY+13,15,3,Gold);
        }
        else
        {
            Badge({CX-34,CY-30,22,60},Color(0xc65538),Ink,3,0);
            Badge({CX+12,CY-30,22,60},Color(0xc65538),Ink,3,0);
            Badge({CX-14,CY-30,28,16},Color(0xc65538),Ink,3,0);
            Badge({CX-14,CY+12,28,18},Color(0xc65538),Ink,3,0);
            Box(CX-12,CY-14,24,26,FLinearColor(1.f,.82f,.10f,.38f));
            Box(CX-11,CY-14,22,3,Gold);
            Box(CX-11,CY+9,22,3,Gold);
            Box(CX-8,CY-3,16,5,Mint);
        }
    }
    void DrawSettingsModal(int32 BgmPct,int32 SfxPct)
    {
        Box(0,0,1280,720,FLinearColor(0.02f,0.03f,0.08f,0.68f));
        Badge(SettingsPanel,Color(0x162143),Gold,5,10);
        Box(SettingsPanel.X+5,SettingsPanel.Y+5,SettingsPanel.W-10,10,Mint);
        Text(TEXT("음량 설정"),640,226,38,320,Gold,true,.5f,4,Red);

        auto DrawVolRow=[&](const TCHAR* Label,float Y,FMenuRect Minus,FMenuRect Plus,int32 Pct,FLinearColor Accent)
        {
            Text(Label,430,Y+22,26,160,Cream,true);
            Badge(Minus,Red,Ink,3,4);
            Text(TEXT("-"),Minus.X+Minus.W*.5f,Minus.Y+Minus.H*.5f-1,28,40,Cream,true,.5f);
            Badge({Minus.X+Minus.W+8,Y,Plus.X-(Minus.X+Minus.W+16),44},Panel,Accent,3,3);
            Text(FString::Printf(TEXT("%d%%"),Pct),(Minus.X+Minus.W+Plus.X)*.5f,Y+22,24,100,Accent,true,.5f);
            Badge(Plus,Mint,Ink,3,4);
            Text(TEXT("+"),Plus.X+Plus.W*.5f,Plus.Y+Plus.H*.5f-1,28,40,Ink,true,.5f);
        };
        DrawVolRow(TEXT("BGM 음량"),BgmMinus.Y,BgmMinus,BgmPlus,BgmPct,Mint);
        DrawVolRow(TEXT("효과음 SFX"),SfxMinus.Y,SfxMinus,SfxPlus,SfxPct,Gold);

        Badge(SettingsClose,Gold,Ink,4,6);
        Text(TEXT("닫기  [ESC]"),SettingsClose.X+SettingsClose.W*.5f,SettingsClose.Y+SettingsClose.H*.5f-1,24,180,Ink,true,.5f);
    }
};
} // namespace CourierMenu

void ACourierHUD::DrawStars(float X,float Y,float Radius,int32 Count,float Age)
{
    using namespace CourierMenu;
    TArray<FCanvasUVTri> Mesh;
    Mesh.Reserve(90);
    for(int32 I=0;I<3;++I)
    {
        const float T=FMath::Clamp((Age-I*.09f)*5.f,0.f,1.f);
        const float R=Radius*(I<Count ? T+.52f*FMath::Sin(T*UE_PI) : 1.f);
        const FVector2D C(X+(I-1)*Radius*2.65f,Y);
        Star(Mesh,C+FVector2D(0,.04f*R),1.26f*R,Ink);
        Star(Mesh,C,1.00f*R,I<Count?Color(0xff8800):Color(0x8294bb));
        Star(Mesh,C-FVector2D(0,.05f*R),I<Count?.84f*R:.68f*R,I<Count?Gold:Panel);
    }
    Canvas->K2_DrawTriangle(nullptr,MoveTemp(Mesh));
}

void ACourierHUD::DrawMenu(const ACourier* P)
{
    using namespace CourierMenu;
    using namespace CourierTuning;
    if(!TitleBackground)
    {
        TitleBackground=MakeSunburst();
        TitlePortrait=LoadObject<UTexture2D>(nullptr,TEXT("/CoilCourier/UI/Textures/T_UI_TitlePortrait.T_UI_TitlePortrait"));
        StageThumbs.Reset();
        for(int32 N=1; N<=Stages::Count(); ++N)
        {
            const FString Name=FString::Printf(TEXT("T_UI_StageThumb_%02d"),N);
            UTexture2D* T=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/CoilCourier/UI/Textures/%s.%s"),*Name,*Name));
            StageThumbs.Add(T);
        }
    }
    auto GetThumb=[&](int32 ZeroIdx) -> UTexture2D*
    {
        if(StageThumbs.IsValidIndex(ZeroIdx) && StageThumbs[ZeroIdx]) return StageThumbs[ZeroIdx].Get();
        // Graceful fallback to world's representative existing thumb if not yet captured
        const int32 W=Stages::Get(ZeroIdx+1).World;
        const int32 Fallbacks[5]={0, 6, 12, 3, 9};
        const int32 FB=Fallbacks[FMath::Clamp(W,0,4)];
        if(StageThumbs.IsValidIndex(FB) && StageThumbs[FB]) return StageThumbs[FB].Get();
        return StageThumbs.Num()>0 ? StageThumbs[0].Get() : nullptr;
    };

    FMenuFrame Frame(Canvas->SizeX,Canvas->SizeY);
    FPainter D{Canvas,this,DisplayFont?DisplayFont.Get():GEngine->GetLargeFont(),
        BodyFont?BodyFont.Get():GEngine->GetLargeFont(),Frame,
        FSlateApplication::Get().GetRenderer()->GetFontMeasureService()};
    const bool Reveal=P->Screen==ACourier::EScreen::Departure;
    const float Age=Reveal?P->DepartureAge():0.f;
    const float Exit=FMath::SmoothStep(.85f,1.54f,Age);
    const float Aperture=FMath::SmoothStep(1.05f,1.86f,Age);
    if(Aperture>=1.f) return;
    const bool IsTitle=P->Screen==ACourier::EScreen::Title || Reveal;
    if(Reveal)
    {
        D.Iris(TitleBackground,273+800*Aperture);
        const float Mask=1.f-Aperture;
        const float HPad=Frame.Origin.Y*Mask,WPad=Frame.Origin.X*Mask;
        DrawRect(Ink,0,0,Canvas->SizeX,HPad);
        DrawRect(Ink,0,Canvas->SizeY-HPad,Canvas->SizeX,HPad);
        DrawRect(Ink,0,0,WPad,Canvas->SizeY);
        DrawRect(Ink,Canvas->SizeX-WPad,0,WPad,Canvas->SizeY);
    }
    else
    {
        DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
        D.Image(IsTitle ? TitleBackground.Get() : ResultBgTex.Get(),{0,0,1280,720});
    }
    const float Time=GetWorld()->GetRealTimeSeconds();
    if(IsTitle)
    {
        const float Bob=4.f*FMath::Sin(Time*1.9f);
        const float Alpha=1.f-FMath::SmoothStep(.08f,.44f,Age);
        D.Image(TitlePortrait,{649,88+Bob,664,664},false,FLinearColor(.01f,.02f,.07f,.34f*Alpha),2.f);
        D.Image(TitlePortrait,{639,78+Bob,664,664},false,FLinearColor(1,1,1,Alpha),2.f);
        TArray<FCanvasUVTri> Sparkles;
        auto Spark=[&](float X,float Y,float R,FLinearColor Tint)
        {
            R*=1.f-Exit;
            Star(Sparkles,D.At(X+2,Y+3),Frame.Scale*R*1.14f,Ink,4);
            Star(Sparkles,D.At(X,Y),Frame.Scale*R,Tint,4);
        };
        Spark(700,108,23,Gold);
        Spark(1205,158,19,Mint);
        Spark(644,551,22,Cream);
        Spark(612,591,12,Gold);
        Canvas->K2_DrawTriangle(nullptr,MoveTemp(Sparkles));

        if(!Reveal)
        {
            D.Badge(TitleSettings,Ink,Gold,3,4);
            D.Text(FString::Printf(TEXT("음량  B%d%% · S%d%%"),
                FMath::RoundToInt(P->BgmVolScale()*100.f),FMath::RoundToInt(P->SfxVolScale()*100.f)),
                TitleSettings.X+TitleSettings.W*.5f,TitleSettings.Y+TitleSettings.H*.5f-1,18,TitleSettings.W-16,Cream,true,.5f);
        }

        Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(FVector(-(Frame.Origin.X+740*Frame.Scale)*Exit,0,0)));
        D.Tilt(340,211,-4.f);
        D.Text(TEXT("Amazing"),55,93,106,535,Red,true,0,8,Ink);
        D.Text(TEXT("Vending Machine"),40,193,90,615,Gold,true,0,7,Ink);
        D.Text(TEXT("Delivery Action"),61,279,84,584,Mint,true,0,7,Ink);
        D.Badge({82,350,429,45},Ink,Cream,3,5);
        D.Text(TEXT("두근두근 현관 특급 배달 대작전!"),296,371,24,395,Cream,false,.5f);
        D.EndTilt();

        for(int I=0;I<3;++I)
        {
            const bool Focus=P->TitleChoice==I;
            FMenuRect B=I==0 ? Start : I==1 ? Choose : Help;
            if(Focus) B.X+=9;
            D.Tilt(B.X+B.W/2,B.Y+B.H/2,-1.5f);
            const bool Locked=I==1 && !P->CanSelect();
            const FLinearColor Fill=Locked ? Color(0x3d486b)
                : Focus ? Mint
                : (I==2 ? Gold : Cream);
            D.Badge(B,Fill,Ink,5,8);
            const TCHAR* BtnText=I==0 ? TEXT("배달 출발!") : I==1 ? TEXT("스테이지 선택") : TEXT("도움말");
            D.Text(BtnText,B.X+53,B.Y+B.H/2-2,I==2?32:34,268,Locked?Color(0xb1bbcf):Ink,true);
            if(Locked) D.Lock(B.X+B.W-49,B.Y+B.H/2,.64f);
            else if(Focus) D.Text(TEXT("▶▶"),B.X+B.W-54,B.Y+B.H/2,23,54,Ink,true,.5f);
            else if(I==2) D.Text(TEXT("?"),B.X+B.W-48,B.Y+B.H/2-1,30,44,Ink,true,.5f);
            D.EndTilt();
        }
        Canvas->Canvas->PopTransform();
        if(Reveal)
        {
            const float Flash=FMath::Max(0.f,1.f-FMath::Abs(Age-.24f)/.18f);
            DrawRect(FLinearColor(1,.94f,.75f,.8f*Flash),0,0,Canvas->SizeX,Canvas->SizeY);
            if(Exit>=1.f) return;
        }
    }
    else if(P->Screen==ACourier::EScreen::Help)
    {
        const FLinearColor Coral=Color(0xff6b7a);
        D.Tilt(108,52,-3.f);
        D.Badge(Back,Red,Ink,4,4);
        D.Text(TEXT("◀ 타이틀"),108,51,22,132,Cream,true,.5f);
        D.EndTilt();
        D.Tilt(300,52,-2.f);
        D.Text(TEXT("도움말"),206,50,50,210,Gold,true,0.f,5,Red);
        D.EndTilt();

        const TCHAR* TabNames[3]={TEXT("1. 기본 조작"),TEXT("2. 오브젝트"),TEXT("3. 점수 · 팁")};
        for(int32 T=0; T<3; ++T)
        {
            const FMenuRect TB=HelpTabBtn(T);
            const bool Active=(P->HelpTab==T);
            D.Tilt(TB.X+TB.W*.5f,TB.Y+TB.H*.5f,Active ? -1.5f : 1.f);
            D.Badge(TB,Active ? Mint : Color(0x233362),Active ? Gold : Ink,4,5);
            D.Text(TabNames[T],TB.X+TB.W*.5f,TB.Y+TB.H*.5f-1.f,24,TB.W-20.f,Active ? Ink : Cream,true,.5f);
            D.EndTilt();
        }

        if(P->HelpTab==0)
        {
            D.Badge({36,114,650,544},Color(0x162143),Ink,5,7);
            D.Box(41,119,640,8,Mint);
            D.Text(TEXT("핵심 조작법"),62,154,30,300,Gold,true,0,3);

            struct FKeyRow { const TCHAR* Key; const TCHAR* Title; const TCHAR* Desc1; const TCHAR* Desc2; FLinearColor TagCol; bool RedCap; };
            const FKeyRow Rows[4]={
                {TEXT("W / S"), TEXT("앞뒤 기울이기 · 공중제비"),
                 TEXT("지상에서 몸을 앞뒤로 기울여 발사 각도를 맞춥니다."),
                 TEXT("관성이 남으니 반대 키로 균형! 공중에서 길게 누르면 공중제비!"), Mint, false},
                {TEXT("A / D"), TEXT("좌우 방향 회전"),
                 TEXT("지상과 공중 모두 같은 방향으로 몸을 좌우 회전합니다."),
                 TEXT("공중에서는 좌우 수평 미세 이동도 함께 적용됩니다."), Color(0x65caff), false},
                {TEXT("SPACE"), TEXT("점프 충전 & 발사"),
                 TEXT("바닥에 닿은 상태에서 약 0.6초 꾹 누르면 최대 충전! 놓으면 발사!"),
                 TEXT("한쪽만 닿아 있으면 발사 속력이 70%로 줄고 회전이 섞입니다."), Gold, false},
                {TEXT("SHIFT"), TEXT("슬로우 모션 · 0.25배속"),
                 TEXT("출발 후 왼쪽 Shift를 누르면 시간이 느려집니다."),
                 TEXT("누른 채로 착지 각도를 맞추고, 놓으면 원래 속도로 돌아와요."), Coral, true}
            };
            for(int32 I=0; I<4; ++I)
            {
                const float Y=188.f+I*112.f;
                D.Badge({56,Y,610,98},Panel,Ink,3,4);
                D.Keycap(70,Y+21,116,54,Rows[I].Key,Rows[I].RedCap?Red:Rows[I].TagCol==Gold?Gold:Cream,Rows[I].RedCap?Cream:Ink);
                D.Text(Rows[I].Title,202,Y+24,23,448,Rows[I].TagCol,true);
                D.Text(Rows[I].Desc1,202,Y+54,17,448,Cream);
                D.Text(Rows[I].Desc2,202,Y+77,17,448,Color(0xc5d2f0));
            }

            D.Badge({704,114,540,264},Color(0x162143),Ink,5,7);
            D.Box(709,119,530,8,Gold);
            D.Text(TEXT("편의 단축키"),730,152,28,280,Gold,true,0,3);

            const TPair<const TCHAR*,const TCHAR*> Utils[4]={
                {TEXT("TAB"),   TEXT("누르는 동안 전체 코스 지도 보기")},
                {TEXT("R"),     TEXT("현재 코스 다시 시작")},
                {TEXT("ENTER"), TEXT("성공 후 다음 코스 이동 · Space로 연출 건너뛰기")},
                {TEXT("ESC"),   TEXT("메뉴 / 스테이지 선택으로 돌아가기")}
            };
            for(int32 I=0; I<4; ++I)
            {
                const float Y=184.f+I*46.f;
                D.Keycap(726,Y,86,36,Utils[I].Key,I==0?Mint:I==1?Gold:Cream,Ink);
                D.Text(Utils[I].Value,826,Y+18,17,400,Cream);
            }

            D.Badge({704,394,540,264},Color(0x162143),Ink,5,7);
            D.Box(709,399,530,8,Red);
            D.Text(TEXT("첫 점프 3단계 요령"),730,432,28,340,Mint,true,0,3);

            const TPair<const TCHAR*,const TCHAR*> Steps[3]={
                {TEXT("STEP 1"), TEXT("Space를 꾹 눌러 점프 100% 충전 (약 0.6초)")},
                {TEXT("STEP 2"), TEXT("W로 앞으로 약 27~30° 기울이기 (과하면 S로 살짝 보정)")},
                {TEXT("STEP 3"), TEXT("Space를 놓아 발사! 왼쪽 Shift를 누른 채 W/S로 자세 잡기")}
            };
            for(int32 I=0; I<3; ++I)
            {
                const float Y=466.f+I*58.f;
                D.Badge({726,Y,94,40},I==0?Gold:I==1?Mint:Red,Ink,3,3);
                D.Text(Steps[I].Key,773,Y+20,18,84,I==2?Cream:Ink,true,.5f);
                D.Text(Steps[I].Value,834,Y+20,18,392,Cream);
            }
        }
        else if(P->HelpTab==1)
        {
            struct FObjCard { const TCHAR* Name; const TCHAR* Tag; const TCHAR* Line1; const TCHAR* Line2; const TCHAR* Line3; FLinearColor Accent; FLinearColor TextAccent; };
            const FObjCard Cards[6]={
                {TEXT("민트색 현관"), TEXT("배달 목표"),
                 TEXT("민트색 현관 구역에 닿으면"),
                 TEXT("착지하지 않아도 즉시 배달 성공!"),
                 TEXT("공중으로 스쳐 들어가도 인정됩니다."), Mint, Mint},
                {TEXT("비눗방울 회중시계"), TEXT("+2초 연장"),
                 TEXT("공중의 회중시계에 닿으면"),
                 TEXT("제한시간이 +2초 늘어납니다."),
                 TEXT("시계마다 한 판에 한 번 획득 가능!"), Gold, Gold},
                {TEXT("가드 · 선인장 · 붕괴"), TEXT("위험 장애물"),
                 TEXT("가드·선인장은 딛고 뛸 수 없으며,"),
                 TEXT("금 간 발판은 밟으면 곧 무너집니다!"),
                 TEXT("충분한 높이와 리듬으로 돌파하세요!"), Red, Coral},
                {TEXT("반발 벽 · 점프패드"), TEXT("탄성 기믹"),
                 TEXT("반발 벽으로 코너 당구샷을 노리거나"),
                 TEXT("민트 점프패드로 충전 없이 고공 도약!"),
                 TEXT("상승 기류에서는 공중 활강도 가능!"), Color(0xff9a32), Color(0xffa94d)},
                {TEXT("얼음 · 이동 덱"), TEXT("특수 지형"),
                 TEXT("얼음과 소금은 매우 미끄럽습니다."),
                 TEXT("제동판이나 움직이는 뗏목의 리듬을"),
                 TEXT("이용해 다음 발판으로 건너가세요!"), Color(0x65caff), Color(0x65caff)},
                {TEXT("좁은 창문 · 강화유리"), TEXT("비밀 지름길"),
                 TEXT("강화유리는 고속 점프로 산산조각!"),
                 TEXT("좁은 창문과 바늘구멍은 안전한 우회나"),
                 TEXT("특별한 돌파 방법으로 지름길 공략!"), Gold, Gold}
            };
            for(int32 I=0; I<6; ++I)
            {
                const int32 Col=I%3, Row=I/3;
                const float X=36.f+Col*408.f;
                const float Y=114.f+Row*276.f;
                const FMenuRect B{X,Y,392.f,260.f};
                D.Badge(B,Color(0x162143),Ink,5,7);
                D.Box(X+5,Y+5,B.W-10,8,Cards[I].Accent);
                D.ObjectIcon(I,X+64,Y+78);
                D.Badge({X+124,Y+26,112,28},Ink,Cards[I].Accent,2,2);
                D.Text(Cards[I].Tag,X+180,Y+40,15,100,Cards[I].TextAccent,true,.5f);
                D.Text(Cards[I].Name,X+124,Y+82,25,252,Cream,true);
                D.Box(X+20,Y+136,B.W-40,2,Color(0x324268));
                D.Text(Cards[I].Line1,X+22,Y+160,18,B.W-44,Cream);
                D.Text(Cards[I].Line2,X+22,Y+188,18,B.W-44,Cream);
                D.Text(Cards[I].Line3,X+22,Y+218,17,B.W-44,Cards[I].TextAccent);
            }
        }
        else
        {
            D.Badge({36,114,594,544},Color(0x162143),Ink,5,7);
            D.Box(41,119,584,8,Gold);
            D.Text(TEXT("배달 점수표"),62,154,30,280,Gold,true,0,3);

            struct FScoreRow { const TCHAR* Name; const TCHAR* Cond; const TCHAR* Pts; FLinearColor Col; };
            const FScoreRow SRows[5]={
                {TEXT("기본 배달"), TEXT("제한시간 내 / 0초 후 추가 돌파"), TEXT("+1,000 / +700"), Coral},
                {TEXT("공중제비"),  TEXT("공중 앞·뒤 300° 회전마다"),      TEXT("+250"),          Mint},
                {TEXT("남은 시간"), TEXT("8초↑ / 6초↑ / 3초↑"),            TEXT("+300/+200/+100"),Gold},
                {TEXT("소요 시간"), TEXT("4초↓ / 8초↓ / 14초↓"),           TEXT("+200/+100/+50"), Color(0x65caff)},
                {TEXT("고속 돌파"), TEXT("도착 속력 6 m/s 이상"),          TEXT("+200"),          Cream}
            };
            for(int32 I=0; I<5; ++I)
            {
                const float Y=186.f+I*58.f;
                D.Badge({56,Y,554,48},Panel,Ink,3,3);
                D.Text(SRows[I].Name,74,Y+24,20,104,SRows[I].Col,true);
                D.Text(SRows[I].Cond,186,Y+24,17,228,Cream);
                D.Text(SRows[I].Pts,594,Y+24,20,165,Gold,true,1.f);
            }

            D.Badge({56,488,554,148},Color(0x111a36),Gold,4,4);
            D.Text(TEXT("별점 & 배지 · 스킨 해금"),78,518,22,360,Gold,true);
            D.Stars(128,566,14,1); D.Text(TEXT("배달 성공 (다음 코스 해금 + 일반/폭발 배지)"),196,566,17,398,Cream);
            D.Stars(128,604,14,2); D.Text(TEXT("1,100점↑"),196,604,18,108,Mint,true);
            D.Stars(364,604,14,3); D.Text(TEXT("1,400점↑"),432,604,18,140,Gold,true);

            D.Badge({648,114,596,544},Color(0x162143),Ink,5,7);
            D.Box(653,119,586,8,Mint);
            D.Text(TEXT("알아두면 좋은 배달 꿀팁"),674,154,30,420,Mint,true,0,3);

            struct FTipRow { const TCHAR* Num; const TCHAR* Head; const TCHAR* Body; FLinearColor BadgeCol; FLinearColor HeadCol; bool DarkText; };
            const FTipRow TRows[5]={
                {TEXT("01"), TEXT("0초가 되어도 포기하지 마세요!"),
                 TEXT("제한시간 10초가 끝나도 5초간 마지막 기회! 현관에 닿으면 폭발 배지 획득!"), Red, Coral, false},
                {TEXT("02"), TEXT("넘어져도 즉시 실패가 아닙니다!"),
                 TEXT("코스 아래 추락이나 종료 조건 전까지는 끝까지 배달 기회가 남아요."), Gold, Gold, true},
                {TEXT("03"), TEXT("출발 전엔 시계가 흐르지 않아요!"),
                 TEXT("첫 키 입력 전까지 10초 정지! Tab 지도로 미리 동선을 살펴보세요."), Mint, Mint, true},
                {TEXT("04"), TEXT("슬로우 모션은 감점 없이!"),
                 TEXT("왼쪽 Shift를 누른 채 착지해도 시간 보너스와 별점 기준은 같아요."), Color(0x65caff), Color(0x65caff), true},
                {TEXT("05"), TEXT("별과 폭발 배지로 스킨 해금!"),
                 TEXT("코스별 별과 폭발 배지를 모아 자판기 스킨 4종을 모두 열어 보세요!"), Gold, Gold, true}
            };
            for(int32 I=0; I<5; ++I)
            {
                const float Y=186.f+I*90.f;
                D.Badge({668,Y,556,78},Panel,Ink,3,4);
                D.Badge({680,Y+15,48,48},TRows[I].BadgeCol,Ink,3,2);
                D.Text(TRows[I].Num,704,Y+39,22,40,TRows[I].DarkText?Ink:Cream,true,.5f);
                D.Text(TRows[I].Head,744,Y+24,20,466,TRows[I].HeadCol,true);
                D.Text(TRows[I].Body,744,Y+53,16,466,Cream);
            }
        }

        D.Badge({242,664,796,34},Ink,Gold,2,0);
        D.Text(TEXT("A / D · ← / → · 1~3 탭 전환       ·       ESC / Backspace 타이틀로 돌아가기"),
            640,681,16,768,Cream,false,.5f);
    }
    else
    {
        // =====================================================================
        // STAGE SELECT: 5-WORLD TABS + 3x2 STAGE CARD GRID + MASTERY BADGES
        // =====================================================================
        D.Tilt(108,52,-3.f);
        D.Badge(Back,Red,Ink,4,4);
        D.Text(TEXT("◀ 타이틀"),108,51,22,132,Cream,true,.5f);
        D.EndTilt();
        D.Tilt(320,52,-2.f);
        D.Text(TEXT("스테이지 선택"),200,50,46,340,Gold,true,0.f,5,Red);
        D.EndTilt();

        // Total star & burst badge summary chip
        const int32 AllStars=P->TotalStars();
        const int32 MaxStars=Stages::Count()*3;
        const int32 AllBursts=P->TotalBurstBadges();
        D.Badge({536,30,286,44},Ink,Gold,3,4);
        D.Text(FString::Printf(TEXT("★ %d/%d   ·   폭발 %d/%d"),AllStars,MaxStars,AllBursts,Stages::Count()),
            679,52,18,266,Gold,true,.5f);

        // Top-right Skin selector & Volume Settings buttons
        static const TCHAR* SkinNames[ACourier::SkinCount]={TEXT("레드"),TEXT("민트소다"),TEXT("골드"),TEXT("네온밤")};
        const int32 CurSkin=P->Records ? FMath::Clamp(P->Records->SelectedSkin,0,ACourier::SkinCount-1) : 0;
        D.Badge(SelectSkinBtn,Color(0x233362),Mint,3,4);
        D.Text(FString::Printf(TEXT("스킨: %s"),SkinNames[CurSkin]),
            SelectSkinBtn.X+SelectSkinBtn.W*.5f,SelectSkinBtn.Y+SelectSkinBtn.H*.5f-1,18,SelectSkinBtn.W-16,Mint,true,.5f);

        D.Badge(SelectSetBtn,Color(0x233362),Gold,3,4);
        D.Text(TEXT("음량 설정"),SelectSetBtn.X+SelectSetBtn.W*.5f,SelectSetBtn.Y+SelectSetBtn.H*.5f-1,18,SelectSetBtn.W-16,Gold,true,.5f);

        // 5 World Tabs across X=34..822
        const int32 Open=P->LastOpenStage();
        for(int32 WIdx=0; WIdx<Stages::WorldCount(); ++WIdx)
        {
            const auto& WInfo=Stages::World(WIdx);
            const FMenuRect TB=WorldTab(WIdx);
            int32 F1=1, WLen=0;
            Stages::WorldStageRange(WIdx,F1,WLen);
            const bool bWorldOpen=(F1<=Open);
            const bool bActive=(P->SelectedWorld==WIdx);
            const FLinearColor Accent=Color(WInfo.AccentRGB);
            D.Badge(TB,bActive ? Color(0x344779) : (bWorldOpen ? Panel : Color(0x1a223b)),
                bActive ? Gold : (bWorldOpen ? Accent : Ink),3,4);
            D.Box(TB.X+3,TB.Y+3,TB.W-6,5,bWorldOpen ? Accent : Color(0x3a4668));
            D.Text(WInfo.ShortName,TB.X+TB.W*.5f,TB.Y+20,16,TB.W-12,
                bActive ? Gold : (bWorldOpen ? Cream : Color(0x7c87a6)),true,.5f);
            if(bWorldOpen)
                D.Text(FString::Printf(TEXT("★ %d/%d"),P->WorldStars(WIdx),WLen*3),
                    TB.X+TB.W*.5f,TB.Y+37,14,TB.W-12,Accent,false,.5f);
            else
                D.Text(TEXT("LOCKED"),TB.X+TB.W*.5f,TB.Y+37,13,TB.W-12,Color(0x7c87a6),true,.5f);
        }

        const auto BestText=[](int32 Score)
        {
            return Score>0 ? FText::AsNumber(Score).ToString()+TEXT("점") : FString(TEXT("기록 없음"));
        };

        // 3x2 Cards for SelectedWorld
        int32 FirstInWorld=1, WorldLen=0;
        Stages::WorldStageRange(P->SelectedWorld,FirstInWorld,WorldLen);
        for(int32 Local=0; Local<WorldLen; ++Local)
        {
            const int32 StageNum=FirstInWorld+Local;
            const int32 N=StageNum-1;
            const auto& Data=Stages::Get(StageNum);
            const FMenuRect B=Card(Local);
            UTexture2D* Thumb=GetThumb(N);
            if(!P->CanEnter(StageNum))
            {
                D.LockedCard(B,StageNum,Thumb);
                continue;
            }
            const bool Focus=(StageNum==P->SelectedStage);
            const float X=B.X,Y=B.Y,CX=X+B.W/2;
            const FLinearColor Theme=Color(Stages::World(Data.World).AccentRGB);
            if(Focus) D.Tilt(CX,Y+B.H*.5f,-1.6f);
            D.Badge(B,Focus ? Color(0x344779) : Panel,Focus?Gold:Ink,4,5);
            D.Box(X+4,Y+4,B.W-8,6,Theme);
            D.Image(Thumb,{X+4,Y+10,B.W-8,112},true);
            D.Badge({X+10,Y+16,46,30},Ink,Cream,2,2);
            D.Text(FString::Printf(TEXT("%02d"),StageNum),X+33,Y+31,21,38,Gold,true,.5f);

            D.Text(Data.Title,CX,Y+142,18,B.W-18,Cream,false,.5f);
            const int32 High=(P->Records && P->Records->BestScores.IsValidIndex(N)) ? P->Records->BestScores[N] : 0;
            const bool bNorm=(P->Records && P->Records->NormalCleared.IsValidIndex(N)) && P->Records->NormalCleared[N];
            const bool bBrst=(P->Records && P->Records->BurstCleared.IsValidIndex(N)) && P->Records->BurstCleared[N];
            D.Stars(X+72,Y+177,13,StarsForScore(High));
            D.Text(BestText(High),X+B.W-14,Y+177,16,104,High?Gold:Color(0xbbc9eb),false,1.f);

            // Dual Delivery Mastery Badges (Normal + Burst)
            D.Badge({X+12,Y+202,108,30},bNorm ? Mint : Color(0x16203c),bNorm ? Ink : Color(0x3b4a70),2,2);
            D.Text(bNorm ? TEXT("일반 OK") : TEXT("일반"),X+66,Y+217,15,96,bNorm ? Ink : Color(0x7c8aa8),true,.5f);
            D.Badge({X+132,Y+202,108,30},bBrst ? Color(0xff7d32) : Color(0x16203c),bBrst ? Gold : Color(0x3b4a70),2,2);
            D.Text(bBrst ? TEXT("폭발 OK") : TEXT("폭발"),X+186,Y+217,15,96,bBrst ? Ink : Color(0x7c8aa8),true,.5f);
            if(Focus) D.EndTilt();
        }

        // Right Detail Panel
        const int32 Index=FMath::Clamp(P->SelectedStage-1,0,Stages::Count()-1);
        const auto& Choice=Stages::Get(Index+1);
        const auto& ChoiceWorld=Stages::World(Choice.World);
        const int32 High=(P->Records && P->Records->BestScores.IsValidIndex(Index)) ? P->Records->BestScores[Index] : 0;
        const bool bNorm=(P->Records && P->Records->NormalCleared.IsValidIndex(Index)) && P->Records->NormalCleared[Index];
        const bool bBrst=(P->Records && P->Records->BurstCleared.IsValidIndex(Index)) && P->Records->BurstCleared[Index];
        const int32 Clocks=Choice.Rings.Num();
        const FLinearColor Tint=Color(ChoiceWorld.AccentRGB);

        D.Badge({842,92,407,574},Color(0x162143),Ink,5,7);
        D.Box(847,97,397,8,Gold);
        D.Text(FString::Printf(TEXT("STAGE %02d"),Index+1),867,132,36,218,Gold,true,0,3);
        D.Text(ChoiceWorld.Name,1223,132,19,135,Tint,false,1);
        D.Text(Choice.Title,867,168,22,355,Cream);
        D.Image(GetThumb(Index),{867,190,358,170},true);
        D.Text(TEXT("공략 TIP"),868,384,17,130,Gold,true);
        D.Text(Choice.Hint,868,412,17,358,Cream);
        D.Box(868,434,356,2,Color(0x39496b));
        D.Text(FString::Printf(TEXT("회중시계 %d개  ·  최대 %d초"),Clocks,10+Clocks*2),868,458,18,352,Tint);
        D.Text(TEXT("최고 기록"),868,498,18,96,Cream);
        D.Text(BestText(High),970,498,21,110,Gold,true);
        D.Stars(1162,497,16,StarsForScore(High));

        // Dual mastery pills in detail panel
        D.Badge({868,530,170,34},bNorm ? Mint : Panel,bNorm ? Ink : Color(0x3b4a70),2,2);
        D.Text(bNorm ? TEXT("일반 배달 완료!") : TEXT("일반 배달 미달성"),953,547,15,156,bNorm ? Ink : Color(0x90a0c0),true,.5f);
        D.Badge({1054,530,170,34},bBrst ? Color(0xff7d32) : Panel,bBrst ? Gold : Color(0x3b4a70),2,2);
        D.Text(bBrst ? TEXT("폭발 지름길 완료!") : TEXT("폭발 지름길 도전!"),1139,547,15,156,bBrst ? Ink : Color(0x90a0c0),true,.5f);

        D.Tilt(1046,623,-1.5f);
        D.Badge(Go,Mint,Ink,4,5);
        D.Text(TEXT("배달 시작!  ▶"),1046,621,28,320,Ink,true,.5f);
        D.EndTilt();

        D.Text(TEXT("Q / E 월드 전환   ·   1성 성공   2성 1,100점   3성 1,400점"),
            822,682,16,788,Gold,false,1);
    }

    if(P->bSettingsOpen && !Reveal)
        D.DrawSettingsModal(FMath::RoundToInt(P->BgmVolScale()*100.f),FMath::RoundToInt(P->SfxVolScale()*100.f));

    if(Frame.Origin.Y>0)
        DrawRect(Ink,0,Frame.Origin.Y+720*Frame.Scale,Canvas->SizeX,Frame.Origin.Y+1);
    D.Box(0,0,1280,12*(1-Exit),Ink);
    D.Box(0,0,1280,8*(1-Exit),Mint);
    D.Box(0,706+14*Exit,1280,14*(1-Exit),Ink);
    D.Box(0,710+10*Exit,1280,10*(1-Exit),Gold);
}
