#include "Courier.h"
#include "CourierMenuLayout.h"
#include "BonusPuzzle.h"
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
    const FMenuHover& Hover;
    double Now;
    float Pop(FMenuRect B) const { return Hover.Amount(B,Now); }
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
    void PopTilt(FMenuRect B,float Degrees=0.f,float Zoom=.045f,float Lift=3.f)
    {
        const float T=Pop(B);
        const FVector2D P=At(B.X+B.W*.5f,B.Y+B.H*.5f);
        Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(FVector(-P.X,-P.Y,0)) *
            FScaleMatrix(FVector(1+Zoom*T,1+Zoom*T,1)) * FRotationMatrix(FRotator(0,Degrees,0)) *
            FTranslationMatrix(FVector(P.X,P.Y-Lift*T*Frame.Scale,0)));
    }
    void DrawBack()
    {
        PopTilt(Back,-3.f);
        Badge(Back,Red,Hover.Current==Back ? Gold : Ink,4,4);
        Text(TEXT("◀ 타이틀"),108,51,22,132,Cream,true,.5f);
        EndTilt();
    }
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
        const float T=Pop(B);
        Tilt(CX,B.Y+74,-6+12*T);
        Lock(CX,B.Y+74-3*T,.95f+.08f*T);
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
    // Draw the cog as geometry so it works with the game's Korean display font.
    void Gear(float X,float Y,FLinearColor Fill,FLinearColor Hole)
    {
        for(int I=0; I<4; ++I)
        {
            Tilt(X,Y,45.f*I);
            Box(X-4.5f,Y-20,9,40,Fill);
            EndTilt();
        }
        Circle(X,Y,15.5f,Fill);
        Circle(X,Y,7.f,Hole);
    }
    void DrawSettingsButton()
    {
        const FMenuRect B=SettingsButton;
        const float X=B.X+B.W*.5f,Y=B.Y+B.H*.5f;
        const float T=Pop(B);
        const FLinearColor Accent=Hover.Current==B ? Mint : Gold;
        PopTilt(B,-3.f+6.f*T,.055f,1.5f);
        Badge(B,Ink,Accent,4,5);
        Tilt(X,Y,32.f*T);
        Gear(X,Y,Accent,Ink);
        EndTilt();
        EndTilt();
    }
    void DrawQuitButton(bool Focus)
    {
        const FMenuRect B=QuitButton;
        const float X=B.X+31,Y=B.Y+B.H*.5f;
        const FLinearColor Fill=Focus ? Red : Ink, Icon=Focus ? Cream : Red;
        PopTilt(B,-1.5f,.045f,2.f);
        Badge(B,Fill,Focus ? Ink : Cream,4,5);
        Circle(X,Y+2,13,Icon);
        Circle(X,Y+2,8,Fill);
        Box(X-6,Y-13,12,10,Fill);
        Box(X-2.5f,Y-14,5,14,Icon);
        Text(TEXT("게임 종료"),B.X+99,Y-1,22,109,Cream,true,.5f);
        EndTilt();
    }
    void DrawQuitPrompt(bool Accept)
    {
        Box(0,0,1280,720,FLinearColor(.008f,.012f,.046f,.68f));
        Badge({366,251,548,229},Panel,Ink,6,10);
        Box(372,257,536,8,Gold);
        Tilt(640,315,-2.f);
        Text(TEXT("게임을 종료할까요?"),640,312,43,477,Cream,true,.5f,4,Red);
        EndTilt();
        for(auto B : {QuitCancel,QuitAccept})
        {
            const bool Quit=B==QuitAccept, Focus=Quit==Accept;
            PopTilt(B,Focus ? -2.f : 0.f);
            Badge(B,Quit ? Red : Mint,Focus ? Gold : Ink,5,6);
            Text(Quit ? TEXT("종료") : TEXT("취소"),B.X+B.W*.5f,B.Y+B.H*.5f-1,
                29,145,Quit ? Cream : Ink,true,.5f);
            EndTilt();
        }
    }
    void DrawSettings(int32 Selected,int32 Music,int32 Effects)
    {
        Badge({198,163,884,449},Color(0x162143),Ink,6,10);
        Box(204,169,872,9,Gold);
        Tilt(640,155,-3.f);
        Badge({497,107,286,88},Red,Ink,5,7);
        Gear(557,151,Cream,Red);
        Text(TEXT("설정"),670,149,48,160,Gold,true,.5f,4,Ink);
        EndTilt();

        auto DrawRow=[&](int32 Row,const TCHAR* Label,int32 Pct,FLinearColor Accent)
        {
            const FMenuRect B=VolumeRow(Row), Bar=VolumeBar(Row);
            const float Y=B.Y+B.H*.5f;
            const bool Focus=Selected==Row;
            Badge(B,Focus ? Color(0x304576) : Panel,Focus ? Accent : Ink,4,6);
            Text(Label,B.X+30,Y-1,30,139,Cream,true);
            const FMenuRect Minus=VolumeMinus(Row), Plus=VolumePlus(Row);
            PopTilt(Minus);
            Badge(Minus,Red,Ink,4,4);
            Box(Minus.X+17,Y-3,24,6,Cream);
            EndTilt();
            PopTilt(Plus);
            Badge(Plus,Mint,Ink,4,4);
            Box(Plus.X+17,Y-3,24,6,Ink);
            Box(Plus.X+26,Y-12,6,24,Ink);
            EndTilt();
            Box(Bar.X-5,Bar.Y-5,Bar.W+10,Bar.H+10,Hover.Current==Bar ? Cream : Ink);
            const float Step=(Bar.W+4)/10.f;
            for(int32 I=0; I<10; ++I)
            {
                const bool On=I*10<Pct;
                Box(Bar.X+I*Step,Bar.Y,Step-4,Bar.H,On ? Accent : Color(0x344576));
                if(On) Box(Bar.X+I*Step,Bar.Y,Step-4,5,FLinearColor(1.f,1.f,1.f,.46f));
            }
            Text(FString::Printf(TEXT("%d%%"),Pct),B.X+B.W-25,Y-1,29,108,Accent,true,1.f);
        };
        DrawRow(0,TEXT("배경음악"),Music,Mint);
        DrawRow(1,TEXT("효과음"),Effects,Gold);
        PopTilt(SettingsClose,-1.5f);
        Badge(SettingsClose,Gold,Ink,5,6);
        Text(TEXT("돌아가기"),593,538,27,148,Ink,true,.5f);
        Keycap(679,520,72,38,TEXT("ESC"));
        EndTilt();
    }
};
namespace Bonus
{
// Temporary postcard using the existing transparent victory artwork.
// For a full-bleed replacement, use Board as the image rect and omit the postcard decorations.
static UTexture2D* MakeBackground()
{
    constexpr int W=int(Board.W), H=int(Board.H);
    TArray64<uint8> Pixels;
    Pixels.SetNumUninitialized(W*H*4);
    for(int Y=0; Y<H; ++Y)
    {
        for(int X=0; X<W; ++X)
        {
            const float DX=X-W*.5f,DY=Y-H*.5f;
            const float Rad=FMath::Sqrt(DX*DX+DY*DY);
            const float A=FMath::Atan2(DY,DX);
            const float T=FMath::Clamp(.5f+DY/H,0.f,1.f);
            const bool Ray=FMath::Sin(19*A)>0;
            const bool Dot=FMath::Square(X%14-7)+FMath::Square(Y%14-7)<8;
            const int Light=(Ray?22:0)-(Dot?19:0);
            FColor C(29+int(T*42)+Light,153+int(T*53)+Light,226+Light);
            if(Rad<248) C=FColor(17,25,51);
            if(Rad<241) C=FColor(255,Ray?229:206,Dot?45:92);
            // The cut-in stops at the top of the cap. Round out its silhouette
            // on the postcard background, leaving the original texture untouched.
            if(Y>=48 && Y<=116 && X>=426 && X<691)
            {
                const float U=X-558.f, V=Y-211.f;
                const float R=FMath::Sqrt(U*U+V*V);
                if(R<156)
                {
                    const float Seam=14.f-.95f*(Y-55);
                    C=R>150 ? FColor::Black : U<-70 ? FColor(178,39,65) :
                        R>144 && U>0 ? FColor(255,162,167) : FColor(222,50,66);
                    if(FMath::Abs(U-Seam)<1.6f) C=FColor(45,9,14);
                }
            }
            FMemory::Memcpy(Pixels.GetData()+4*(Y*W+X),&C,4);
        }
    }
    UTexture2D* Tex=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,Pixels);
    Tex->SRGB=true;
    Tex->UpdateResource();
    return Tex;
}

