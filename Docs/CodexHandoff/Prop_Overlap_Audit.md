# 자연물 · 배경 프롭 · 구조물 침범 및 관통 전수 검사 리포트 (Item 7)

> **검사 범위**: 전 30개 스테이지 (`StageData.h`, `Stages.cpp`, `Street.cpp`, `SpringDrop_Asset_Manifest.json`, `build_expansion_assets.py`)
> **검사 방법**:
> 1. 3D 바운딩 박스(AABB) 수학적 교차 검사 (Y축 미러링 `Scale * (1, -1, 1)` 및 이동 발판 스윕 구간 포함)
> 2. 실제 언리얼 엔진 5.8 렌더링 오프스크린 조감도 30장(`T_UI_StageThumb_01..30.png`) 전수 육안 검증
>
> **현재 상태**: 조사·문서화 완료 (게임 구조 미변경 상태 — Codex 구현 시 일괄 수정 대상)

---

## 1. 심각도별 요약 대시보드

| 심각도 | 건수 | 핵심 원인 | 영향 스테이지 |
| :--- | :---: | :--- | :--- |
| **CRITICAL (즉시 수정)** | 3종 | `SM_Vista_City` 가로등·나무가 도로/현관/네온 바닥 관통 + `TreeLamp` 옥상 엣지 침범 | ST01, 02, 03, 05, 06, **19~24 전체** |
| **HIGH (우선 수정)** | 2종 | `SM_Vista_Sky` 원경 초록 부유섬이 W5 골 터미널 하단과 겹침 + 구형(`Sphere`) 구름 미관 이질감 | **ST25~30 (특히 ST30)** |
| **MEDIUM (정비 권고)** | 4종 | `WindFan` 인접 발판 스침, `Supports()` 공중 갭, `LaunchPad` 화살표 역방향, `DesertBumper` 겹침 | ST05, 06, 15, 16, 17, 18, 20, 27, 30 |
| **LOW (참고)** | 2종 | `SM_Forest_CliffBluff` 코너 내장 소나무(+133cm), ST23 네온 월드 내 사막 바늘구멍 재사용 | ST09, ST23 |

---

## 2. CRITICAL 이슈 상세 (육안 + 좌표 교차 확인 완료)

### C-1. `SM_Vista_City` 내장 나무·가로등이 World 1 메인 도로 및 현관 침범 (ST01, 02, 03, 05, 06)
`Street.cpp::ApplyVista()`에서 `SM_Vista_City`를 `(0, 0, VistaZ)`에 배치할 때, 원경 메시 중앙부(`X = 0..1200, Y = -600..+900`)에 포함된 가로등 기둥과 초록 나무들이 플레이 가능한 도로·현관과 직접 겹칩니다.

| 스테이지 | 육안 확인된 침범 현상 (`T_UI_StageThumb_XX.png`) | 미관·플레이 영향 |
| :--- | :--- | :--- |
| **ST01** | 하단 도로 차선/연석 내부(`X≈300~500, Y≈+350`)로 `SM_Vista_City` 가로등이 도로 바닥을 뚫고 돌출됨 | 아스팔트 한가운데 가로등이 박혀 미관 저해 |
| **ST02** | **민트색 배달 현관 좌측 코너(`X≈620, Y≈660`)를 `SM_Vista_City` 초록 나무가 직접 관통**하여 현관 매트 위로 솟아오름. 코너 블록 외벽에서도 가로등 돌출 | 골인 지점 시인성 및 완성도 심각하게 저해 |
| **ST03** | **아스팔트 주행 도로 내부로 가로등 2개**가 직접 관통(출발지 우측 + 좌측 회중시계 아래). 좌측 담장(`Y=-610`)과 우편함 벽 우측(`Y=+450`)을 초록 나무가 관통 | 주행 동선 한복판에 비충돌 가로등 돌출 |
| **ST05, 06** | `VistaZ = -605`로 낮춰져 나무는 아래에 있으나, `SM_Vista_City` 가로등 상단이 출발 옥상·점프패드·옥상 2 모서리에 바짝 붙어 뚫고 올라옴 | 옥상 공중 코스 가장자리에 뜬금없는 가로등 머리 노출 |

