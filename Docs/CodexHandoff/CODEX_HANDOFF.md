# Spring Drop (CoilCourier) — Codex 개발 핸드오프 마스터 지시서

> **대상 프로젝트**: `C:\Users\minky\Desktop\GameJamCT2\SpringDrop.uproject` (Unreal Engine 5.8.0, C++ 런타임 플러그인 `Plugins/CoilCourier/Source/CoilCourier/`)
> **추천 실행 모델**: OpenAI Codex (`gpt-6.3-astra`, reasoning effort `xhigh`)
> **작성일**: 2026-12-25

---

## 0. 절대 준수 지침 (Non-Negotiable Directives)

Codex는 아래 원칙을 **단 하나의 예외도 없이** 준수해야 합니다.

1. **미니멀 UI/HUD 원칙 (Item 8 — 최우선 지침)**
   - **과도한 편의 UI/HUD를 절대 추가하지 말 것.** 이 게임은 미니멀해야 재미있습니다.
   - **금지 항목 (절대 추가 금지)**:
     - 점프 충전 게이지/바 (`Charge` 수치·막대)
     - 한 발 접지 경고 텍스트
     - 착지 직하방 그림자 링 / 착지 예측 마커 / 점프 궤적 가이드라인
     - 첫 출발 컷신(`Departure.cpp`) 사운드 효과 및 집중선 (`Departure.cpp`는 절대 수정 금지)
     - 3초 위험 테두리 빨간 점멸 연출
     - 점프·착지 구형 이펙트 (`SpawnPuff` — Item 1에서 방금 의도적으로 제거 완료됨!)
   - **유지 항목 (건드리지 말 것)**: 인게임 공중제비 카운터(`FLIP xN +pts`)와 `Left Shift` 슬로우 모션 시안/인디고 비네팅만 유지.
2. **번역본 인게임 적용 보류 (Item 3)**
   - `Localization_Top5.md` / `Localization_Top5.csv`는 **텍스트 보관용**입니다. 현재 단계에서는 C++ 텍스트를 다국어로 교체하거나 `LOCTABLE` 시스템을 넣지 마세요. 게임 구조와 스테이지가 완성된 뒤 추후 적용합니다.
3. **하드코딩 금지 & 로우폴리 삼각형 예산 준수**
   - 스테이지 번호 분기(`if (Stage == ...)`) 하드코딩을 다시 도입하지 말고, `StageData.h` 데이터 선언 기반으로 유지하세요.
   - Blender 메시 수정/추가 시 기존 로우폴리 팩 수준(프롭·발판 100~700 tris, 원경 2,000 tris 이하)을 엄격히 지키세요.
4. **물리 튜닝 불변 기준**
   - `Config/DefaultEngine.ini` (`DefaultGravityZ=-540`) 및 `CourierTuning.h` (`FullLaunch=670`, `BurstSpeed=780`, `ChargeSeconds=0.60`)는 변경하지 말고 스테이지 좌표를 맞출 것.

---

## 1. 이미 완료된 작업 (Antigravity 처리 완료 — 중복 작업 금지)

- **Item 1 (점프·착지 이펙트 제거 완료)**:
  - `Plugins/CoilCourier/Source/CoilCourier/Courier.cpp`의 `Fire()`(점프) 및 `Tick()` 착지 판정(`!OldContact && Touch`)의 `SpawnPuff(...)` 호출 2건을 제거했고, Win64 Development Editor 빌드 및 자동 검증(`-CoilCheck`, `-CoilMenuCheck`)을 통과했습니다. *(착지 사운드 `Latch` 및 반발벽·폭발연기·붕괴먼지·유리파편 연출은 유지)*
- **Item 2 & 3 (Steam 상위 5개국 조사 & 5개 언어 번역본 완료)**:
  - [Localization_Top5.md](Localization_Top5.md) 및 [Localization_Top5.csv](Localization_Top5.csv) 작성 완료 *(인게임 미적용 보관)*.
- **Item 4 & 9 (30스테이지 맵 구조 재검토 & 정석 난이도 검토 완료)**:
  - [Stage_Rework_Blueprint.md](Stage_Rework_Blueprint.md) 및 `Diagrams/` 18장 도면 작성 완료.
- **Item 6 (맵 전환 디버깅 모드 전수 점검 완료)**: 아래 2절 참고.
- **Item 7 (자연물·배경 프롭 침범 전수 점검 완료)**: [Prop_Overlap_Audit.md](Prop_Overlap_Audit.md) 작성 완료.

---

## 2. 맵 전환 디버깅 모드 점검 결과 (Item 6)

플레이 테스트 시 맵을 자유롭게 넘나드는 기능의 **현재 동작 상태**와 **30스테이지 확장 후 드러난 한계**를 `Courier.cpp` 및 `CourierMenu.cpp` 기준으로 전수 점검했습니다.

### 2.1 현재 작동 중인 디버깅/테스트 단축키