static void Spark(FPainter& D,float X,float Y,float Size,FLinearColor Tint,int Tips=4)
{
    TArray<FCanvasUVTri> Tris;
    Star(Tris,D.At(X+2,Y+3),Size*1.16f*D.Frame.Scale,Ink,Tips);
    Star(Tris,D.At(X,Y),Size*D.Frame.Scale,Tint,Tips);
    D.Canvas->K2_DrawTriangle(nullptr,MoveTemp(Tris));
}

static void DrawNotice(FPainter& D,float Remaining)
{
    if(Remaining<=0.f) return;
    const float Slide=1.f-FMath::SmoothStep(0.f,.14f,2.f-Remaining);
    const float Y=360.f+18.f*Slide;
    D.Box(0,0,1280,720,FLinearColor(.01f,.02f,.06f,.38f));
    D.Tilt(640,Y,-1.5f);
    D.Badge({316,Y-47,648,94},Panel,Ink,6,8);
    D.Box(322,Y-41,636,6,Gold);
    D.Lock(373,Y,.86f);
    D.Text(FString::Printf(TEXT("%d스테이지를 클리어하면 특전이 열려요!"),Stages::Count()),
        678,Y,30,522,Cream,true,.5f);
    D.EndTilt();
}

static void DrawButton(FPainter& D,int32 Count,bool Unlocked,bool Focus,float Time)
{
    const FMenuRect B=BonusButton;
    const float CY=B.Y+B.H*.5f;
    D.PopTilt(B,Focus ? -3.5f : -1.6f,.035f,3.f);
    if(!Unlocked)
    {
        D.Badge(B,Color(0x3d486b),Focus ? Gold : Ink,5,7);
        D.Text(TEXT("특전 일러스트"),B.X+34,CY-2,29,190,Focus ? Cream : Color(0xb1bbcf),true);
        D.Lock(B.X+B.W-48,CY-2,.67f);
        D.EndTilt();
        return;
    }
    D.Badge(B,Focus ? Mint : Gold,Ink,5,7);
    D.Box(B.X+5,B.Y+B.H-11,B.W-10,6,Focus ? Color(0x00ba9a) : Color(0xff9a24));
    D.Text(TEXT("특전 일러스트"),B.X+72,CY-3,25,138,Ink,true);
    D.Badge({B.X+216,CY-20,80,36},Ink,Ink,2,0);
    D.Text(FString::Printf(TEXT("%d/%d"),Count,Goal),B.X+256,CY-3,19,70,Cream,true,.5f);
    D.EndTilt();
    const float SX=B.X+25,SY=CY-3-3*D.Pop(B);
    D.Tilt(SX,SY,-12.f);
    D.Badge({SX-33,SY-33,66,72},Cream,Ink,4,4);
    D.Box(SX-24,SY-24,48,45,Red);
    Spark(D,SX,SY-1,21,Gold,5);
    D.EndTilt();
    Spark(D,SX+31,SY-31,11+2*FMath::Sin(Time*3.f),Focus?Gold:Mint);
}