**Codex 수정 방안**:
- **근본 해결 (권장)**: `SM_Vista_City`를 Blender(`SpringDrop_AssetKit_Master.blend` 또는 UE StaticMesh 원본)에서 열어 플레이 코리도(`X ∈ [-400, 2600], Y ∈ [-900, 1100]`) 내부의 나무·가로등을 외곽(`|Y| > 1100` 또는 `X < -500`)으로 밀어내어 재임포트.
- **신속 코드 우회안**: W1 지상 스테이지(ST01~03)에서 `VistaMesh`의 `RelativeLocation`을 `FVector(0, 0, VistaZ)` 대신 오프셋 조정하거나, `VistaZ`를 `-320` 이하로 내려 가로등/나무가 도로면 위로 못 뚫게 처리(단, 잔디 지반도 같이 내려가므로 원경 메시 정리가 가장 깔끔함).

---

### C-2. World 4 네온 밤도시: `SM_Vista_City` × `BuildBackdrop(NeonCity)` 대규모 충돌 (ST19~24 전체)
`StageData.h`의 `Worlds[3]`(네온 밤도시)가 `VistaMeshPath`로 낮 도시용 `SM_Vista_City`를 그대로 재사용하면서, 동시에 `Stages.cpp::BuildBackdrop(EBackdrop::NeonCity)`가 `Y = ±1450..±1760`에 네온 마천루를 추가 생성하고 있습니다.

- **발견된 현상 (ST19~24 썸네일 6장 모두 동일)**:
  1. `SM_Vista_City`의 낮용 밝은 점토 주택들과 `BuildBackdrop(NeonCity)`의 어두운 네온 빌딩들이 **서로 겹쳐 관통(Z-fighting 및 건물 합체)**하고 있음.
  2. `SM_Vista_City`의 **밝은 연두색 낮 나무들과 흰색 가로등 머리**가 네온 밤도시의 어두운 남색 바닥(`Z=-540`)을 뚫고 메인 플랫폼(특히 ST19 유리벽 뒤, ST20 점프패드 옆, ST22 붕괴 발판 뒤, ST24 이동 덱 옆) 바로 옆에 돋아나 있음.

**Codex 수정 방안**:
- `Worlds[3].VistaMeshPath`를 **전용 밤도시 원경(`SM_Vista_Neon`, 1,500 tris 이하 로우폴리)**으로 분리 제작해 교체하거나, 당장 메시 제작 전이라면 `Worlds[3].VistaMeshPath = nullptr`로 두고 `BuildBackdrop(NeonCity)`의 네온 마천루 링(외곽 2열, `|Y| ≥ 1350`)만 확장 배치해도 깔끔한 네온 밤도시가 완성됨.

---

### C-3. `StageData.h` 명시적 `City_StreetProp_TreeLamp`가 옥상 발판 침범 및 공중 부양 (ST05, 06)
`Stages.cpp::Model()`은 Y축을 미러링(`Scale * (1, -1, 1)`)하므로, `SM_City_StreetProp_TreeLamp`(로컬 Y `[-180.2, +103.0]`)의 월드 Y 범위는 `Pos.Y + [-103.0*S, +180.2*S]`가 됩니다.

| 스테이지 | 현재 `StageData.h` 배치 | 실제 월드 AABB (Y 미러링 반영) | 침범 대상 및 겹침량 |
| :--- | :--- | :--- | :--- |
| **ST05** | `{150, -280, 0}`, Scale `0.75` | `X=[86, 215], Y=[-357.3, -144.9], Z=[0, 267.8]` | **Part[0] 시작 옥상(`Y=[-220, +220]`)을 Y축 75.1cm 침범!** 나머지 절반은 옥상 밖 허공에 공중 부양 |
| **ST06** | `{580, -340, 140}`, Scale `0.70` | `X=[520, 641], Y=[-412.1, -213.9], Z=[140, 390]` | **Part[1] 옥상 1(`Y=[-310, +70]`)을 Y축 96.1cm 침범!** 받침대가 허공에 매달림 |
| **ST01** | `{145, -396, 0}` & `{544, 370, 0}` | 도로 전체 폭 `Y=[-450, +450]`의 인도 구역 내부 | 인도(Sidewalk) 위 장식이나, Y 미러링으로 나무 캐노피가 도로 안쪽(`Y=-255`, `Y=+292`)까지 158~195cm 들어옴 |
| **ST03** | `{1080, 358, 0}`, Scale `1.0` | `Y=[255, 538]` | 넓은 도로(`Y=[-750, +550]`) 현관 우측에 서 있으며 `SM_Vista_City` 가로등과 바로 겹침 |

