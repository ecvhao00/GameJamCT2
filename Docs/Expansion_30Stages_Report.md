# Amazing Vending Machine Delivery Action — 30스테이지 확장 & 리팩토링 완료 보고서

> **프로젝트**: `SpringDrop.uproject` (Unreal Engine 5.8 · `CoilCourier` C++ 플러그인)  
> **목표**: 예상 플레이타임 최소 2시간(120분+) 달성을 위한 5월드·30스테이지 캠페인 확장, 하드코딩 전면 제거, 신규 기믹·로우폴리 에셋·오디오·마스터리·맵시 구현 및 30/60/120 Hz 자동 검증 완료  
> **검증 결과**: **총 1,408 / 1,408 자동 검사 통과 (0 FAIL)**

---

## 1. 아키텍처 리팩토링 (하드코딩 전면 제거)

| 제거된 하드코딩 | 기존 코드 | 개선된 데이터 주도 구조 |
| :--- | :--- | :--- |
| 스테이지 수 `10` 고정 | `static_assert(Layouts==10)`, `Stage%10+1`, `Clamp(0,10)`, `Stage==10` | `Stages::Count()`, `Stages::WorldCount()`, `Stages::WorldStageRange()` (`StageData.h`) |
| 스테이지 번호별 메시·배경 분기 | `Stages.cpp` 내 `if(Number<=3)`, `if(Number==4)`, `if(Number<=7)`, `Gate(Number)` | `FPart.Visual` (`EVisual`), `FPart.bSupport`, `FStage.Props` (`FProp[]`), `FWorldInfo.Backdrop` (`Stages.cpp`) |
| 원경 테마 3종 하드코딩 | `Vista==0 ? ... : Vista==1 ? ...`, `Stage<=3 ? -185 : -605` | `Stages::Worlds[5]` 테이블 + `FStage.VistaZ` (`Street.cpp`) |
| 회중시계 각도·지도 각도 분기 | `(Stage==8 && Center.Y==-280)`, `Stage==2 ? ... : ...` | `FRing{Pos, Yaw}`, `FStage.OverviewDir` + `StageBounds()` 자동 프레이밍 (`Courier.cpp`) |
| 5×2 고정 10카드 메뉴 | `Open>5`, `Index>=5`, 10개 카드 고정 | 5개 월드 탭 + 월드별 3×2(6장) 동적 그리드 (`CourierMenuLayout.h`, `CourierMenu.cpp`) |

---

## 2. 5개 월드 · 30개 스테이지 캠페인 & 신규 기믹 5종

기존 10개 코스의 좌표·물리·검증 루트는 100% 보존하면서 5월드 × 6스테이지 = **총 30개 스테이지**로 확장했습니다.

| 월드 | 스테이지 | 테마 / BGM | 포함 코스 요약 | 도입·핵심 기믹 |
| :--- | :---: | :--- | :--- | :--- |
| **W1 도시 낮** | `01 ~ 06` | 도시 낮 / `BGM_City` | 기존 `01~04` 보존 + 신규 `05` 옥상 점프패드 릴레이 · `06` 도심 특급 익스프레스 | **`LaunchPad` (점프패드)** 도입 |
| **W2 숲과 호수** | `07 ~ 12` | 숲과 호수 / `BGM_Forest` | 기존 `05~07` 보존(`07~09`) + 신규 `10` 흔들리는 호수 뗏목 · `11` 부서지는 낡은 잔교 · `12` 알프스 호수 대횡단 | **`Moving` (이동 발판)** · **`Crumble` (붕괴 발판)** 도입 |
| **W3 사막 석양** | `13 ~ 18` | 사막 석양 / `BGM_Desert` | 기존 `08~10` 보존(`13~15`) + 신규 `16` 열기류 협곡 글라이더 · `17` 모래폭풍 핀볼 캐니언 · `18` 황혼의 사막 대횡단 | **`WindZone` (상승 기류)** 도입 |
| **W4 네온 밤도시** | `19 ~ 24` | 네온 밤도시 / `BGM_Neon` | `19` 네온 유리벽 돌파 · `20` 심야 빌딩풍 옥상 · `21` 네온 당구 아케이드 · `22` 야간 물류 셔틀 라인 · `23` 마천루 더블 슬롯 · `24` 미드나잇 네온 피날레 | **`Breakable` (강화유리 벽)** 도입 + 야간 네온 테마 |
| **W5 구름 공장** | `25 ~ 30` | 구름 공장 / `BGM_Sky` | `25` 구름 위 스프링 타워 · `26` 하늘 뗏목 아크로바틱 · `27` 구름 바늘구멍 릴레이 · `28` 하늘 핀볼 슬라이드 · `29` 천공의 시련 · `30` 궁극의 특급 배달 · 스카이 익스프레스 (`45.6 m`) | **전 기믹 총집합** 5~7연속 고공 마라톤 |