static void DrawPostcard(FPainter& D,UTexture2D* Sky,UTexture2D* Art)
{
    D.Image(Sky,Board);
    const float X=Board.X,Y=Board.Y;
    // Toy skyline and clouds behind the courier.
    for(int I=0; I<5; ++I)
    {
        const float CX=X+686+72*I;
        D.Circle(CX,Y+302+18*(I%2),42+(I%3)*8,Cream);
    }
    D.Box(X+680,Y+310,340,230,Cream);
    for(int I=0; I<6; ++I)
    {
        const float H=118+((I*5)%7)*18;
        const float BX=X+648+I*62, BY=Y+Board.H-H;
        D.Box(BX,BY,62,H,Ink);
        D.Box(BX+4,BY+4,54,H-4,I%2 ? Color(0x234285) : Color(0x2c65b0));
        for(int R=0; R<5; ++R)
            for(int C=0; C<2; ++C)
                if(24+24*R<H) D.Box(BX+12+22*C,BY+14+24*R,14,10,(R+C+I)%3 ? Mint : Gold);
    }
    if(Art)
    {
        // The face in VictoryIllust is at (72%, 31%). Centre it under piece 70.
        constexpr float W=896.f;
        const float H=W*Art->GetSizeY()/FMath::Max(1,Art->GetSizeX());
        const float L=Board.W*.5f-W*.72f, T=Board.H*.5f-H*.31f;
        const FVector2D From(FMath::Max(0.f,L),FMath::Max(0.f,T));
        const FVector2D To(FMath::Min(Board.W,L+W),FMath::Min(Board.H,T+H));
        D.Canvas->K2_DrawTexture(Art,D.At(X+From.X,Y+From.Y),(To-From)*D.Frame.Scale,
            (From-FVector2D(L,T))/FVector2D(W,H),(To-From)/FVector2D(W,H),
            FLinearColor::White,BLEND_Translucent,0,FVector2D::ZeroVector);
    }
    D.Tilt(X+192,Y+105,-9);
    D.Text(TEXT("SPECIAL"),X+43,Y+62,65,276,Gold,true,0,6,Red);
    D.Text(TEXT("DELIVERY!"),X+24,Y+122,72,356,Cream,true,0,6,Red);
    D.EndTilt();
    D.Tilt(X+889,Y+438,6);
    D.Badge({X+792,Y+408,197,62},Red,Ink,5,6);
    D.Text(TEXT("배달 완료!"),X+890,Y+437,32,173,Cream,true,.5f);
    D.EndTilt();
    Spark(D,X+826,Y+120,58,Gold,5);
    Spark(D,X+930,Y+189,38,Mint,5);
    Spark(D,X+744,Y+60,20,Cream);
    Spark(D,X+937,Y+66,24,Cream);
    Spark(D,X+186,Y+231,32,Cream);
    Spark(D,X+73,Y+310,17,Mint);
    Spark(D,X+759,Y+302,32,Cream);
    Spark(D,X+834,Y+327,16,Gold);
    Spark(D,X+700,Y+435,27,Cream);
    Spark(D,X+93,Y+465,35,Gold,5);
}