**Codex 수정 방안**:
- **ST05, ST06**: 공중 옥상(`CityRooftop`) 옆에 허공 부양+침범하는 `City_StreetProp_TreeLamp` 항목을 **제거**하거나, 옥상 안쪽 코너에 작은 화분/안테나로 교체.
- **ST01, ST03**: `TreeLamp`의 `Pos.Y`를 외곽 연석 바깥(`ST01: Y=-440 / +430`, `ST03: Y=+460`)으로 45~70cm 이동해 주행 차선 및 현관 침범 완전 제거.

---

## 3. HIGH 이슈 상세 (World 5 구름 공장)

### H-1. `SM_Vista_Sky`의 초록 부유섬·미니 하우스가 골 터미널과 시각적 겹침 (ST25~30, 특히 ST30)
`build_expansion_assets.py::build_vista_sky()`에서 원경 부유섬을 `dist = 58m (5,800 cm), ang = 0.18 rad`에 배치하여, X=+4560~+4830까지 뻗는 **ST30(`스카이 익스프레스`)의 골 플랫폼 및 `SM_Goal_SkyTerminal` 바로 아래/뒤를 초록 팔각 섬과 빨간 지붕 미니 하우스가 관통·겹침**합니다. ST25~29에서도 조감도 기준 골 터미널 실루엣 뒤에 딱 붙어 시인성을 분산시킵니다.

**Codex 수정 방안**:
- `build_expansion_assets.py::build_vista_sky()`에서 부유섬 및 구름 링의 최소 반경을 `dist = 58m → 85m~130m`로 외곽 확장하고, 플레이 코리도 정면 방향(`ang ∈ [-0.35, +0.35] rad`, `+X` 진행 방향)에는 섬을 배치하지 않도록 수정 후 `SM_Vista_Sky.fbx` 재익스포트·재임포트.

### H-2. `BuildBackdrop(SkyClouds)`의 매끈한 타원형 구체(`BasicShapes/Sphere`) 이질감 (ST25~30)
`Stages.cpp` lines 95–106에서 하부 구름 바닥을 `/Engine/BasicShapes/Sphere` (`{520, 420, 120}`)로 배치하여, 주변의 각진 로우폴리 구름(`SM_Vista_Sky`, `SM_Sky_CloudIsland`) 옆에 매끈한 **달걀 모양 구체**들이 떠 있어 테마 통일감을 해칩니다(ST28에서는 첫 번째 핀볼 범퍼 바로 옆에 위치).

**Codex 수정 방안**:
- `BuildBackdrop(SkyClouds)`의 `BasicShapes/Sphere` 대신 `SM_Sky_CloudIsland` 하부 구름과 동일한 각진 로우폴리 구름 메시(`SM_Sky_CloudPuff`, 60~100 tris)를 쓰거나, 반경을 `|Y| ≥ 1450`, `Z ≤ -480`으로 더 내려 배경감만 유지.

---

## 4. MEDIUM / LOW 이슈 상세 (구조물 정렬·기믹 간섭)