### 신규 기믹 5종 구현 사양 (`Stages.cpp`)
1. **`LaunchPad`**: 발 또는 본체 접촉 시 지정 속도 벡터로 즉시 자동 사출(일반/폭발 모두 작동, 0.28s 쿨다운, `PadBounce` SFX + 카메라 펀치 + 민트 버스트).
2. **`Moving`**: `BaseCenter + Amp * Sin((Now - StartedAt) * Rate + Phase)` 결정론적 이동 + 탑승 중인 자판기 `Body` 동반 오프셋 이동(30/60/120 Hz 동일 궤적).
3. **`Crumble`**: 착지 감지 즉시 `CrumbleWarn` 재생 및 XY 진동 경고 → `Delay(0.70~0.78s)` 경과 시 `NoCollision` 전환 및 낙하(`CrumbleDrop`), `R` 재시작 시 원상 복구.
4. **`WindZone`**: 구역 내 지속 가속력(`AddImpulse(Accel * Dt)`) 적용(일반 비행·폭발 후 5초 비행 모두 적용) + 상승하는 시안/민트 기류 스트릭 연출.
5. **`Breakable`**: 저속 접근은 차단하고, 일정 속력(`MinSpeed = 240 cm/s`) 이상 또는 폭발 본체(`bBlown`)가 접근할 때 충돌 직전 선행 파쇄(`95%` 운동량 보존 + 저폴리 유리 파편 8조각 비산 + `GlassBreak` SFX + 카메라 펀치), `R` 재시작 시 복구.

---

## 3. 신규 로우폴리 에셋 · 오디오 · 썸네일

### Blender 5.3 신규 로우폴리 메시 9종 (총 4,520 tris)
기존 `SpringDrop_AssetKit_Master.blend` 규격(`1m = 100cm`, `-X` 정면, 기존 `MI_LP_*` 머티리얼 슬롯 100% 매칭)을 준수해 제작·임포트했습니다.

| 에셋명 | UE 경로 | 삼각형 수 | 머티리얼 슬롯 | 용도 |
| :--- | :--- | ---: | :---: | :--- |
| `SM_Gimmick_LaunchPad` | `/CoilCourier/Stages/Meshes/` | 320 tris | 6 | 점프패드 (`LaunchPad`) |
| `SM_Gimmick_MovingDeck` | `/CoilCourier/Stages/Meshes/` | 308 tris | 7 | 호버 이동 발판 (`Moving`) |
| `SM_Gimmick_CrumblePad` | `/CoilCourier/Stages/Meshes/` | 144 tris | 5 | 균열 붕괴 발판 (`Crumble`) |
| `SM_Gimmick_WindFan` | `/CoilCourier/Stages/Meshes/` | 276 tris | 6 | 상승 기류 터빈 팬 (`WindZone`) |
| `SM_Gimmick_BreakGlass` | `/CoilCourier/Stages/Meshes/` | 204 tris | 5 | 균열 강화유리 벽 (`Breakable`) |
| `SM_Sky_CloudIsland` | `/CoilCourier/Stages/Meshes/` | 196 tris | 5 | W5 구름 공장 부유 발판 |
| `SM_Goal_NeonTower` | `/CoilCourier/Stages/Meshes/` | 544 tris | 12 | W4 네온 밤도시 배달처 건물 |
| `SM_Goal_SkyTerminal` | `/CoilCourier/Stages/Meshes/` | 672 tris | 10 | W5 구름 공장 종점 터미널 |
| `SM_Vista_Sky` | `/CoilCourier/Vistas/Meshes/` | 1,856 tris | 12 | W5 원경 구름·부유섬·열기구 디오라마 |
| **합계** | **9종** | **4,520 tris** | — | **기존 21종과 로우폴리 톤 일치** |

### 신규 오디오 6종 (`/CoilCourier/Audio/`, 44.1 kHz 16-bit PCM, `seam = 0.00000`)
- **BGM 2종 (`bLooping = True`)**: `BGM_Neon` (134 BPM, 14.33s 스테레오), `BGM_Sky` (138 BPM, 13.91s 스테레오)
- **SFX 4종 (`bLooping = False`)**: `PadBounce` (0.36s), `GlassBreak` (0.44s), `CrumbleWarn` (0.26s), `CrumbleDrop` (0.34s)