// Paint all opaque puzzle backs in one batch. Later tabs cover the joins below them.
static void DrawBacks(FPainter& D,int32 Open,float Phase,float Time)
{
    const auto& Layout=Pieces();
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve((Goal-Open)*102);
    auto Triangle=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor Tint)
    {
        auto& T=Tris.AddDefaulted_GetRef();
        T.V0_Pos=A; T.V1_Pos=B; T.V2_Pos=C;
        T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
        T.V0_Color=T.V1_Color=T.V2_Color=Tint;
    };
    auto Rect=[&](float X,float Y,float W,float H,FLinearColor Tint)
    {
        const FVector2D A=D.At(X,Y),B=D.At(X+W,Y),C=D.At(X+W,Y+H),E=D.At(X,Y+H);
        Triangle(A,B,C,Tint);
        Triangle(A,C,E,Tint);
    };
    auto Knob=[&](FVector2D Center,float Radius,FLinearColor Tint)
    {
        const FVector2D C=D.At(Center.X,Center.Y);
        const float R=Radius*D.Frame.Scale;
        FVector2D Prev=C+FVector2D(R,0);
        for(int K=1; K<=16; ++K)
        {
            const float A=K*UE_PI/8.f;
            const FVector2D P=C+FVector2D(FMath::Cos(A),FMath::Sin(A))*R;
            Triangle(C,Prev,P,Tint);
            Prev=P;
        }
    };
    for(int I=Open; I<Goal; ++I)
    {
        const auto& Piece=Layout[I];
        const FMenuRect& B=Piece.Rect;
        const bool Last=I==Goal-1, Next=I==Open;
        const float CX=B.X+B.W*.5f,CY=B.Y+B.H*.5f;
        const float Scale=Next ? 1.f-FMath::SmoothStep(.15f,1.f,Phase) : 1.f;
        if(Scale<.09f) continue;
        const float W=B.W*Scale,H=B.H*Scale,L=CX-W*.5f,T=CY-H*.5f;
        const float Rim=1.6f*Scale;
        const FLinearColor Fill=Next ? Gold : Last ? Color(0x233468) :
            Color((I%2) ? 0x31487c : 0x3b548e);
        Rect(L-Rim,T-Rim,W+2*Rim,H+2*Rim,Ink);
        for(const FVector2D& Tab:Piece.Tabs)
            Knob(FVector2D(CX,CY)+(Tab-FVector2D(CX,CY))*Scale,12.5f*Scale,Ink);
        Rect(L+Rim,T+Rim,W-2*Rim,H-2*Rim,Fill);
        Rect(L+Rim,T+Rim,W-2*Rim,3*Scale,Next?Cream:Color(0x5675ae));
        for(const FVector2D& Tab:Piece.Tabs)
            Knob(FVector2D(CX,CY)+(Tab-FVector2D(CX,CY))*Scale,9.3f*Scale,Fill);
        if(!Last)
        {
            const float R=Next ? 16.f+1.5f*FMath::Sin(Time*4.f) : 8.f;
            Star(Tris,D.At(CX,CY),D.Frame.Scale*R*Scale,Next?Ink:Color(0x526ba5));
        }
    }
    D.Canvas->K2_DrawTriangle(nullptr,MoveTemp(Tris));
    if(Open<Goal-1 || Phase<.15f)
    {
        const FMenuRect& Face=Layout.Last().Rect;
        const float CX=Face.X+Face.W*.5f,CY=Face.Y+Face.H*.5f;
        D.Lock(CX,CY-17,1.08f);
        D.Text(TEXT("★ 70"),CX,CY+46,28,165,Open==Goal-1?Ink:Gold,true,.5f);
    }
}

