// Data-driven 5-World, 30-Stage campaign layout in UE centimetres (+X forward, +Y right, +Z up).
// Zero stage-number hardcoding: all visuals, props, backdrops, themes, and gimmicks are declarative.
#pragma once
#include "CoreMinimal.h"

namespace Stages
{
enum ESurface : uint8
{
    Ground, Ice, Grip, Ramp, Rebound, Frame, SolidWall, Hazard,
    LaunchPad, Moving, Crumble, WindZone, Breakable
};

enum EVisual : uint8
{
    Auto, None,
    CityRoad, CityRoadOffset, CityRooftop, CityBarrier, CityRebound, CityWall, CityCornerBlock,
    ForestStone, ForestPier, ForestIce, ForestRamp, ForestBluff, ForestRebound, ForestWall,
    DesertMesa, DesertSalt, DesertBumper, DesertCactus,
    NeonRoad, NeonRooftop, NeonBumper, NeonWall,
    SkyIsland, SkyDeck, SkyBumper, RouteBlocker,
    GimmickLaunchPad, GimmickMoving, GimmickCrumble, GimmickWind, GimmickBreakGlass
};

enum EBackdrop : uint8
{
    CityOpen, ForestLake, DesertCanyon, NeonCity, SkyClouds
};

struct FWorldInfo
{
    const TCHAR* Name;
    const TCHAR* ShortName;
    uint32 AccentRGB;
    const TCHAR* BgmName;
    const TCHAR* GoalMesh;
    FVector GoalMatOffset;
    EBackdrop Backdrop;
    const TCHAR* VistaMeshPath;
    const TCHAR* RoadMat;
    const TCHAR* HouseMat;
    const TCHAR* RoofMat;
    uint32 Horizon, Mid, Zenith, SunCol, FogCol, LightCol, SkyCol, LowerCol;
    FVector SunDir;
    float SunGlow, SunIntensity, SkyIntensity, FogDensity, FogStart, FogMax;
};

struct FRing
{
    FVector Pos;
    double Yaw = 0.;
};

struct FProp
{
    const TCHAR* Mesh = nullptr; // Non-null -> Stages/Meshes/SM_<Mesh>, null -> BasicShapes Cube
    FVector Pos = FVector::ZeroVector;
    FVector Scale = FVector::OneVector; // World scale for Mesh, or cm Size for Shape Cube
    FRotator Rot = FRotator::ZeroRotator;
    uint32 Color = 0xFFF4D7;
    float Glow = 0.32f;
};

struct FPart
{
    ESurface Type;
    FVector Center, Size;
    FRotator Rotation;
    float Friction, Bounce;
    EVisual Visual = EVisual::Auto;
    bool bSupport = false;
    // Gimmick payload:
    //  LaunchPad : Vec = launch velocity (cm/s)
    //  Moving    : Vec = sinusoidal displacement amplitude (cm), Rate = rad/s, Phase = rad
    //  Crumble   : Vec.X = collapse delay (s, default 1.15), Vec.Y = drop depth (cm, default 480)
    //  WindZone  : Vec = continuous acceleration (cm/s^2)
    //  Breakable : Vec.X = min break speed (cm/s, default 580; bBlown always breaks)
    FVector Vec = FVector::ZeroVector;
    float Rate = 0.f;
    float Phase = 0.f;
};

struct FStage
{
    int32 World;
    const TCHAR* Title;
    const TCHAR* Hint;
    FVector Door, GoalSize, House, HouseSize;
    double Yaw;
    double VistaZ;
    FVector OverviewDir; // ZeroVector -> automatic bounding-box overview angle
    TArray<FRing> Rings;
    TArray<FPart> Parts;
    TArray<FProp> Props;
};

inline const FWorldInfo Worlds[] = {
    {   // 0: City Daytime
        TEXT("도시 낮"), TEXT("W1 도시"), 0x65CAFF, TEXT("BGM_City"),
        TEXT("Goal_CityHouse"), {265, 0, 0}, EBackdrop::CityOpen,
        TEXT("/CoilCourier/Vistas/Meshes/SM_Vista_CityPerimeter.SM_Vista_CityPerimeter"),
        TEXT("MI_K_RoadCity"), TEXT("MI_K_HouseClayCity"), TEXT("MI_K_ToyRoof"),
        0xDAF0FF, 0x5BB2F5, 0x1664C8, 0xFFFCEB, 0xB8E0FC, 0xFFF8EB, 0xB8DCFA, 0x526E85,
        FVector(-0.48, -0.55, 0.68), 0.55f, 3.4f, 0.90f, 0.0040f, 4500.f, 0.65f
    },
    {   // 1: Forest & Lake Morning
        TEXT("숲과 호수"), TEXT("W2 숲·호수"), 0x00F5B8, TEXT("BGM_Forest"),
        TEXT("Goal_ForestBoathouse"), {225, 0, -17}, EBackdrop::ForestLake,
        TEXT("/CoilCourier/Vistas/Meshes/SM_Vista_Forest.SM_Vista_Forest"),
        TEXT("MI_K_RoadForest"), TEXT("MI_K_HouseClayFor"), TEXT("MI_K_ToyRoof"),
        0xFFF0CF, 0x82CEF2, 0x327FD6, 0xFFE8A4, 0xD2ECF4, 0xFFEBBE, 0xC6E4F2, 0x3F6168,
        FVector(0.83, 0.48, 0.28), 1.15f, 3.3f, 1.05f, 0.0065f, 3600.f, 0.68f
    },
    {   // 2: Desert Sunset
        TEXT("사막 석양"), TEXT("W3 사막"), 0xFF9A32, TEXT("BGM_Desert"),
        TEXT("Goal_DesertDiner"), {220, 0, -20}, EBackdrop::DesertCanyon,
        TEXT("/CoilCourier/Vistas/Meshes/SM_Vista_Desert.SM_Vista_Desert"),
        TEXT("MI_K_RoadDesert"), TEXT("MI_K_HouseClayDes"), TEXT("MI_K_ToyRoofDes"),
        0xFFCB70, 0xE86A44, 0x2B2F70, 0xFFE694, 0xEE9860, 0xFFB466, 0xD89A74, 0x623B2B,
        FVector(0.915, -0.34, 0.20), 1.45f, 3.6f, 1.05f, 0.0055f, 4000.f, 0.70f
    },
    {   // 3: Neon Night City
        TEXT("네온 밤도시"), TEXT("W4 네온 밤"), 0xFF55D8, TEXT("BGM_Neon"),
        TEXT("Goal_NeonTower"), {265, 0, 0}, EBackdrop::NeonCity,
        nullptr,
        TEXT("MI_K_RoadCity"), TEXT("MI_K_HouseClayCity"), TEXT("MI_K_ToyRoof"),
        0x362068, 0x16194A, 0x070B22, 0x7CF7FF, 0x20184D, 0xB8D8FF, 0x8AA6FF, 0x2E1A58,
        FVector(-0.42, 0.58, 0.69), 0.90f, 2.3f, 1.15f, 0.0060f, 3400.f, 0.74f
    },
    {   // 4: Sky Cloud Factory
        TEXT("구름 공장"), TEXT("W5 구름"), 0xFFE052, TEXT("BGM_Sky"),
        TEXT("Goal_SkyTerminal"), {265, 0, 0}, EBackdrop::SkyClouds,
        TEXT("/CoilCourier/Vistas/Meshes/SM_Vista_Sky.SM_Vista_Sky"),
        TEXT("MI_K_SidewalkCity"), TEXT("MI_K_HouseClayCity"), TEXT("MI_K_ToyRoof"),
        0x5CB9F8, 0x268CE8, 0x0E46A8, 0xFFF2B2, 0x73C7FA, 0xFFF8E6, 0x9CD6FF, 0x4C98DA,
        FVector(0.60, -0.45, 0.66), 1.05f, 3.0f, 0.82f, 0.0020f, 5200.f, 0.42f
    },
};

inline const FStage Layouts[] = {
    // =========================================================================
    // WORLD 1: 도시 낮 (STAGES 01 ~ 06)
    // =========================================================================
    {   // 01 (Original 01)
        0, TEXT("첫 배달"), TEXT("낮은 가드를 넘으세요  ·  풀 충전 후 앞으로 약 30°"),
        {720,0,119}, {200,300,238}, {990,0,216}, {320,660,432}, 0, -185., FVector::ZeroVector,
        {{{360,0,405}}},
        {
            {Ground,    {350,0,-25},    {2200,900,50},  {0,0,0}, 0.32f, 0.02f, CityRoad, false},
            {Hazard,    {360,0,42.5},   {40,280,85},    {0,0,0}, 0.30f, 0.20f, CityBarrier, false},
            {Rebound,   {490,240,60},   {440,26,120},   {0,0,0}, 0.05f, 0.82f, CityRebound, false},
            {SolidWall, {360,-330,30},  {1000,40,60},   {0,0,0}, 0.30f, 0.10f, CityWall, false},
        },
        {
            {nullptr, {360,-138,.6}, {216,28,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {360, -92,.6}, {216,28,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {360, -46,.6}, {216,28,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {360,   0,.6}, {216,28,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {360,  46,.6}, {216,28,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {360,  92,.6}, {216,28,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {360, 138,.6}, {216,28,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {145,-589,-25}, {278,278,49}, {0,0,0}, 0x9FB593},
            {TEXT("City_StreetProp_TreeLamp"), {145,-604,0}, {.78,.78,.78}},
            {nullptr, {544,589,-25}, {278,278,49}, {0,0,0}, 0x9FB593},
            {TEXT("City_StreetProp_TreeLamp"), {544,536,0}, {.76,.76,.76}},
        }
    },
    {   // 02 (Original 02)
        0, TEXT("코너에 폭발로 박아봐요"), TEXT("오른쪽 골목으로 꺾거나 사선 담장에 튕기세요"),
        {620,660,119}, {300,200,238}, {620,930,216}, {660,320,432}, 90, -185., {-0.55,-0.20,0.87},
        {{{590,80,395}}},
        {
            {Ground,    {340,0,-25},    {1260,540,50},  {0,0,0},  0.32f, 0.02f, CityRoad, false},
            {Ground,    {620,450,-25},  {540,900,50},   {0,0,0},  0.32f, 0.02f, CityRoadOffset, false},
            {SolidWall, {190,440,110},  {400,360,220},  {0,0,0},  0.30f, 0.10f, CityCornerBlock, false},
            {Rebound,   {720,-40,125},  {420,32,250},   {0,45,0}, 0.05f, 0.90f, CityRebound, false},
            {SolidWall, {890,440,65},   {32,620,130},   {0,0,0},  0.30f, 0.10f, CityWall, false},
        },
        {
            {TEXT("City_StreetProp_TreeLamp"), {145,520,220}, {.65,.65,.65}},
            {nullptr, {620,140,.9}, {116,16,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {620,240,.9}, {116,16,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {620,340,.9}, {116,16,1}, {0,0,0}, 0xFFF4D7},
            {nullptr, {620,440,.9}, {116,16,1}, {0,0,0}, 0xFFF4D7},
        }
    },
    {   // 03 (Original 03)
        0, TEXT("자판기 우편함"), TEXT("왼쪽 골목으로 우회하거나 폭발로 금빛 창문을 통과하세요"),
        {1160,0,119}, {200,300,238}, {1430,0,216}, {320,660,432}, 0, -185., FVector::ZeroVector,
        {{{300,-210,395}}, {{890,-200,405}}},
        {
            {Ground,    {640,-100,-25}, {2000,1300,50}, {0,0,0}, 0.32f, 0.02f, CityRoad, false},
            {Frame,     {680,-164,310}, {70,160,620},   {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {680, 302,310}, {70,436,620},   {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {680,   0,165}, {70,168,330},   {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {680,   0,575}, {70,168,90},    {0,0,0}, 0.20f, 0.25f, None, false},
            {SolidWall, {660,-610,70},  {1200,30,140},  {0,0,0}, 0.30f, 0.10f, CityWall, false},
        },
        {
            {TEXT("City_MailSlotWall"), {680,0,0}, {1,1,1}},
            {nullptr, {680,438,310}, {70,164,620}, {0,0,0}, 0xC65538},
            {nullptr, {680,440,626}, {82,164,16},  {0,0,0}, 0xFFF4D7},
            {nullptr, {400,-410,.8}, {72,12,1},    {0,0,0}, 0xFFB522},
            {nullptr, {560,-410,.8}, {72,12,1},    {0,0,0}, 0xFFB522},
            {nullptr, {720,-410,.8}, {72,12,1},    {0,0,0}, 0xFFB522},
            {nullptr, {880,-410,.8}, {72,12,1},    {0,0,0}, 0xFFB522},
            {nullptr, {1080,719,-25}, {320,338,49}, {0,0,0}, 0x9FB593},
            {TEXT("City_StreetProp_TreeLamp"), {1080,665,0}, {1,1,1}},
        }
    },
    {   // 04 (Original 04)
        0, TEXT("옥상을 넘는 배달부"), TEXT("옥상 세 곳을 밟고 올라가세요  ·  두 번째는 오른쪽"),
        {1500,0,699}, {200,300,238}, {1760,0,796}, {300,520,432}, 0, -605., FVector::ZeroVector,
        {{{250,0,445}}, {{740,90,650}}},
        {
            {Ground,  {20,0,-25},    {440,460,50},  {0,0,0}, 0.32f, 0.02f, CityRoad, true},
            {Ground,  {500,0,100},   {360,400,200}, {0,0,0}, 0.32f, 0.02f, CityRooftop, true},
            {Ground,  {980,180,200}, {360,380,400}, {0,0,0}, 0.32f, 0.02f, CityRooftop, true},
            {Ground,  {1500,0,290},  {460,460,580}, {0,0,0}, 0.32f, 0.02f, CityRooftop, true},
            {Rebound, {980,360,445}, {360,20,90},   {0,0,0}, 0.05f, 0.82f, CityRebound, false},
            {SolidWall, {1020, -285, 740}, {140, 410, 1480}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
            {SolidWall, {572, -336, 1175}, {56, 580, 1330}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 05 (NEW W1 — LaunchPad Intro!)
        0, TEXT("플라잉 자판기"), TEXT("민트 스프링 패드에 닿으면 자동으로 높이 튀어 오릅니다!"),
        {1460,0,459}, {200,300,238}, {1730,0,556}, {320,560,432}, 0, -605., FVector::ZeroVector,
        {{{270,0,430}}, {{980,0,740}}},
        {
            {Ground,    {10,0,-25},    {420,440,50},  {0,0,0}, 0.32f, 0.02f, CityRoad, true},
            {LaunchPad, {540,0,78},    {260,260,44},  {0,0,0}, 0.32f, 0.02f, GimmickLaunchPad, true, {370,0,800}},
            {Ground,    {1460,0,170},  {460,460,340}, {0,0,0}, 0.32f, 0.02f, CityRooftop, true},
        },
        {}
    },
    {   // 06 (NEW W1 Boss — Rooftop Express + Pad + MailSlot Burst!)
        0, TEXT("도시의 끝"), TEXT("옥상 점프패드로 뛰어오르거나 우편함 폭발 지름길을 노리세요"),
        {2160,0,539}, {200,300,238}, {2430,0,636}, {320,580,432}, 0, -605., {-0.10,0.2,1.},
        {{{290,-60,420}}, {{850,10,550}}, {{1440,140,760}}},
        {
            {Ground,    {10,0,-25},    {420,440,50},  {0,0,0}, 0.32f, 0.02f, CityRoad, true},
            {Ground,    {580,-120,70}, {360,380,140}, {0,0,0}, 0.32f, 0.02f, CityRooftop, true},
            {Hazard,    {310,-60,80},  {40,220,85},   {0,0,0}, 0.30f, 0.20f, CityBarrier, false},
            {LaunchPad, {1120,140,238},{260,260,44},  {0,0,0}, 0.32f, 0.02f, GimmickLaunchPad, true, {245,0,700}},
            {Ground,    {1680,140,190},{380,380,380}, {0,0,0}, 0.32f, 0.02f, CityRooftop, true},
            {Rebound,   {1680,335,430},{360,24,100},  {0,0,0}, 0.05f, 0.85f, CityRebound, false},
            {Ground,    {2160,0,210},  {460,460,420}, {0,0,0}, 0.32f, 0.02f, CityRooftop, true},
            {SolidWall, {560, 260, 760}, {140, 260, 1480}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
            {SolidWall, {1400, -210, 840}, {160, 400, 1680}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
            {SolidWall, {840, 0, 1420}, {160, 840, 900}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },

    // =========================================================================
    // WORLD 2: 숲과 호수 (STAGES 07 ~ 12)
    // =========================================================================
    {   // 07 (Original 05)
        1, TEXT("호수 징검다리"), TEXT("좁은 돌다리와 넓은 왼쪽 목교 중 하나를 고르세요"),
        {1900,0,199}, {200,300,238}, {2170,0,296}, {320,560,432}, 0, -605., FVector::ZeroVector,
        {{{930,10,440}}, {{290,-190,385}}, {{910,-370,415}}},
        {
            {Ground, {10,0,-25},    {400,440,50},  {0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {Ground, {620,-60,-10}, {190,190,100}, {0,0,0}, 0.32f, 0.02f, ForestStone, true},
            {Ground, {1250,80,10},  {190,190,140}, {0,0,0}, 0.32f, 0.02f, ForestStone, true},
            {Ground, {580,-380,-25},{320,300,50},  {0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {Ground, {1240,-360,-5},{320,300,90},  {0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {Ground, {1900,0,10},   {440,440,140}, {0,0,0}, 0.32f, 0.02f, ForestPier, true},
        },
        {}
    },
    {   // 08 (Original 06)
        1, TEXT("미끄러운 얼음 부두"), TEXT("얼음 위에서 미끄러져 끝의 나무 띠에서 발사하세요"),
        {2200,0,119}, {200,300,238}, {2470,0,216}, {320,560,432}, 0, -605., FVector::ZeroVector,
        {{{340,0,385}}, {{1080,120,375}}, {{1850,110,375}}},
        {
            {Ground,  {0,0,-25},     {380,440,50}, {0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {Ice,     {710,0,-25},   {520,340,50}, {0,0,0}, 0.05f, 0.02f, ForestIce, true},
            {Grip,    {930,0,-23},   {80,340,50},  {0,0,0}, 0.55f, 0.02f, None, false},
            {Rebound, {710,180,45},  {480,20,90},  {0,0,0}, 0.05f, 0.82f, ForestRebound, false},
            {Ice,     {1490,220,-65},{540,340,50}, {0,0,0}, 0.05f, 0.02f, ForestIce, true},
            {Grip,    {1720,220,-63},{80,340,50},  {0,0,0}, 0.55f, 0.02f, None, false},
            {Rebound, {1490,400,5},  {500,20,90},  {0,0,0}, 0.05f, 0.82f, ForestRebound, false},
            {Ground,  {2200,0,-25},  {440,440,50}, {0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {SolidWall, {1060, -330, 995}, {90, 600, 1330}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
            {SolidWall, {1490, -240, 740}, {140, 320, 1480}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 09 (Original 07)
        1, TEXT("갈림길"), TEXT("오른쪽 절벽으로 직행하거나 왼쪽 경사로를 타세요"),
        {1400,0,279}, {200,300,238}, {1670,0,376}, {320,560,432}, 0, -605., FVector::ZeroVector,
        {{{230,120,475}}, {{290,-145,365}}, {{850,-290,425}}},
        {
            {Ground,    {20,0,-25},    {440,460,50},  {0,0,0},  0.32f, 0.02f, ForestPier, true},
            {SolidWall, {750,-10,130}, {300,160,260}, {0,0,0},  0.30f, 0.10f, ForestWall, false},
            {Ground,    {450,240,140}, {340,320,280}, {0,0,0},  0.32f, 0.02f, ForestBluff, true},
            {Ramp,      {560,-290,20}, {360,280,60},  {15,0,0}, 0.32f, 0.02f, ForestRamp, true},
            {Ground,    {1100,-290,50},{320,280,100}, {0,0,0},  0.32f, 0.02f, ForestStone, true},
            {Ground,    {1400,0,80},   {440,440,160}, {0,0,0},  0.32f, 0.02f, ForestPier, true},
        },
        {}
    },
    {   // 10 (NEW W2 — Moving Platform Intro!)
        1, TEXT("가운데 박힌 거대한 기둥"), TEXT("좌우로 오가는 뗏목의 리듬에 맞춰 건너세요!"),
        {1760,0,199}, {200,300,238}, {2030,0,296}, {320,560,432}, 0, -605., FVector::ZeroVector,
        {{{300,0,410}}, {{900,210,430}}, {{1480,0,450}}},
        {
            {Ground, {10,0,-25},    {400,440,50}, {0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {Moving, {600,0,15},    {320,280,50}, {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,220,0}, 1.25f, 0.f},
            {Moving, {1200,0,35},   {320,280,50}, {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,-220,0}, 1.25f, 0.f},
            {Ground, {1760,0,10},   {440,440,140},{0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {SolidWall, {900, 0, 740}, {140, 120, 1520}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 11 (NEW W2 — Crumble Pad Intro!)
        1, TEXT("잔교는 부서진다"), TEXT("금 간 발판은 밟으면 1.3초 뒤 무너집니다! 빠르게 충전!"),
        {2180,0,219}, {200,300,238}, {2450,0,316}, {320,560,432}, 0, -605., {-0.2,0.55,1.},
        {{{290,0,410}}, {{870,-75,425}}, {{1430,-15,465}}, {{1940,60,490}}},
        {
            {Ground,  {10,0,-25},     {400,440,50}, {0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {Crumble, {580,0,-25},    {260,260,50}, {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.30,480,0}},
            {Crumble, {1160,-150,15}, {260,260,50}, {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.30,480,0}},
            {Crumble, {1700,120,55},  {260,260,50}, {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.30,480,0}},
            {Ground,  {2180,0,30},    {440,440,140},{0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {SolidWall, {1160, 235, 800}, {140, 360, 1600}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
            {SolidWall, {1700, -245, 820}, {140, 360, 1640}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 12 (NEW W2 Boss — Ice + Moving + Crumble Grand Cross!)
        1, TEXT("화이트 앨범"), TEXT("얼음 부두 · 이동 뗏목 · 붕괴 잔교를 한 번에 주파하세요"),
        {2460,0,239}, {200,300,238}, {2730,0,336}, {320,560,432}, 0, -605., FVector::ZeroVector,
        {{{320,0,395}}, {{1160,60,435}}, {{1710,10,465}}, {{2220,-50,515}}},
        {
            {Ground,  {0,0,-25},      {380,440,50}, {0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {Ice,     {640,0,-25},    {520,340,50}, {0,0,0}, 0.05f, 0.02f, ForestIce, true},
            {Grip,    {860,0,-23},    {80,340,50},  {0,0,0}, 0.55f, 0.02f, None, false},
            {Rebound, {640,180,45},   {480,20,90},  {0,0,0}, 0.05f, 0.82f, ForestRebound, false},
            {Moving,  {1440,215,15},  {320,280,50}, {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,85,0}, 1.30f, 0.f},
            {Crumble, {1980,-100,75}, {260,260,50}, {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.30,480,0}},
            {Ground,  {2460,0,50},    {440,440,140},{0,0,0}, 0.32f, 0.02f, ForestPier, true},
            {SolidWall, {1440, -210, 840}, {160, 380, 1680}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },

    // =========================================================================
    // WORLD 3: 사막 석양 (STAGES 13 ~ 18)
    // =========================================================================
    {   // 13 (Original 08)
        2, TEXT("선인장 협곡"), TEXT("첫 발판에서 왼쪽으로 꺾어 맞은편 메사로 건너세요"),
        {1320,-560,159}, {200,300,238}, {1590,-560,256}, {320,560,432}, 0, -605., {0.2,0.65,1.},
        {{{340,0,385}}, {{680,-280,405}, -90.}, {{1000,-560,415}}},
        {
            {Ground,  {10,0,-25},      {400,440,50}, {0,0,0},   0.32f, 0.02f, DesertMesa, true},
            {Ground,  {680,0,-25},     {420,400,50}, {0,0,0},   0.32f, 0.02f, DesertMesa, true},
            {Rebound, {910,60,120},    {420,36,240}, {0,-45,0}, 0.05f, 0.92f, DesertBumper, false},
            {Hazard,  {520,-160,85},   {65,65,170},  {0,0,0},   0.30f, 0.20f, DesertCactus, false},
            {Ground,  {680,-560,-5},   {420,400,90}, {0,0,0},   0.32f, 0.02f, DesertMesa, true},
            {Rebound, {630,-670,160},  {440,36,240}, {0,-45,0}, 0.05f, 0.92f, DesertBumper, false},
            {Hazard,  {855,-405,125},  {65,65,170},  {0,0,0},   0.30f, 0.20f, DesertCactus, false},
            {Ground,  {1320,-560,-5},  {440,440,90}, {0,0,0},   0.32f, 0.02f, DesertMesa, true},
            {SolidWall, {360, -350, 760}, {260, 260, 1600}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
            {SolidWall, {1020, -220, 780}, {220, 280, 1600}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 14 (Original 09)
        2, TEXT("메사 관문과 붉은 창문"), TEXT("낮은 아치 아래로 길게 점프한 뒤 오른쪽으로 우회하세요"),
        {1820,0,259}, {200,300,238}, {2090,0,356}, {320,560,432}, 0, -605., FVector::ZeroVector,
        {{{420,0,315}}, {{1090,210,425}}, {{1590,205,480}}},
        {
            {Ground,    {10,0,-25},    {400,440,50},  {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {SolidWall, {420,-245,245},{110,110,490}, {0,0,0}, 0.30f, 0.10f, None, false},
            {SolidWall, {420, 245,245},{110,110,490}, {0,0,0}, 0.30f, 0.10f, None, false},
            {SolidWall, {420,   0,540},{110,600,100}, {0,0,0}, 0.30f, 0.10f, None, false},
            {Ground,    {840,0,-25},   {380,400,50},  {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {Ground,    {1360,410,70}, {340,300,140}, {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {Frame,     {1380,-304,315},{70,440,630}, {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {1380, 164,315},{70,160,630}, {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {1380,   0,165},{70,168,330}, {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {1380,   0,580},{70,168,100}, {0,0,0}, 0.20f, 0.25f, None, false},
            {Ground,    {1820,0,70},   {440,440,140}, {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
        },
        {
            {TEXT("Desert_CanyonArch"), {420,0,0}, {1,1,1}},
            {TEXT("Desert_NeedleGate"), {1380,0,-30}, {1,1,1}},
            {nullptr, {1380,-344.5,315}, {70,359,630}, {0,0,0}, 0xC65A34},
            {nullptr, {1380,-344.5,618}, {78,359,24},  {0,0,0}, 0x873727},
            {nullptr, {1380, 204.5,315}, {70, 79,630}, {0,0,0}, 0xC65A34},
            {nullptr, {1380, 204.5,618}, {78, 79,24},  {0,0,0}, 0x873727},
            {nullptr, {1380,   0.0,620}, {70,330,20},  {0,0,0}, 0x873727},
        }
    },
    {   // 15 (Original 10)
        2, TEXT("선셋 익스프레스"), TEXT("소금 평원 다음은 왼쪽 왕관 바위  ·  금빛 틈은 폭발 지름길"),
        {2680,0,359}, {200,300,238}, {2950,0,456}, {320,620,432}, 0, -605., FVector::ZeroVector,
        {{{330,-50,425}}, {{980,-10,470}}, {{1740,-40,605}}, {{2360,-80,600}}},
        {
            {Ground,  {10,0,-25},      {400,440,50},  {0,0,0},  0.32f, 0.02f, DesertMesa, true},
            {Ground,  {640,-100,50},   {230,230,100}, {0,0,0},  0.32f, 0.02f, DesertMesa, true},
            {Ice,     {1340,80,70},    {520,340,140}, {0,0,0},  0.06f, 0.02f, DesertSalt, true},
            {Grip,    {1560,80,72},    {80,340,140},  {0,0,0},  0.55f, 0.02f, None, false},
            {Rebound, {1360,260,190},  {460,26,100},  {0,-8,0}, 0.05f, 0.88f, DesertBumper, false},
            {Ground,  {2020,-280,170}, {340,300,340}, {0,0,0},  0.32f, 0.02f, DesertMesa, true},
            {Frame,   {2120,-85,450},  {70,80,620},   {0,0,0},  0.20f, 0.25f, None, false},
            {Frame,   {2120, 165,450}, {70,80,620},   {0,0,0},  0.20f, 0.25f, None, false},
            {Frame,   {2120,  40,320}, {70,170,360},  {0,0,0},  0.20f, 0.25f, None, false},
            {Frame,   {2120,  40,730}, {70,170,60},   {0,0,0},  0.20f, 0.25f, None, false},
            {Ground,  {2680,0,120},    {460,480,240}, {0,0,0},  0.32f, 0.02f, DesertMesa, true},
        },
        {
            {TEXT("Desert_NeedleGate"), {2120,40,140}, {1,1,1}},
        }
    },
    {   // 16 (NEW W3 — WindZone Updraft Intro!)
        2, TEXT("협곡 글라이더"), TEXT("상승 기류를 타면 공중에서도 높이 떠오릅니다! 폭발 활강도 가능!"),
        {1860,0,319}, {200,300,238}, {2130,0,416}, {320,560,432}, 0, -605., FVector::ZeroVector,
        {{{300,0,415}}, {{940,0,580}}, {{1560,0,570}}},
        {
            {Ground,   {10,0,-25},    {400,440,50},  {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {Ground,   {600,0,-5},    {380,380,90},  {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {WindZone, {940,0,310},   {340,340,680}, {0,0,0}, 0.0f,  0.0f,  GimmickWind, false, {140,0,760}},
            {Ground,   {1240,0,70},   {380,380,140}, {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {Ground,   {1860,0,100},  {440,440,200}, {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
        },
        {}
    },
    {   // 17 (NEW W3 — Sandstorm Pinball Canyon)
        2, TEXT("모래폭풍 캐니언"), TEXT("이동 메사와 열기류를 타고 사암 범퍼 사이를 누비세요"),
        {1860,-120,319}, {200,300,238}, {2130,-120,416}, {320,560,432}, 0, -605., {0.15,-0.5,1.},
        {{{320,0,400}}, {{640,-280,430}}, {{950,-560,465}}, {{1560,-340,515}}},
        {
            {Ground,   {10,0,-25},      {400,440,50},  {0,0,0},   0.32f, 0.02f, DesertMesa, true},
            {Ground,   {640,0,-25},     {400,380,50},  {0,0,0},   0.32f, 0.02f, DesertMesa, true},
            {Rebound,  {860,50,120},    {400,36,240},  {0,-45,0}, 0.05f, 0.92f, DesertBumper, false},
            {Moving,   {640,-560,35},   {320,280,50},  {0,0,0},   0.32f, 0.02f, GimmickMoving, false, {160,0,0}, 1.25f, 0.f},
            {Hazard,   {860,-360,125},  {65,65,170},   {0,0,0},   0.30f, 0.20f, DesertCactus, false},
            {Ground,   {1300,-520,70},  {380,380,140}, {0,0,0},   0.32f, 0.02f, DesertMesa, true},
            {Rebound,  {1210,-805,220}, {420,36,240},  {0,-35,0}, 0.05f, 0.92f, DesertBumper, false},
            {WindZone, {1560,-340,360}, {300,300,640}, {0,0,0},   0.0f,  0.0f,  GimmickWind, false, {170,150,740}},
            {Ground,   {1860,-120,100}, {440,440,200}, {0,0,0},   0.32f, 0.02f, DesertMesa, true},
            {SolidWall, {1120, -40, 800}, {220, 480, 1680}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 18 (NEW W3 Boss — Twilight Desert 5-Hop Marathon!)
        2, TEXT("벤딩 머신 크루세이더즈"), TEXT("소금 평원 · 붕괴 발판 · 열기류로 이어지는 사막 최종 관문!"),
        {2980,0,439}, {200,300,238}, {3250,0,536}, {320,580,432}, 0, -605., FVector::ZeroVector,
        {{{330,0,415}}, {{1170,-100,480}}, {{1710,-30,545}}, {{2240,10,605}}, {{2740,-60,655}}},
        {
            {Ground,   {10,0,-25},      {400,440,50},  {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {Ice,      {660,0,15},      {520,340,50},  {0,0,0}, 0.06f, 0.02f, DesertSalt, true},
            {Grip,     {880,0,17},      {80,340,50},   {0,0,0}, 0.55f, 0.02f, None, false},
            {Ground,   {1440,-200,80},  {360,340,160}, {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {Crumble,  {1980,140,195},  {260,260,50},  {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.25,480,0}},
            {Ground,   {2500,-120,140}, {360,340,280}, {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
            {WindZone, {2480,220,460},  {280,280,620}, {0,0,0}, 0.0f,  0.0f,  GimmickWind, false, {150,0,720}},
            {Ground,   {2980,0,160},    {460,460,320}, {0,0,0}, 0.32f, 0.02f, DesertMesa, true},
        },
        {}
    },

    // =========================================================================
    // WORLD 4: 네온 밤도시 (STAGES 19 ~ 24)
    // =========================================================================
    {   // 19 (NEW W4 — Breakable Glass Intro!)
        3, TEXT("기물 파손"), TEXT("금 간 강화유리는 고속 점프(6m/s↑)나 폭발로 부수고 통과하세요!"),
        {1780,0,219}, {200,300,238}, {2050,0,316}, {320,580,432}, 0, -605., FVector::ZeroVector,
        {{{310,0,415}}, {{930,0,450}}, {{1510,0,475}}},
        {
            {Ground,    {10,0,-25},    {400,440,50},  {0,0,0}, 0.32f, 0.02f, NeonRoad, true},
            {Ground,    {620,0,20},    {420,400,40},  {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {Breakable, {930,0,260},   {40,340,420},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {1240,0,40},   {400,400,80},  {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {Breakable, {1510,0,290},  {40,340,420},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {1780,0,50},   {460,460,100}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
        },
        {}
    },
    {   // 20 (NEW W4 — Midnight Building Wind + LaunchPad)
        3, TEXT("심야의 옥상"), TEXT("점프패드와 빌딩 상승풍을 타고 야간 마천루를 질주하세요"),
        {2500,0,679}, {200,300,238}, {2770,0,776}, {320,580,432}, 0, -605., FVector::ZeroVector,
        {{{270,0,430}}, {{920,90,740}}, {{1580,20,760}}, {{2190,-70,840}}},
        {
            {Ground,    {10,0,-25},     {400,440,50},  {0,0,0}, 0.32f, 0.02f, NeonRoad, true},
            {LaunchPad, {540,0,78},     {260,260,44},  {0,0,0}, 0.32f, 0.02f, GimmickLaunchPad, true, {290,70,820}},
            {Ground,    {1280,180,190}, {380,380,380}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {WindZone,  {1580,20,540},  {300,300,660}, {0,0,0}, 0.0f,  0.0f,  GimmickWind, false, {120,-60,680}},
            {Ground,    {1840,-100,230},{380,380,480}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {Breakable, {2190,-70,740}, {40,300,380},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {2500,0,280},   {460,460,560}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
        },
        {}
    },
    {   // 21 (NEW W4 — Neon Pinball Arcade)
        3, TEXT("네온 아케이드"), TEXT("네온 핀볼 벽에 튕기며 유리 칸막이를 통쾌하게 깨부수세요"),
        {1740,180,279}, {200,300,238}, {2010,180,376}, {320,580,432}, 0, -605., {-0.15,0.5,1.},
        {{{320,0,400}}, {{640,290,425}}, {{930,580,475}}, {{1480,380,505}}},
        {
            {Ground,    {10,0,-25},    {400,440,50},  {0,0,0},   0.32f, 0.02f, NeonRoad, true},
            {Ground,    {640,0,-25},   {400,400,50},  {0,0,0},   0.32f, 0.02f, NeonRooftop, true},
            {Rebound,   {860,-50,125}, {420,34,250},  {0,45,0},  0.05f, 0.92f, NeonBumper, false},
            {Ground,    {640,580,30},  {400,400,60},  {0,0,0},   0.32f, 0.02f, NeonRooftop, true},
            {Rebound,   {590,790,180}, {440,34,250},  {0,45,0},  0.05f, 0.92f, NeonBumper, false},
            {Breakable, {930,580,260}, {40,320,380},  {0,0,0},   0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {1220,580,60}, {400,400,120}, {0,0,0},   0.32f, 0.02f, NeonRooftop, true},
            {Ground,    {1740,180,80}, {460,460,160}, {0,0,0},   0.32f, 0.02f, NeonRooftop, true},
            {SolidWall, {1140, 100, 780}, {220, 440, 1640}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 22 (NEW W4 — Night Logistics Center: Ice + Shuttle + Crumble + Glass)
        3, TEXT("야간 물류 셔틀 라인"), TEXT("미끄러운 유리 덱에서 셔틀과 붕괴 발판으로 갈아타세요"),
        {2700,0,319}, {200,300,238}, {2970,0,416}, {320,580,432}, 0, -605., {0.35,-0.65,1.},
        {{{330,0,400}}, {{1210,0,435}}, {{1790,-100,490}}, {{2390,-100,545}}},
        {
            {Ground,    {10,0,-25},     {400,440,50},  {0,0,0}, 0.32f, 0.02f, NeonRoad, true},
            {Ice,       {660,0,-25},    {520,340,50},  {0,0,0}, 0.05f, 0.02f, ForestIce, true},
            {Grip,      {880,0,-23},    {80,340,50},   {0,0,0}, 0.55f, 0.02f, None, false},
            {Moving,    {1500,0,35},    {320,280,50},  {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,220,0}, 1.35f, 0.f},
            {Crumble,   {2080,-200,115},{260,260,50},  {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.20,480,0}},
            {Breakable, {2390,-100,380},{40,320,400},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {2700,0,100},   {460,460,200}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {SolidWall, {2080, 210, 820}, {180, 400, 1680}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
            {SolidWall, {1500, 0, 1280}, {180, 960, 920}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 23 (NEW W4 — Skyscraper Double Slot)
        3, TEXT("마천루 더블 슬롯"), TEXT("좌우 외곽 루트로 우회하거나 금빛 창문과 유리를 정면 돌파!"),
        {2300,0,339}, {200,300,238}, {2570,0,436}, {320,580,432}, 0, -605., FVector::ZeroVector,
        {{{300,-150,415}}, {{900,-150,475}}, {{1480,150,535}}, {{2030,150,580}}},
        {
            {Ground,    {10,0,-25},     {400,440,50},  {0,0,0}, 0.32f, 0.02f, NeonRoad, true},
            {Breakable, {600,0,260},    {40,300,420},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {600,-300,30},  {340,320,60},  {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {Ground,    {1200,0,60},    {380,380,120}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {Frame,     {1780,-125,395},{70,80,630},   {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {1780, 125,395},{70,80,630},   {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {1780,   0,245},{70,170,330},  {0,0,0}, 0.20f, 0.25f, None, false},
            {Frame,     {1780,   0,660},{70,170,100},  {0,0,0}, 0.20f, 0.25f, None, false},
            {Ground,    {1760,300,90},  {340,320,180}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {Ground,    {2300,0,110},   {460,460,220}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
        },
        {
            {TEXT("Desert_NeedleGate"), {1780,0,50}, {1,1,1}},
        }
    },
    {   // 24 (NEW W4 Boss — Midnight Neon Finale: 5-6 Hops + All W1-W4 Gimmicks!)
        3, TEXT("자판기 2077"), TEXT("셔틀 · 붕괴 발판 · 점프패드 · 강화유리를 총동원한 야간 보스!"),
        {3700,0,799}, {200,300,238}, {3970,0,896}, {320,600,432}, 0, -605., FVector::ZeroVector,
        {{{300,0,435}}, {{910,-90,545}}, {{1520,0,615}}, {{2090,90,715}}, {{2760,0,980}}, {{3310,0,860}}},
        {
            {Ground,    {10,0,-25},     {400,440,50},  {0,0,0}, 0.32f, 0.02f, NeonRoad, true},
            {Ground,    {600,0,70},     {360,360,140}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {Moving,    {1220,-180,195},{320,280,50},  {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,180,0}, 1.35f, 0.f},
            {Crumble,   {1820,120,295}, {260,260,50},  {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.20,480,0}},
            {LaunchPad, {2360,0,378},   {260,260,44},  {0,0,0}, 0.32f, 0.02f, GimmickLaunchPad, true, {310,0,800}},
            {Ground,    {3120,0,310},   {400,400,620}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
            {Breakable, {3410,0,840},   {40,340,420},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {3700,0,340},   {460,460,680}, {0,0,0}, 0.32f, 0.02f, NeonRooftop, true},
        },
        {}
    },

    // =========================================================================
    // WORLD 5: 구름 위 하늘 공장 (STAGES 25 ~ 30)
    // =========================================================================
    {   // 25 (NEW W5 — Cloud Spring Tower: Vertical +940cm Ascent!)
        4, TEXT("돌고 돌고 돌고"), TEXT("연속 점프패드와 상승풍으로 구름 꼭대기까지 치솟으세요!"),
        {3000,0,1059}, {200,300,238}, {3270,0,1156}, {320,600,432}, 0, -605., FVector::ZeroVector,
        {{{250,0,440}}, {{840,0,830}}, {{1430,90,910}}, {{2060,90,1180}}, {{2710,0,1280}}},
        {
            {Ground,    {10,0,-25},    {420,440,50},  {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {LaunchPad, {500,0,98},    {260,260,44},  {0,0,0}, 0.32f, 0.02f, GimmickLaunchPad, false, {255,0,880}},
            {Ground,    {1180,0,390},  {400,380,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {LaunchPad, {1680,180,558},{260,260,44},  {0,0,0}, 0.32f, 0.02f, GimmickLaunchPad, false, {295,-72,840}},
            {Ground,    {2420,0,790},  {400,380,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Ground,    {3000,0,870},  {460,460,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
        },
        {}
    },
    {   // 26 (NEW W5 — Sky Raft Acrobatics: Moving + Crumble Rhythm)
        4, TEXT("귀찮은 스테이지"), TEXT("구름 사이 이동 덱과 붕괴 발판! 공중제비 보너스를 노려보세요"),
        {3100,0,479}, {200,300,238}, {3370,0,576}, {320,600,432}, 0, -605., FVector::ZeroVector,
        {{{310,0,425}}, {{930,-90,485}}, {{1240,-180,285}}, {{1550,0,550}}, {{2170,30,625}}, {{2790,-60,695}}},
        {
            {Ground,  {10,0,-25},      {420,440,50},  {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Moving,  {620,0,35},      {320,280,50},  {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,200,0}, 1.35f, 0.f},
            {Crumble, {1240,-180,115}, {260,260,50},  {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.15,480,0}},
            {Moving,  {1860,180,195},  {320,280,50},  {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,-200,0}, 1.40f, 0.8f},
            {Crumble, {2480,-120,275}, {260,260,50},  {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.15,480,0}},
            {Ground,  {3100,0,290},    {460,460,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
        },
        {}
    },
    {   // 27 (NEW W5 — Cloud Needle Relay: Updraft + BreakGlass + NeedleGate)
        4, TEXT("은근히 거슬리는 상승기류"), TEXT("지그재그 구름섬을 건너거나 유리와 바늘구멍을 직선 돌파!"),
        {3100,0,539}, {200,300,238}, {3370,0,636}, {320,600,432}, 0, -605., {0.05,-0.5,1.},
        {{{310,-130,425}}, {{930,-130,495}}, {{1550,130,585}}, {{2170,130,665}}, {{2790,0,745}}},
        {
            {Ground,    {10,0,-25},     {420,440,50},  {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Ground,    {620,-260,10},  {340,320,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Breakable, {930,-130,340}, {40,300,380},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {1240,0,90},    {380,360,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {WindZone,  {1550,0,460},   {280,280,620}, {0,0,0}, 0.0f,  0.0f,  GimmickWind, false, {130,0,700}},
            {Ground,    {1860,210,190}, {340,320,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Ground,    {2520,0,270},   {380,360,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Breakable, {2790,0,580},   {40,320,400},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {3100,0,350},   {460,460,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {SolidWall, {620, 190, 760}, {160, 380, 1600}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
            {SolidWall, {1120, 0, 1340}, {180, 960, 960}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 28 (NEW W5 — Zero-G Pinball Sky Deck)
        4, TEXT("스카이 콩콩"), TEXT("구름 빙판에서 90° 꺾어 핀볼 범퍼와 이동 덱을 돌파하세요"),
        {2780,0,419}, {200,300,238}, {3050,0,516}, {320,600,432}, 0, -605., {0.15,-0.5,1.},
        {{{330,0,405}}, {{840,0,165}}, {{920,-290,445}}, {{1230,-580,505}}, {{1850,-380,565}}, {{2470,-90,625}}},
        {
            {Ground,  {10,0,-25},      {420,440,50},  {0,0,0},   0.32f, 0.02f, SkyIsland, false},
            {Ice,     {660,0,-25},     {520,340,50},  {0,0,0},   0.05f, 0.02f, ForestIce, false},
            {Grip,    {880,0,-23},     {80,340,50},   {0,0,0},   0.55f, 0.02f, None, false},
            {Rebound, {1080,60,130},   {420,34,250},  {0,-45,0}, 0.05f, 0.92f, SkyBumper, false},
            {Ground,  {920,-580,10},   {380,360,140}, {0,0,0},   0.32f, 0.02f, SkyIsland, false},
            {Rebound, {860,-790,200},  {440,34,250},  {0,-45,0}, 0.05f, 0.92f, SkyBumper, false},
            {Moving,  {1540,-580,135}, {320,280,50},  {0,0,0},   0.32f, 0.02f, GimmickMoving, false, {0,180,0}, 1.40f, 0.f},
            {Ground,  {2200,-180,170}, {380,360,140}, {0,0,0},   0.32f, 0.02f, SkyIsland, false},
            {Ground,  {2780,0,230},    {460,460,140}, {0,0,0},   0.32f, 0.02f, SkyIsland, false},
            {SolidWall, {1500, 110, 900}, {240, 580, 1880}, {0,0,0}, 0.30f, 0.10f, RouteBlocker, false},
        },
        {}
    },
    {   // 29 (NEW W5 — Trial of the Skies: 6-Hop Semi-Final!)
        4, TEXT("천공의 시련"), TEXT("붕괴 · 이동 · 빙판 · 강화유리가 쉴 틈 없이 이어지는 6단 시련!"),
        {3900,0,599}, {200,300,238}, {4170,0,696}, {320,600,432}, 0, -605., FVector::ZeroVector,
        {{{310,0,435}}, {{930,-100,505}}, {{1550,-40,565}}, {{2080,120,380}}, {{2410,-20,625}}, {{3000,0,715}}, {{3600,80,795}}},
        {
            {Ground,    {10,0,-25},     {420,440,50},  {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Crumble,   {620,0,55},     {260,260,50},  {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.15,480,0}},
            {Moving,    {1240,-200,135},{320,280,50},  {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,200,0}, 1.40f, 0.f},
            {Ice,       {1860,120,175}, {520,340,50},  {0,0,0}, 0.05f, 0.02f, ForestIce, false},
            {Grip,      {2080,120,177}, {80,340,50},   {0,0,0}, 0.55f, 0.02f, None, false},
            {Crumble,   {2700,-100,275},{260,260,50},  {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.15,480,0}},
            {Ground,    {3300,100,330}, {360,340,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Breakable, {3600,80,640},  {40,340,420},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {3900,0,410},   {460,460,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
        },
        {}
    },
    {   // 30 (NEW W5 — GRAND FINALE: 45.6m 6-7 Hop All-Gimmick Sky Express!)
        4, TEXT("하이웨이 투 헤븐"), TEXT("모든 기술을 총동원해 구름 끝 종점까지 최후의 배달을 완수하세요!"),
        {4560,0,839}, {200,300,238}, {4830,0,936}, {320,620,432}, 0, -605., FVector::ZeroVector,
        {{{310,-50,435}}, {{930,0,525}}, {{1460,100,295}}, {{1800,-20,575}}, {{2400,0,645}}, {{2960,70,750}}, {{3620,0,1040}}, {{4160,0,900}}},
        {
            {Ground,    {10,0,-25},     {420,440,50},  {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Ground,    {620,-100,30},  {280,280,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Ice,       {1240,100,115}, {520,340,50},  {0,0,0}, 0.05f, 0.02f, DesertSalt, false},
            {Grip,      {1460,100,117}, {80,340,50},   {0,0,0}, 0.55f, 0.02f, None, false},
            {Moving,    {2100,-140,195},{320,280,50},  {0,0,0}, 0.32f, 0.02f, GimmickMoving, false, {0,200,0}, 1.45f, 0.f},
            {Crumble,   {2700,140,295}, {260,260,50},  {0,0,0}, 0.32f, 0.02f, GimmickCrumble, false, {1.15,480,0}},
            {LaunchPad, {3220,0,378},   {260,260,44},  {0,0,0}, 0.32f, 0.02f, GimmickLaunchPad, false, {305,0,820}},
            {WindZone,  {3620,0,820},   {300,300,660}, {0,0,0}, 0.0f,  0.0f,  GimmickWind, false, {90,0,420}},
            {Ground,    {3960,0,570},   {400,400,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
            {Breakable, {4260,0,880},   {40,340,420},  {0,0,0}, 0.20f, 0.10f, GimmickBreakGlass, false, {240,0,0}},
            {Ground,    {4560,0,650},   {480,480,140}, {0,0,0}, 0.32f, 0.02f, SkyIsland, false},
        },
        {}
    },
};

inline constexpr int32 Count() { return UE_ARRAY_COUNT(Layouts); }
inline constexpr int32 WorldCount() { return UE_ARRAY_COUNT(Worlds); }
inline const FStage& Get(int32 StageNumber)
{
    return Layouts[FMath::Clamp(StageNumber - 1, 0, Count() - 1)];
}
inline const FWorldInfo& World(int32 WorldIndex)
{
    return Worlds[FMath::Clamp(WorldIndex, 0, WorldCount() - 1)];
}
inline void WorldStageRange(int32 WorldIndex, int32& OutFirstStage, int32& OutCount)
{
    OutFirstStage = 1;
    OutCount = 0;
    for(int32 I = 0; I < Count(); ++I)
    {
        if(Layouts[I].World == WorldIndex)
        {
            if(OutCount == 0) OutFirstStage = I + 1;
            ++OutCount;
        }
    }
}
}
