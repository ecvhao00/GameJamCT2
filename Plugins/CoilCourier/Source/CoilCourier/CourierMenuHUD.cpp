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

// Cache the printed sunburst as one opaque background, independent of the 3D stage.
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
        // The shackle, hard shadow and keyhole scale together on both menu sizes.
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
        Image(Thumb,{B.X+4,B.Y+4,B.W-8,129},true,Color(0x444e72));
        Box(B.X+4,B.Y+4,B.W-8,129,FLinearColor(.01f,.016f,.05f,.42f));
        Text(FString::Printf(TEXT("%02d"),Number),B.X+13,B.Y+23,22,44,Cream,true);
        const float CX=B.X+B.W/2;
        Tilt(CX,B.Y+80,-6);
        Lock(CX,B.Y+80,1.f);
        EndTilt();
        Tilt(CX,B.Y+153,-5);
        Badge({B.X+6,B.Y+133,B.W-12,40},Gold,Ink,3,4);
        for(float Side : {-1.f,1.f})
            for(int I=0;I<3;++I)
            {
                const float SX=CX+Side*(44+I*8);
                Tilt(SX,B.Y+153,21);
                Box(SX-2,B.Y+137,4,32,Ink);
                EndTilt();
            }
        Text(TEXT("LOCKED"),CX,B.Y+152,18,77,Ink,true,.5f);
        EndTilt();
        Text(FString::Printf(TEXT("%02d 클리어 후"),Number-1),CX,B.Y+201,16,125,Color(0xbcc5dc),false,.5f);
        Text(TEXT("잠금 해제"),CX,B.Y+222,17,125,Cream,false,.5f);
    }
    // Cut a circular aperture in the actual title backdrop to reveal the live level.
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
        for(int N=1; N<=UE_ARRAY_COUNT(Stages::Layouts); ++N)
        {
            const FString Name=FString::Printf(TEXT("T_UI_StageThumb_%02d"),N);
            StageThumbs.Add(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/CoilCourier/UI/Textures/%s.%s"),*Name,*Name)));
        }
    }
    FMenuFrame Frame(Canvas->SizeX,Canvas->SizeY);
    FPainter D{Canvas,this,DisplayFont?DisplayFont.Get():GEngine->GetLargeFont(),
        BodyFont?BodyFont.Get():GEngine->GetLargeFont(),Frame,
        FSlateApplication::Get().GetRenderer()->GetFontMeasureService()};
    const bool Reveal=P->Screen==ACourier::EScreen::Departure;
    const float Age=Reveal?P->DepartureAge():0.f;
    const float Exit=FMath::SmoothStep(.85f,1.54f,Age);
    const float Aperture=FMath::SmoothStep(1.05f,1.86f,Age);
    if(Aperture>=1)
    {
        // A short hand-inked burst accents the full-body reveal. Keep the face and feet clear.
        const float Beat=(Age-3.28f)/.58f;
        if(Beat>0 && Beat<1)
        {
            TArray<FCanvasUVTri> Rays;
            const float Life=FMath::Min(1.f,Beat*10.f)*(1.f-Beat*Beat);
            const FVector2D Center(Canvas->SizeX*.5,Canvas->SizeY*.5);
            for(int N=0;N<48;N++)
            {
                const float A=N*UE_PI/24.f+.024f*FMath::Sin(N*5.1f);
                const FVector2D Radial(FMath::Cos(A)*Canvas->SizeX,FMath::Sin(A)*Canvas->SizeY);
                const FVector2D Cross(-FMath::Sin(A),FMath::Cos(A));
                const FVector2D Root=Center+Radial*.74f;
                const float Width=(N%3?8.f:23.f)*Frame.Scale*Life;
                const float Vertical=FMath::Square(FMath::Sin(A));
                const float Length=(N%3?.30f:.38f)+.032f*FMath::Sin(N*3.5f)-.215f*Vertical*Vertical;
                for(int Layer=0;Layer<2;Layer++)
                {
                    FCanvasUVTri& Tri=Rays.AddDefaulted_GetRef();
                    const float Half=Width*(Layer?.7f:1.f);
                    Tri.V0_Pos=Root-Cross*Half;
                    Tri.V1_Pos=Root+Cross*Half;
                    Tri.V2_Pos=Root-Radial*(.18f+(Length-(Layer?.035f:0.f))*Life);
                    Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
                    Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Layer ? (N%3?Cream:Gold) : Ink;
                }
            }
            Canvas->K2_DrawTriangle(nullptr,MoveTemp(Rays));
        }
        return;
    }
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
        D.Image(TitlePortrait,{688,48+Bob,563,712},false,FLinearColor(.01f,.02f,.07f,.34f*Alpha),2.f);
        D.Image(TitlePortrait,{678,38+Bob,563,712},false,FLinearColor(1,1,1,Alpha),2.f);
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

        Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(FVector(-(Frame.Origin.X+740*Frame.Scale)*Exit,0,0)));
        D.Tilt(340,211,-4.f);
        D.Text(TEXT("Amazing"),55,93,106,535,Red,true,0,8,Ink);
        D.Text(TEXT("Vending Machine"),40,193,90,615,Gold,true,0,7,Ink);
        D.Text(TEXT("Delivery Action"),61,279,84,584,Mint,true,0,7,Ink);
        D.Badge({82,350,429,45},Ink,Cream,3,5);
        D.Text(TEXT("두근두근 현관 특급 배달 대작전!"),296,371,24,395,Cream,false,.5f);
        D.EndTilt();

        for(int I=0;I<2;++I)
        {
            const bool Focus=P->TitleChoice==I;
            FMenuRect B=I==0 ? Start : Choose;
            if(Focus) B.X+=9;
            D.Tilt(B.X+B.W/2,B.Y+40,-1.5f);
            const bool Locked=I==1 && !P->CanSelect();
            D.Badge(B,Locked?Color(0x3d486b):Focus?Mint:Cream,Ink,5,8);
            D.Text(I==0 ? TEXT("배달 출발!") : TEXT("스테이지 선택"),B.X+53,B.Y+B.H/2-2,35,268,Locked?Color(0xb1bbcf):Ink,true);
            if(Locked) D.Lock(B.X+B.W-49,B.Y+B.H/2,.67f);
            else if(Focus) D.Text(TEXT("▶▶"),B.X+B.W-54,B.Y+B.H/2,23,54,Ink,true,.5f);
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
    else
    {
        D.Tilt(108,59,-3.f);
        D.Badge(Back,Red,Ink,4,4);
        D.Text(TEXT("◀ 타이틀"),111,56,22,137,Cream,true,.5f);
        D.EndTilt();
        D.Tilt(350,55,-2.f);
        D.Text(TEXT("스테이지 선택"),211,49,51,355,Gold,true,0.f,5,Red);
        D.EndTilt();

        const FLinearColor ThemeColors[]={Color(0x65caff),Mint,Color(0xff9a32)};
        const TCHAR* Themes[]={TEXT("도시 낮"),TEXT("숲과 호수"),TEXT("사막 석양")};
        const auto BestText=[](int32 Score)
        {
            return Score>0 ? FText::AsNumber(Score).ToString()+TEXT("점") : FString(TEXT("기록 없음"));
        };
        for(int N=0;N<UE_ARRAY_COUNT(Stages::Layouts);++N)
        {
            const auto& Data=Stages::Layouts[N];
            const FMenuRect B=Card(N);
            if(!P->CanEnter(N+1))
            {
                D.LockedCard(B,N+1,StageThumbs[N]);
                continue;
            }
            const bool Focus=N==P->SelectedStage-1;
            const float X=B.X,Y=B.Y,CX=X+B.W/2;
            const FLinearColor Theme=ThemeColors[Data.Theme];
            if(Focus) D.Tilt(CX,Y+B.H*.5f,-2.f);
            D.Badge(B,Focus ? Color(0x344779) : Panel,Focus?Gold:Ink,4,5);
            D.Box(X+4,Y+4,B.W-8,6,Theme);
            D.Image(StageThumbs[N],{X+4,Y+10,B.W-8,104},true);
            D.Badge({X+9,Y+16,44,31},Ink,Cream,2,2);
            D.Text(FString::Printf(TEXT("%02d"),N+1),X+31,Y+30,22,35,Gold,true,.5f);
            // Give long Korean names two lines instead of shrinking to thumbnail size.
            FString Name(Data.Title);
            int32 Split=INDEX_NONE;
            if(Name.Len()>8)
                for(int I=1;I<Name.Len()-1;++I)
                    if(Name[I]==' ' && FMath::Abs(I-Name.Len()/2)<FMath::Abs(Split-Name.Len()/2))
                        Split=I;
            if(Split!=INDEX_NONE)
            {
                D.Text(Name.Left(Split),CX,Y+134,17,130,Cream,false,.5f);
                D.Text(Name.Mid(Split+1),CX,Y+155,17,130,Cream,false,.5f);
            }
            else D.Text(Name,CX,Y+144,17,130,Cream,false,.5f);
            const int32 High=P->Records->BestScores[N];
            D.Stars(CX,Y+191,14,StarsForScore(High));
            D.Text(BestText(High),CX,Y+224,17,119,High?Gold:Color(0xbbc9eb),false,.5f);
            if(Focus) D.EndTilt();
        }
        const int Index=P->SelectedStage-1;
        const auto& Choice=Stages::Layouts[Index];
        const int High=P->Records->BestScores[Index];
        const int Clocks=Choice.Rings.Num();
        const auto Tint=ThemeColors[Choice.Theme];
        D.Badge({842,108,407,561},Color(0x162143),Ink,5,7);
        D.Box(847,113,397,8,Gold);
        D.Text(FString::Printf(TEXT("STAGE %02d"),Index+1),867,151,37,218,Gold,true,0,3);
        D.Text(Themes[Choice.Theme],1223,151,20,126,Tint,false,1);
        D.Text(Choice.Title,867,190,23,355,Cream);
        D.Image(StageThumbs[Index],{867,214,358,178},true);
        D.Text(TEXT("공략 TIP"),868,420,18,130,Gold,true);
        D.Text(Choice.Hint,868,450,18,358,Cream);
        D.Box(868,474,356,2,Color(0x39496b));
        D.Text(FString::Printf(TEXT("회중시계 %d개  ·  최대 %d초"),Clocks,10+Clocks*2),868,499,19,352,Tint);
        D.Text(TEXT("최고 기록"),868,548,18,96,Cream);
        D.Text(BestText(High),970,548,22,110,Gold,true);
        D.Stars(1162,547,17,StarsForScore(High));
        D.Tilt(1046,615,-1.5f);
        D.Badge(Go,Mint,Ink,4,5);
        D.Text(TEXT("배달 시작!  ▶"),1046,612,28,320,Ink,true,.5f);
        D.EndTilt();
        D.Text(FString::Printf(TEXT("1성  배달 성공     2성  %s     3성  %s"),*BestText(TwoStarScore),*BestText(ThreeStarScore)),
            820,674,17,353,Gold,false,1);
    }
    // Clip portrait overflow at the edges of the reference frame on tall monitors.
    if(Frame.Origin.Y>0)
        DrawRect(Ink,0,Frame.Origin.Y+720*Frame.Scale,Canvas->SizeX,Frame.Origin.Y+1);
    D.Box(0,0,1280,12*(1-Exit),Ink);
    D.Box(0,0,1280,8*(1-Exit),Mint);
    D.Box(0,706+14*Exit,1280,14*(1-Exit),Ink);
    D.Box(0,710+10*Exit,1280,10*(1-Exit),Gold);
}