### 30스테이지 썸네일
- `T_UI_StageThumb_01` ~ `T_UI_StageThumb_30` 전량 오프스크린 조감도 캡처(`640×360`) 후 `/CoilCourier/UI/Textures/` 임포트 완료.

---

## 4. 게임적 맵시 & 피드백 반영 체크리스트

| 항목 | 적용 여부 | 세부 내용 |
| :--- | :---: | :--- |
| **공중제비 카운터 HUD** | **적용** | `Flips > 0`일 때만 좌상단에 `FLIP xN +점수` 팝아트 배지 탄성 팝업 표시 (`CourierHUD.cpp`) |
| **충전 게이지 / 한 발 경고** | **미적용** | 요청에 따라 제외 |
| **착지 직하방 그림자 링** | **미적용** | 요청에 따라 제외 |
| **첫 출발 컷신 사운드·집중선** | **미적용** | `Departure.cpp` 일절 미수정 |
| **슬로우 모션 비네팅** | **적용 (3초 위험 제외)** | `Left Shift` 유지 시 시안/인디고 다중 테두리 비네팅 + 코너 브래킷 부드럽게 페이드 |
| **상황별 킹받는 팁 30종** | **적용** | `Docs/SpringDrop_Tips.txt` 정식 반영 + 추락/넘어짐/폭발 실패/`R`키 3연타 맞춤 출력 |
| **물리 타격감(Juice)** | **적용** | 도탄·점프패드·유리파쇄·폭발 카메라 셰이크, 발사/착지/파쇄 저폴리 이펙트, 폭발 후 본체 연기 트레일 |
| **이중 배달 배지 & 마스터리** | **적용** | 스테이지별 `일반 OK` / `폭발 OK` 배지 저장(기존 세이브 자동 마이그레이션), 자판기 스킨 4종, BGM/SFX 음량 설정, 결과창 `NEW RECORD!`·배지 스탬프·30코스 완주 통계 리포트·`ESC` 코스 선택 복귀 |

---

## 5. 자동 검증 결과 요약

| 검증 스위트 | 실행 조건 | 항목 수 | 결과 | 비고 |
| :--- | :--- | ---: | :---: | :--- |
| **30 Hz 물리·30코스·5기믹·61루트** | `-benchmark -fps=30 -CoilCheck` | 452 | **0 FAIL** | `x=727.84 cm`, `flight=2.167 s` |
| **60 Hz 물리·30코스·5기믹·61루트** | `-benchmark -fps=60 -CoilCheck` | 452 | **0 FAIL** | `x=720.72 cm`, `flight=2.150 s` |
| **120 Hz 물리·30코스·5기믹·61루트** | `-benchmark -fps=120 -CoilCheck` | 452 | **0 FAIL** | `x=720.60 cm`, `flight=2.150 s` |
| **60 Hz 메뉴·5월드·배지·스킨·저장** | `-benchmark -fps=60 -CoilMenuCheck` | 52 | **0 FAIL** | 임시 슬롯 검증 후 삭제 |
| **총계** | **4종 스위트 전체** | **1,408** | **0 FAIL** | **100% 통과** |

> 참고: `Check.cmd` 일괄 실행 시 UE 5.8 내장 실험 플러그인(`ToolsetRegistry/Content/Python/init_unreal.py`)이 `-game` 기동 시 `LogPython: Error`를 출력해 `findstr ": Error:"`에 걸리는 현상이 있으나, 게임 코드와는 무관하며 4종 테스트 로그 모두 `failures=0` 및 게임 측 에러 0건을 확인했습니다.

---

## 6. 변경 및 추가된 파일 목록

- **수정된 C++ 소스 (13개)**: `StageData.h`, `Courier.h`, `Street.h`, `CourierMenuLayout.h`, `Courier.cpp`, `Stages.cpp`, `Street.cpp`, `Delivery.cpp`, `CourierHUD.cpp`, `CourierMenu.cpp`, `CourierMenuHUD.cpp`, `StageChecks.cpp`, `CourierMenuChecks.cpp`
- **추가된 문서/데이터**: `Docs/SpringDrop_Tips.txt`, `Docs/Expansion_30Stages_Report.md`
- **추가·갱신된 UE 에셋**: 신규 메시 9종(`/CoilCourier/Stages/Meshes/`, `/CoilCourier/Vistas/Meshes/`), 신규 오디오 6종(`/CoilCourier/Audio/`), 스테이지 썸네일 30종(`/CoilCourier/UI/Textures/T_UI_StageThumb_01..30`)