| ID | 심각도 | 스테이지 | 발견 내용 (좌표 검증 + 육안 확인) | Codex 수정 방안 |
| :---: | :---: | :---: | :--- | :--- |
| **M-1** | MEDIUM | **ST16, 17, 20, 27, 30** | `WindZone`의 `SM_Gimmick_WindFan`(폭 220~264cm)이 인접 메인 플랫폼 측면을 10~70cm 스치거나 관통함 (ST16: P1 20cm/P3 60cm, ST17: P5 40cm/Goal 70cm, ST20: P2/P4 각 40cm, ST27: P3 20cm, ST30: P8 10cm) | `Stages.cpp::DressPart(GimmickWind)`에서 팬 메시 스케일을 `FMath::Min(0.85, D.X/260.)`로 소폭 축소하고, 팬 배치 높이를 `Bottom`이 아닌 플랫폼 하단보다 30cm 낮추거나(또는 공중 갭 중앙에 정렬) ST17 팬 위치를 `{1560, -340, 360} → {1580, -380, 340}`으로 40cm 이동 |
| **M-2** | MEDIUM | **ST05, 06** | `CityOpen` 지지 기둥(`Supports()`)이 `Z = -2cm`에서 끝나는데, `LaunchPad` 하단은 ST05 `Z=+56cm`, ST06 `Z=+216cm`에 있어 **지지 기둥과 점프패드 사이에 58~218cm 빈틈(공중 부양)** 발생 | `Stages.cpp::Supports(CityOpen)`의 기둥 상단을 고정 `-2cm` 대신 `Top.Z - D.Z` (`Part` 하단)까지 동적으로 늘리도록 수정 (`H = Bottom.Z + 636`) |
| **M-3** | MEDIUM | **ST15, 18** | `DesertCanyon` 지지 메사(`Supports()`) 상단이 `Z=-92cm`인데 `DesertSalt` 하단이 `Z=0cm`(ST15) / `-10cm`(ST18)에 있어 **82~92cm 공중 갭** 발생 | `Stages.cpp::Supports(DesertCanyon)`에서 `ScaleZ = (Bottom.Z + 547.) / 140.`로 동적 계산해 바닥까지 빈틈없이 연결 |
| **M-4** | MEDIUM | **ST05, 06, 20, 24, 25, 30** | `SM_Gimmick_LaunchPad` 상판 화살표(`<<`)가 `Stages.cpp::Model()`의 Y 미러링 및 X 배치로 인해 **진행 방향(`+X`)이 아닌 뒤쪽(`-X`)을 가리킴** | `build_expansion_assets.py::build_launch_pad()`에서 화살표 셰브론 각도 부호 반전(`+35/-35` 스왑) 또는 `Stages.cpp`에서 `LaunchPad` 메시 Yaw +180° 회전 |
| **M-5** | MEDIUM | **ST17** | `Part[6] Rebound(DesertBumper)` (`{1210, -770, 220}`, Yaw `-35°`) 끝단이 `Part[5] Ground(DesertMesa)` 남서쪽 코너와 `X=322, Y=115, Z=40cm` 겹침 | `DesertBumper` 중심을 `{1210, -805, 220}`으로 남쪽 35cm 이동해 메사 외곽에 깔끔하게 밀착 |
| **L-1** | LOW | **ST09** | `SM_Forest_CliffBluff` 메시 자체에 코너 소나무(+133cm)가 내장되어 있어 착지 플랫폼 우측 끝을 소폭 침범(비충돌이라 물리 방해는 없으나 시야에 겹침) | 착지 중심부는 여유로우므로 유지 가능. 미관상 거슬리면 `SM_Forest_CliffBluff` 코너 소나무를 메사 측면 아래로 40cm 내림 |
| **L-2** | LOW | **ST23** | 네온 밤도시(W4) 스테이지에 사막 테라코타 색상의 `Desert_NeedleGate`를 그대로 재사용해 색감 이질감 존재 | `City_MailSlotWall` 기반 네온 리컬러(또는 기존 `LP_Ink_Dark + LP_Gold_Trim + LP_Rebound_Coral` 로우폴리 네온 게이트)로 교체 권장 |

---

## 5. 정상 확인 (클린 판정) 구간

- **World 2 (`ST07~12` 숲과 호수)**: `BuildBackdrop(ForestLake)`의 외곽 돌섬·소나무(`|Y| ≥ 1280`)와 `SM_Vista_Forest` 모두 플레이 가능한 목교·얼음·뗏목·붕괴 발판과 **충돌·침범 0건** 확인.
- **World 3 (`ST13, 14, 15, 18` 사막 석양 자연물)**: 배경 메사·선인장(`|Y| ≥ 1450`) 및 `SM_Vista_Desert`가 메인 플랫폼을 침범하는 사례 **0건** 확인(위 M-1, M-3, M-5 기믹/지지대 정렬 건만 정비하면 완벽).
- **이동 발판(`Moving`) 스윕 영역**: 전 30스테이지(`ST10, 12, 17, 22, 24, 26, 28, 29, 30`)에서 이동 발판의 최대 진폭(`BaseCenter ± Amp`)이 타 정적 발판이나 벽과 충돌하는 사례 **0건** 확인.
