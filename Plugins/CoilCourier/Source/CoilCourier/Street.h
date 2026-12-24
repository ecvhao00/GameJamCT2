#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

class UBoxComponent;
class UStaticMeshComponent;

namespace Street
{
constexpr uint32 Ink=0x17243F, Navy=0x213455, Blue=0x2471BC, Mint=0x21F7BB, Cream=0xFFF4D7;
constexpr uint32 Red=0xF44335, Gold=0xFFB522, Teal=0x168688, Glass=0x7FDFF1;
constexpr uint32 NeonPink=0xFF47C2, NeonCyan=0x29F2FF;

FLinearColor Color(uint32 C);

template<typename T=USceneComponent>
T* Node(AActor* Owner,USceneComponent* Parent,FVector P)
{
    T* C=NewObject<T>(Owner);
    if(Parent) C->SetupAttachment(Parent);
    else Owner->SetRootComponent(C);
    C->SetRelativeLocation(P);
    C->RegisterComponent();
    return C;
}

UStaticMeshComponent* Shape(USceneComponent* Parent,FVector P,FVector Size,uint32 C,
    FRotator R=FRotator::ZeroRotator,const TCHAR* Kind=TEXT("Cube"),float Glow=0.32f);
UBoxComponent* Solid(USceneComponent* Parent,FVector P,FVector Size);
void ApplyMat(UStaticMeshComponent* Mesh,const TCHAR* Name);
}