| 키 / 기능 | 위치 | 현재 작동 여부 | 동작 내용 및 제약 조건 |
| :--- | :--- | :---: | :--- |
| **`Ctrl + Shift + F9`** | `CourierMenu.cpp:204` | **부분 작동 (제약 있음)** | **반드시 스테이지 선택 화면(`EScreen::Select`)에서만** 작동. `bPreviewAll` 토글로 전 30스테이지 + 5개 월드 탭(`Q`/`E`) + 4종 스킨 즉시 해금(세이브 미기록). **한계**: 최초 실행(첫 출발 컷신 완료 전)에는 `CanSelect()==false`라 스테이지 선택 화면에 진입할 수 없어 바로 켤 수 없음. |
| **숫자키 `1~9, 0`** | `Courier.cpp:88-96` | **⚠️ 1~10스테이지만 작동** | 인게임/선택 화면에서 `RequestStage(1..10)` 호출. **11~30스테이지는 숫자키로 직접 이동 불가!** |
| **`T` 키 (`ChangeRoute`)** | `Courier.cpp:527` | **⚠️ 출발 전에만 다음 +1** | `!bStarted` 상태에서 `Stage % 30 + 1`로 1칸 전진(해금 범위 또는 `bPreviewAll` 필요). **한계**: 주행 시작 후(`bStarted`)에는 작동 안 해 `R`로 리셋 후 눌러야 하며, **이전 스테이지(-1) 키가 없음.** |
| **`F6` 키 (`ToggleClock`)** | `Courier.cpp:532` | **정상 작동** | 인게임 제한시간 무한(`무제한` 모드) 토글. |
| **`V` 키 (`ChangeVista`)** | `Courier.cpp:534` | **정상 작동** | 배경 테마(W1~W5) 순환 전환. |
| **`H` 키 (`ToggleHUD`)** | `Courier.cpp:533` | **정상 작동** | HUD 전체 표시/숨김 토글. |
| **`Tab` 키 (`ViewMap`)** | `Courier.cpp:635` | **정상 작동** | 홀드 시 전체 코스 조감도(자동 바운딩 프레임) 확인. |

### 2.2 Codex에 권장하는 디버깅 모드 경량 보완 (UI 추가 없음, `#if !UE_BUILD_SHIPPING` 또는 프리뷰 전용)
게임 HUD에 불필요한 디버그 오버레이를 띄우지 않고, **테스터 키 입력 편의성만** 깔끔하게 보강하세요:
1. **`Ctrl+Shift+F9`를 타이틀/인게임 포함 전 화면에서 토글 가능**하게 확장 (타이틀에서도 바로 `bPreviewAll=true` 및 `Records->bSawDeparture` 임시 우회 허용하여 새 세이브에서도 즉시 30코스 테스트 가능).
2. **`bPreviewAll` 활성 시(또는 Non-Shipping 빌드) 인게임에서 언제든(`bStarted` 무관)** 아래 키로 1~30 전 스테이지 자유 이동 지원:
   - `[` / `]` (또는 `PageUp` / `PageDown`): 이전 / 다음 스테이지 즉시 이동 (`1 ↔ 30` 순환)
   - `Shift + 1~0`: `11~20` 스테이지, `Ctrl + 1~0`: `21~30` 스테이지 즉시 점프 (기존 `1~0`은 `1~10` 유지, `StageChecks.cpp`의 `Zero -> ST10` 테스트 100% 호환!)

---

## 3. Codex 작업 순서 (Priority Roadmap)

아래 순서대로 구현하고 각 단계 후 빌드·테스트를 통과시키세요.

### Phase 1 — 자연물·배경 프롭 침범 및 미관 결함 수정 ([Prop_Overlap_Audit.md](Prop_Overlap_Audit.md))
1. **CRITICAL C-1 (`SM_Vista_City`)**: 플레이 코리도(`X ∈ [-400, 2600], Y ∈ [-900, 1100]`) 내부의 나무·가로등을 외곽으로 이동시켜 ST01·03 도로 관통 및 **ST02 민트 현관 나무 관통** 완전 제거.
2. **CRITICAL C-2 (W4 `NeonCity`)**: `Worlds[3]`에서 낮용 `SM_Vista_City` 제거(전용 로우폴리 `SM_Vista_Neon` 제작 또는 `nullptr` + `BuildBackdrop(NeonCity)` 외곽 확장)하여 낮 건물×네온 빌딩 충돌 및 낮 나무·가로등 돌출 완전 제거.
3. **CRITICAL C-3 (ST05, 06 `TreeLamp`)**: 허공 부양+옥상 침범 `City_StreetProp_TreeLamp` 제거, ST01·03 가로수는 외곽 연석 바깥으로 조정.
4. **HIGH H-1 & H-2 (W5 `SkyClouds`)**: `SM_Vista_Sky` 원경 부유섬을 외곽(`dist ≥ 85m`, `+X` 코리도 회피)으로 재배치해 ST25~30 골 터미널 겹침 해소 + `BuildBackdrop(SkyClouds)`의 매끈한 구체(`Sphere`)를 로우폴리 구름으로 교체/하향.
5. **MEDIUM M-1 ~ M-5**: `WindFan` 스케일/위치 미세조정(ST16, 17, 20, 27, 30), `Supports()` 기둥 높이 동적 연결(ST05, 06, 15, 18), `SM_Gimmick_LaunchPad` 화살표 `+X` 정방향 수정, ST17 `DesertBumper` 35cm 남쪽 이동.

