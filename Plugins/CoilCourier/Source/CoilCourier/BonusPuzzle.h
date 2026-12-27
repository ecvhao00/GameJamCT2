#pragma once
#include "CourierMenuLayout.h"

namespace CourierMenu::Bonus
{
inline constexpr int32 Goal=70;
inline constexpr FMenuRect Board{130,109,1020,540};

struct FPiece
{
    FMenuRect Rect;
    TArray<FVector2D,TInlineAllocator<4>> Tabs;
};

// Order is also paint order. A tab always belongs to the later of two neighbours,
// so removing an unlocked prefix never leaves a hole in an unrevealed piece.
inline const TArray<FPiece>& Pieces()
{
    static const TArray<FPiece> Layout=[]
    {
        TArray<FPiece> Out;
        Out.Reserve(Goal);
        auto Add=[&](FMenuRect Rect)
        {
            FPiece& Piece=Out.AddDefaulted_GetRef();
            Piece.Rect=Rect;
            for(int32 I=0; I<Out.Num()-1; ++I)
            {
                const auto& Prev=Out[I].Rect;
                const float L=FMath::Max(Prev.X,Rect.X), R=FMath::Min(Prev.X+Prev.W,Rect.X+Rect.W);
                const float T=FMath::Max(Prev.Y,Rect.Y), B=FMath::Min(Prev.Y+Prev.H,Rect.Y+Rect.H);
                if(FMath::Abs(T-B)<.01f && R-L>=42.f) Piece.Tabs.Emplace((L+R)*.5f,T);
                if(FMath::Abs(L-R)<.01f && B-T>=42.f) Piece.Tabs.Emplace(L,(T+B)*.5f);
            }
        };
        FMenuRect Area=Board;
        auto Ring=[&](int32 Top,int32 Sides,int32 Bottom,float SideW)
        {
            constexpr float H=58;
            const float SideH=(Area.H-2*H)/Sides;
            for(int I=0; I<Top; ++I)
                Add({Area.X+I*Area.W/Top,Area.Y,Area.W/Top,H});
            for(int I=0; I<Sides; ++I)
                Add({Area.X+Area.W-SideW,Area.Y+H+I*SideH,SideW,SideH});
            for(int I=Bottom-1; I>=0; --I)
                Add({Area.X+I*Area.W/Bottom,Area.Y+Area.H-H,Area.W/Bottom,H});
            for(int I=Sides-1; I>=0; --I)
                Add({Area.X,Area.Y+H+I*SideH,SideW,SideH});
            Area={Area.X+SideW,Area.Y+H,Area.W-2*SideW,Area.H-2*H};
        };
        Ring(11,5,11,92);  //  1-32 clockwise from top left
        Ring(9,3,9,92);    // 33-56
        Ring(5,2,4,166);   // 57-69
        Add(Area);         // 70: keep the whole face together
        check(Out.Num()==Goal);
        return Out;
    }();
    return Layout;
}
}
