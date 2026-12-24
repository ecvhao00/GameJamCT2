#pragma once
#include "CoreMinimal.h"

// All menu geometry, including pointer hit tests, uses the same centred 16:9 space.
namespace CourierMenu
{
    struct FMenuFrame
    {
        float Scale;
        FVector2D Origin;
        FMenuFrame(float Width,float Height)
            : Scale(FMath::Min(Width/1280.f,Height/720.f)),
              Origin((Width-1280*Scale)/2,(Height-720*Scale)/2) {}
    };
    struct FMenuRect
    {
        float X,Y,W,H;
        bool Contains(FVector2D P) const { return P.X>=X && P.X<X+W && P.Y>=Y && P.Y<Y+H; }
    };
    inline constexpr FMenuRect Start {78,422,460,74};
    inline constexpr FMenuRect Choose{78,512,460,72};
    inline constexpr FMenuRect Help  {78,600,460,70};
    inline constexpr FMenuRect Back  {34,28,148,48};
    inline constexpr FMenuRect Go    {867,594,358,58};

    // Title / Select top utility buttons
    inline constexpr FMenuRect TitleSettings{1036,26,212,46};
    inline constexpr FMenuRect SelectSkinBtn{842,28,198,48};
    inline constexpr FMenuRect SelectSetBtn {1052,28,196,48};

    // Settings overlay modal controls
    inline constexpr FMenuRect SettingsPanel{380,176,520,368};
    inline constexpr FMenuRect BgmMinus{618,284,56,44};
    inline constexpr FMenuRect BgmPlus {806,284,56,44};
    inline constexpr FMenuRect SfxMinus{618,360,56,44};
    inline constexpr FMenuRect SfxPlus {806,360,56,44};
    inline constexpr FMenuRect SettingsClose{530,456,220,54};

    inline constexpr FMenuRect HelpTabBtn(int32 Index)
    {
        return {446.f+Index*272.f,34.f,252.f,52.f};
    }
    // 5 World tabs above the 3x2 stage card grid
    inline constexpr FMenuRect WorldTab(int32 WorldIdx)
    {
        return {34.f+WorldIdx*159.f,92.f,150.f,48.f};
    }
    // 3 cols x 2 rows = 6 cards per world
    inline constexpr FMenuRect Card(int32 LocalIndex)
    {
        return {34.f+(LocalIndex%3)*268.f,154.f+(LocalIndex/3)*264.f,252.f,246.f};
    }
}
