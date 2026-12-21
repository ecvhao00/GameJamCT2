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
    inline constexpr FMenuRect Back  {34,33,155,49};
    inline constexpr FMenuRect Go    {867,584,358,61};
    inline constexpr FMenuRect HelpTabBtn(int32 Index)
    {
        return {446.f+Index*272.f,34.f,252.f,52.f};
    }
    inline constexpr FMenuRect Card(int32 Index)
    {
        return {36.f+Index%5*160.f,118.f+Index/5*268.f,146.f,248.f};
    }
}