### Phase 2 — 12개 안티 사출 차단벽 구현 ([Stage_Rework_Blueprint.md](Stage_Rework_Blueprint.md) §4 & `Diagrams/Rework_ST*.png`)
- `StageData.h`에 검증된 12개 스테이지(`ST04, 06, 08, 10, 11, 12, 13, 17, 21, 22, 27, 28`)의 안티 사출 차단벽(`SolidWall`)을 추가하세요.
- **중요**: 차단벽이 단순 회색 박스로 보이지 않도록 월드별 비주얼(`CityWall`, `ForestWall`, `DesertMesa`, `NeonWall` 또는 경고 띠/간판 장식)을 살려 플레이어가 벽에 부딪혔을 때 유쾌하게 납득할 수 있게 만드세요.
- 기존 `StageChecks.cpp`의 중반 폭발 숏컷 검증 아크(특히 ST04 옥상 1→골, ST08 제동판 1→골, ST13 핀볼 뱅크샷)가 의도대로 유지되는지 반드시 확인하세요.

### Phase 3 — 정석 플레이 난이도 완화 ([Stage_Rework_Blueprint.md](Stage_Rework_Blueprint.md) §5 & `Diagrams/Normal_Difficulty_Heatmap.png`)
- **P0 필수**:
  - 전 붕괴 발판(`Crumble`) `Delay`를 `0.70~0.78s → 1.15~1.30s`로 상향 (충전 0.60s 대비 공정한 여유 확보).
  - `ST24, 26, 29`에 회중시계 `+1개(+2s)`, `ST30`에 회중시계 `+2개(+4s)` 추가.
  - `ST24, 29, 30`의 과도한 대각선 점프 간격/발판 크기 완화.
- **P1 권장**: `ST17, 20, 27, 28`의 94~98.5% 과밀 점프 구간 소폭 완화.

### Phase 4 — 디버깅 모드 30스테이지 대응 보완 (본 문서 §2.2)
- `Ctrl+Shift+F9` 전 화면 토글 + `[`/`]` 이전/다음 스테이지 즉시 이동 + `Shift/Ctrl + 1~0` 11~30번 점프 지원 (HUD UI 추가 없음).

---

## 4. 빌드 · 썸네일 재촬영 · 자동 검증 절차

수정 완료 후 반드시 아래 모든 검증을 **0 FAIL**로 통과해야 완료입니다.

1. **에디터 빌드**:
   ```cmd
   "%ProgramFiles%\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" SpringDropEditor Win64 Development "-Project=C:\Users\minky\Desktop\GameJamCT2\SpringDrop.uproject" -WaitMutex -NoHotReloadFromIDE
   ```
2. **물리·코스 자동 검증 (30 / 60 / 120 Hz)**:
   ```cmd
   "%ProgramFiles%\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\Users\minky\Desktop\GameJamCT2\SpringDrop.uproject" -game -nullrhi -nosound -unattended -nop4 -benchmark -fps=60 -CoilCheck -abslog="%TEMP%\coil_60.log"
   ```
   - `30`, `60`, `120` Hz 모두 `COIL END hz=XX failures=0` 확인 *(UE 5.8 내장 `ToolsetRegistry` `LogPython` 에러 1줄은 엔진 자체 이슈이므로 `COIL` 라인 기준으로 판정)*.
   - **추가 권장**: `StageChecks.cpp`에 12개 안티 사출 스테이지의 시작점 사출이 실제로 벽에 막히는지 검증하는 회귀 테스트 케이스를 추가하세요.
3. **메뉴·디버그 프리뷰 자동 검증 (60 Hz)**:
   ```cmd
   "%ProgramFiles%\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\Users\minky\Desktop\GameJamCT2\SpringDrop.uproject" -game -nullrhi -nosound -unattended -nop4 -benchmark -fps=60 -CoilMenuCheck -abslog="%TEMP%\coil_menu.log"
   ```
   - `MENU TEST END failures=0` 확인.
4. **스테이지 썸네일 재캡처 & 육안 확인**:
   - 맵/배경/차단벽이 변경된 스테이지의 썸네일(`T_UI_StageThumb_01..30`)을 `-CoilOverview -CoilThumbCapture=...`로 재촬영·임포트하여 자연물 관통 0건과 차단벽 가독성을 육안 확인하세요.