static void DrawGallery(FPainter& D,UTexture2D* Sky,UTexture2D* Art,float Progress,int Target,
                        bool Preview,float Time)
{
    const int32 Open=FMath::FloorToInt(Progress);
    const bool Done=Open==Goal;
    const bool Moving=Open<Target;
    D.DrawBack();
    D.Tilt(358,52,-2);
    D.Text(TEXT("특전 일러스트"),212,50,47,325,Gold,true,0,5,Red);
    D.EndTilt();
    D.Badge({568,27,325,50},Panel,Ink,4,4);
    D.Text(FString::Printf(TEXT("★ %d / %d"),Open,Goal),638,51,23,119,Gold,true,.5f);
    D.Box(709,44,164,15,Ink);
    if(Open>0) D.Box(709,44,164.f*Open/Goal,15,Mint);
    if(Target>0)
    {
        D.PopTilt(BonusReplay,1.f);
        D.Badge(BonusReplay,Mint,Ink,4,4);
        D.Text(Moving ? TEXT("건너뛰기") : TEXT("다시 조립"),1080,50,23,162,Ink,true,.5f);
        D.Keycap(1170,37,59,27,TEXT("Enter"),Cream,Ink);
        D.EndTilt();
    }
    D.Badge({Board.X-12,Board.Y-12,Board.W+24,Board.H+24},Done?Gold:Cream,Ink,5,7);
    DrawPostcard(D,Sky,Art);
    if(!Done) DrawBacks(D,Open,Progress-Open,Time);
    if(Preview)
        D.Text(TEXT("PREVIEW    ◀ / ▶  조각 수 변경     ·     Home  0개     ·     End  70개"),640,686,18,1000,Mint,true,.5f);
    else if(Moving)
        D.Text(TEXT("별 하나에 한 조각!    ·    일러스트를 조립하는 중"),640,686,19,850,Cream,true,.5f);
    else if(Done)
        D.Text(TEXT("특전 일러스트 완성!"),640,685,23,690,Gold,true,.5f);
    else
        D.Text(FString::Printf(TEXT("별 하나에 한 조각!    ·    완성까지 별 %d개"),Goal-Target),640,686,19,850,Cream,true,.5f);
}
} // namespace Bonus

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
        FSlateApplication::Get().GetRenderer()->GetFontMeasureService(),P->MenuHover,GetWorld()->GetRealTimeSeconds()};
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
        D.Image(IsTitle && !P->bSettingsOpen ? TitleBackground.Get() : ResultBgTex.Get(),{0,0,1280,720});
    }
    const float Time=GetWorld()->GetRealTimeSeconds();
    if(P->bSettingsOpen && !Reveal)
    {
        D.DrawSettings(P->SettingsRow,FMath::RoundToInt(P->BgmVolScale()*100.f),
            FMath::RoundToInt(P->SfxVolScale()*100.f));
    }
    else if(IsTitle)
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
            Bonus::DrawButton(D,P->EarnedPieces(),P->CanOpenBonus(),P->TitleChoice==3,Time);
            D.DrawQuitButton(P->TitleChoice==4);
            D.DrawSettingsButton();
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
            const FMenuRect B=I==0 ? Start : I==1 ? Choose : Help;
            const bool Locked=I==1 && !P->CanSelect();
            const float T=D.Pop(B);
            D.PopTilt(B,-1.5f,Locked ? 0.f : .038f,Locked ? 0.f : 3.f);
            const FLinearColor Fill=Locked ? Color(0x3d486b)
                : Focus ? Mint
                : (I==2 ? Gold : Cream);
            D.Badge(B,Fill,Ink,5,8+3*T);
            const TCHAR* BtnText=I==0 ? TEXT("배달 출발!") : I==1 ? TEXT("스테이지 선택") : TEXT("도움말");
            D.Text(BtnText,B.X+53+(Focus?9:0),B.Y+B.H/2-2,I==2?32:34,268,Locked?Color(0xb1bbcf):Ink,true);
            if(Locked) D.Lock(B.X+B.W-49,B.Y+B.H/2-3*T,.64f+.08f*T);
            else if(Focus) D.Text(TEXT("▶▶"),B.X+B.W-54+10*T,B.Y+B.H/2,23,54,Ink,true,.5f);
            else if(I==2) D.Text(TEXT("?"),B.X+B.W-48,B.Y+B.H/2-1,30,44,Ink,true,.5f);
            if(!Locked && T>.05f)
            {
                Bonus::Spark(D,B.X+3,B.Y+12,15*T,Gold);
                Bonus::Spark(D,B.X-10,B.Y+31,8*T,Cream);
            }
            D.EndTilt();
        }
        Canvas->Canvas->PopTransform();
        if(!Reveal && !P->bScreenChange && !P->CanOpenBonus())
            Bonus::DrawNotice(D,P->BonusNoticeUntil-Time);
        if(P->bQuitOpen) D.DrawQuitPrompt(P->bQuitSelected);
        if(Reveal)
        {
            const float Flash=FMath::Max(0.f,1.f-FMath::Abs(Age-.24f)/.18f);
            DrawRect(FLinearColor(1,.94f,.75f,.8f*Flash),0,0,Canvas->SizeX,Canvas->SizeY);
            if(Exit>=1.f) return;
        }
    }
    else if(P->Screen==ACourier::EScreen::Bonus)
    {
        if(!BonusBackground) BonusBackground=Bonus::MakeBackground();
        Bonus::DrawGallery(D,BonusBackground,VictoryIllustTex,P->BonusProgress(),P->BonusTarget,P->bPreviewAll,Time);
    }
    else if(P->Screen==ACourier::EScreen::Help)
    {
        const FLinearColor Coral=Color(0xff6b7a);
        D.DrawBack();
        D.Tilt(300,52,-2.f);
        D.Text(TEXT("도움말"),206,50,50,210,Gold,true,0.f,5,Red);
        D.EndTilt();

        const TCHAR* TabNames[3]={TEXT("1. 기본 조작"),TEXT("2. 오브젝트"),TEXT("3. 점수 · 팁")};
        for(int32 T=0; T<3; ++T)
        {
            const FMenuRect TB=HelpTabBtn(T);
            const bool Active=(P->HelpTab==T);
            D.PopTilt(TB,Active ? -1.5f : 1.f);
            D.Badge(TB,Active ? Mint : Color(0x233362),Active ? Gold : D.Hover.Current==TB ? Mint : Ink,4,5);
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
            D.Text(TEXT("별점과 배지"),78,518,22,360,Gold,true);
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
                {TEXT("05"), TEXT("별 하나에 한 조각!"),
                 TEXT("30스테이지 클리어로 특전 해금! 별 70개로 그림을 완성하세요."), Gold, Gold, true}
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
        D.DrawBack();
        D.Tilt(320,52,-2.f);
        D.Text(TEXT("스테이지 선택"),200,50,46,340,Gold,true,0.f,5,Red);
        D.EndTilt();

        // Total star & burst badge summary chip
        const int32 AllStars=P->TotalStars();
        const int32 MaxStars=Stages::Count()*3;
        const int32 AllBursts=P->TotalBurstBadges();
        D.Badge({842,28,322,48},Ink,Gold,3,4);
        D.Text(FString::Printf(TEXT("★ %d/%d   ·   폭발 %d/%d"),AllStars,MaxStars,AllBursts,Stages::Count()),
            1003,52,20,302,Gold,true,.5f);

        D.DrawSettingsButton();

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
            const bool Hot=bWorldOpen && D.Hover.Current==TB;
            if(bWorldOpen) D.PopTilt(TB,0.f,.025f,3.f);
            D.Badge(TB,Hot ? Color(0x475f99) : bActive ? Color(0x344779) : (bWorldOpen ? Panel : Color(0x1a223b)),
                bActive ? Gold : (bWorldOpen ? Accent : Ink),3,4);
            D.Box(TB.X+3,TB.Y+3,TB.W-6,5,bWorldOpen ? Accent : Color(0x3a4668));
            D.Text(WInfo.ShortName,TB.X+TB.W*.5f,TB.Y+20,16,TB.W-12,
                bActive ? Gold : (bWorldOpen ? Cream : Color(0x7c87a6)),true,.5f);
            if(bWorldOpen)
                D.Text(FString::Printf(TEXT("★ %d/%d"),P->WorldStars(WIdx),WLen*3),
                    TB.X+TB.W*.5f,TB.Y+37,14,TB.W-12,Accent,false,.5f);
            else
                D.Text(TEXT("LOCKED"),TB.X+TB.W*.5f,TB.Y+37,13,TB.W-12,Color(0x7c87a6),true,.5f);
            if(bWorldOpen) D.EndTilt();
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
            const float T=D.Pop(B);
            const bool Hot=D.Hover.Current==B;
            D.PopTilt(B,Focus ? -1.6f : .85f*T,.022f,3.f);
            D.Badge(B,Focus ? Color(0x344779) : Hot ? Color(0x244665) : Panel,Focus ? Gold : Hot ? Mint : Ink,4,5+2*T);
            D.Box(X+4,Y+4,B.W-8,6,Theme);
            D.Image(Thumb,{X+4,Y+10,B.W-8,112},true);
            D.Badge({X+10,Y+16,46,30},Ink,Cream,2,2);
            D.Text(FString::Printf(TEXT("%02d"),StageNum),X+33,Y+31,21,38,Gold,true,.5f);
            if(T>.05f)
            {
                Bonus::Spark(D,X+B.W-17,Y+23,14*T,Focus ? Gold : Mint);
                Bonus::Spark(D,X+B.W-34,Y+36,7*T,Cream);
            }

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
            D.EndTilt();
        }

        // Right Detail Panel
        const int32 Index=FMath::Clamp(P->SelectedStage-1,0,Stages::Count()-1);
        const auto& Choice=Stages::Get(Index+1);
        const auto& ChoiceWorld=Stages::World(Choice.World);
        const int32 High=(P->Records && P->Records->BestScores.IsValidIndex(Index)) ? P->Records->BestScores[Index] : 0;
        const bool bNorm=(P->Records && P->Records->NormalCleared.IsValidIndex(Index)) && P->Records->NormalCleared[Index];
        const bool bBrst=(P->Records && P->Records->BurstCleared.IsValidIndex(Index)) && P->Records->BurstCleared[Index];
        const FLinearColor Tint=Color(ChoiceWorld.AccentRGB);

        D.Badge({842,92,407,574},Color(0x162143),Ink,5,7);
        D.Box(847,97,397,8,Gold);
        D.Text(FString::Printf(TEXT("STAGE %02d"),Index+1),867,140,39,218,Gold,true,0,3);
        D.Text(ChoiceWorld.Name,1223,140,20,135,Tint,false,1);
        D.Text(Choice.Title,867,188,27,358,Cream,true);
        D.Box(861,215,370,213,Ink);
        D.Image(GetThumb(Index),{866,220,360,203},true);
        D.Text(TEXT("최고 기록"),868,461,17,140,Tint,true);
        D.Text(BestText(High),868,492,27,168,Cream,true);
        D.Stars(1133,478,23,StarsForScore(High));

        // Dual mastery pills in detail panel
        D.Badge({868,530,170,34},bNorm ? Mint : Panel,bNorm ? Ink : Color(0x3b4a70),2,2);
        D.Text(bNorm ? TEXT("일반 배달 완료!") : TEXT("일반 배달 미달성"),953,547,15,156,bNorm ? Ink : Color(0x90a0c0),true,.5f);
        D.Badge({1054,530,170,34},bBrst ? Color(0xff7d32) : Panel,bBrst ? Gold : Color(0x3b4a70),2,2);
        D.Text(bBrst ? TEXT("폭발 지름길 완료!") : TEXT("폭발 지름길 도전!"),1139,547,15,156,bBrst ? Ink : Color(0x90a0c0),true,.5f);

        D.PopTilt(Go,-1.5f,.045f,4.f);
        D.Badge(Go,D.Hover.Current==Go ? Gold : Mint,Ink,4,5+3*D.Pop(Go));
        D.Text(TEXT("배달 시작!  ▶"),1046,621,28,320,Ink,true,.5f);
        D.EndTilt();

        D.Text(TEXT("Q / E 월드 전환   ·   1성 성공   2성 1,100점   3성 1,400점"),
            822,682,16,788,Gold,false,1);
    }

    if(Frame.Origin.Y>0)
        DrawRect(Ink,0,Frame.Origin.Y+720*Frame.Scale,Canvas->SizeX,Frame.Origin.Y+1);
    D.Box(0,0,1280,12*(1-Exit),Ink);
    D.Box(0,0,1280,8*(1-Exit),Mint);
    D.Box(0,706+14*Exit,1280,14*(1-Exit),Ink);
    D.Box(0,710+10*Exit,1280,10*(1-Exit),Gold);
}
