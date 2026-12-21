# Spring Drop — 사운드 현황 보고서 & 보강 방안 (수정 보류)

> **현재 상태:** 요청에 따라 오디오 에셋과 사운드 재생 코드는 **일체 수정하지 않고** 현황 파악 및 제작 방안만 정리했습니다.

---

## 1. 현재 사운드 에셋 및 코드 현황

### 1.1 등록된 오디오 에셋 (총 8개, `/CoilCourier/Audio/`)

모든 사운드 에셋은 프로젝트 초기 프로토타입 커밋(`4a3ac55`) 때 들어온 소형 프로시저럴/단발 WAV(`USoundWave`, 7~47 KB) 8종이 전부이며, 이후 캠페인·비눗방울·슬로우 모션·팝아트 HUD가 추가되는 동안 오디오는 한 번도 확장되지 않았습니다.

| 에셋명 | 파일 크기 | 재생 코드 위치 | 트리거 상황 | 비고 |
| --- | ---: | --- | --- | --- |
| `Latch` | 7.1 KB | `Courier.cpp:337` | 발이 바닥에 착지할 때 | 짧은 단발음 |
| `Beep` | 8.6 KB | `Delivery.cpp:132` | 폭탄 타이머 3·2·1초 카운트다운 | 1초 간격 단발 비프 |
| `Launch` | 10.5 KB | `Courier.cpp:247` | Space를 놓아 스프링 발사 시 | 양발/한 발 구분 없음 |
| `Bonus` | 14.0 KB | `Delivery.cpp:119` | 비눗방울 회중시계(+2초) 획득 시 | 방울 팝(Pop) 소리 없음 |
| `Full` | 14.8 KB | `Courier.cpp:262` | 스프링 충전 100% 도달 순간 | 충전 중 올라가는 소리 없음 |
| `Chime` | 22.9 KB | `Delivery.cpp:81`<br>`Steering.cpp:108` | **일반 배달 성공** 및 **공중제비 1회 완성** | 두 이벤트가 **같은 소리 공용** |
| `Burst` | 42.7 KB | `Delivery.cpp:59` | 0초 목걸이 폭탄 대폭발 시 | 잔해 충돌음 없음 |
| `Delivered` | 47.4 KB | `Delivery.cpp:81` | 폭발 배달 성공 시 | — |

### 1.2 재생 구조 현황 (`Courier.cpp:146`)
```cpp
void ACourier::Sound(FName Name)
{
    if(auto* S=Sounds.FindRef(Name).Get()) UGameplayStatics::PlaySound2D(this,S,0.65f);
}
```
- **단일 2D 원샷 재생**(`Volume = 0.65f`, `Pitch = 1.0f` 고정)만 존재.
- **BGM(배경음악) 0곡**, **환경음(Ambient) 0개**, **UI/연출 효과음 0개**, **AudioComponent(루프/피치 제어) 0개**, **SoundMix / SoundClass / 볼륨 분리 없음**.
- 슬로우 모션(`Shift`, 0.25배속) 진입/유지 시 오디오 피치 다운·로우패스 필터·진입 효과음 없음.

---

## 2. 비어 있는 사운드 목록 (우선순위별)

### P0 — 게임플레이 & 방금 추가한 연출에 체감 영향이 가장 큰 항목
1. **BGM 4곡 (또는 2곡 + 테마별 변주)**
   - **타이틀 BGM (페이크용!)**: 일부러 발랄하고 달콤한 아이돌/카페풍 미소녀 배달 게임 느낌의 경쾌한 멜로디 → 게임 시작하자마자 반전 배가!
   - **인게임 BGM (3종 테마별 또는 공통 1곡 + 테마 변주)**:
     - 도시 낮: 신나는 팝-펑크 / 시부야케이 브라스 업템포 (130~140 BPM)
     - 숲·호수: 통통 튀는 마림바·어쿠스틱 피크닉 업템포
     - 사막 석양: 스파게티 웨스턴 + 펑키 일렉기타 질주감
   - **결과창 루프 BGM**: 짧고 신나는 빅토리 팡파르 → 경쾌한 정산 루프
2. **결과창 연출 전용 SFX (방금 구현한 시퀀스에 1:1 매칭!)**
   - `UI_SuccessFanfare`: `Delivery Success!!` 스플래시 팡파르
   - `UI_ToneSlide` + `UI_ToneBounce`: 톤 배경 `슈우욱—` + 왼쪽 벽 `퉁!` 바운스
   - `UI_TypeTick`: 배점 항목 타이핑 `타닥·타닥·타닥` (짧은 타자기/팝 틱, 피치 랜덤 ±6%)
   - `UI_TotalWhoosh` + **`UI_TotalSlam` ("딱지치기!")**: 총점 거대 확대 `슈웅` + 바닥에 `짜악!! / 쾅!!` 내려찍는 임팩트음
   - `UI_IllustSwoosh`: 일러스트 우→좌 `슉~!` 스우시 + 경쾌한 차임
   - `UI_ButtonPop`: `다시하기` / `다음 스테이지` 카드 팝인
3. **리셋 와이프 & 실패 SFX**
   - `UI_WipeIn` / `UI_WipeOut`: R 리셋 및 자동 재시작 톤 커튼 스윕
   - `Fail_Stinger`: `Delivery Failed....` 코믹한 실패 징글(트롬본 `빠-빠-빠-빠아암` 또는 찌그러진 스프링음)

### P1 — 손맛(Game Feel)을 확 끌어올리는 인게임 SFX
4. **스프링 압축 루프 (`SpringCharge`)**: Space 누르는 동안 `Charge(0→1)`에 비례해 피치가 올라가는 코일 압축음 (`끼이익~` / 탄성 윙업)
5. **한 발 발사 변주 (`Launch` 피치/볼륨 분기)**: 한 발(70%) 발사는 약간 삐끗한 낮은 피치, 양발(100%)은 묵직하고 시원한 `보잉-!`
6. **슬로우 모션 진입/해제 (`SlowIn` / `SlowOut`)**: `Shift` 누를 때 테이프 감속 `브우웅↓`, 뗄 때 복귀 `위잉↑` (+ BGM/SFX 피치 연동)
7. **공중제비 전용음 (`FlipComplete`)**: 현재 `Chime`을 배달 성공과 공용 중 → 공중제비만의 경쾌한 상승 아르페지오 분리
8. **비눗방울 팝 + 회중시계 (`BubblePop`)**: 기존 `Bonus`에 맑은 비눗방울 `톡!` + 시계 태엽 소리 추가
9. **반발 벽/범퍼 도탄 (`ReboundHit`)**: 1·2·8번 당구/핀볼 벽 충돌 시 경쾌한 `탱! / 딩!` 핀볼 범퍼음
10. **얼음 미끄럼(`IceSlide`) & 자판기 금속 쿵(`BodyThud`)**: 넘어지거나 벽에 부딪힐 때 자판기 깡통 덜그럭 소리

---

## 3. 실습 PC(사운드 출력 없음) 환경에서의 제작·확보 방안 비교

실습실 PC에서 직접 귀로 들으며 믹싱하기 어렵기 때문에, **① AI 생성 후 휴대폰/이어폰으로 검수**하거나 **② 코드 기반 프로시저럴 합성(파형 시각화/자동 정규화)**을 조합하는 전략이 가장 효율적입니다.

### 방안 A (가장 추천 · 게임잼 최단 시간 & 최고 퀄리티): **하이브리드 분업**
| 파트 | 추천 방식 | 도구 / 실행 방법 | 장점 |
| --- | --- | --- | --- |
| **BGM (타이틀 페이크 + 인게임 1~3곡 + 결과창)** | **전용 음악 생성 AI** | **Suno AI** 또는 **Udio** (폰 브라우저/웹에서 직접 생성·청취 후 `.mp3`/`.wav` 다운로드 → 드라이브나 Git에 업로드) | 게임잼 퀄리티를 단번에 상용급으로 끌어올림. 특히 **"귀여운 페이크 타이틀곡"** 과 **"신나는 코믹 액션 인게임곡"** 의 갭을 만드는 데 압도적! |
| **임팩트/코믹 SFX (폭발, 딱지 슬램, 스프링 보잉, 방울 톡, 실패 트롬본, 범퍼 탱)** | **전용 SFX 생성 AI** + **무료 CC0 라이브러리** | **ElevenLabs Sound Effects** (텍스트 프롬프트로 1~3초 SFX 즉시 생성) 또는 **Kenney.nl / Freesound (CC0)** | 휴대폰으로 바로 들어보고 좋은 것만 골라 넣을 수 있음 |
| **UI 틱·와이프·피치 변주 & UE 코드 연동** | **에이전트(나)가 파이썬 합성 + C++ 오디오 매니저 구현** | 내가 `scipy`/`numpy`로 깨끗한 UI 타이핑 틱, 스우시, 슬로우 테이프 스톱, 카운트다운 톤 등을 `-14 LUFS / -1 dBTP` 자동 정규화 + 파형/스펙트럼 검증까지 해서 WAV 생성 → UE 임포트 및 C++ 연동 (`SoundClass`, 슬로우 피치 연동, 결과창 연출 타이밍 동기화) | 출력 장치가 없어도 정확한 타이밍·레벨·클리핑 0% 보장. 이미 짜둔 결과창/와이프/슬로우 코드에 내가 바로 배선 가능! |

### 방안 B (외부 유료/가입 없이 100% 로컬 완결): **내가 전부 프로시저럴 합성 + CC0 팩 조합**
- 내가 Python으로 모든 UI/코믹 SFX + 간단한 치프튠/신스팝 BGM 루프까지 WAV로 생성하고, 파형/피크/루프 심리스(zero-crossing)를 자동 검증해 UE5로 임포트.
- **장점:** 외부 사이트 가입·크레딧 불필요, 지금 당장 이 PC에서 완결 가능.
- **한계:** Suno/Udio 수준의 풍성한 보컬/브라스/기타 편곡 BGM보다는 심플한 아케이드 신스/치프튠 느낌에 가까움.

### 방안 C (전부 외부 AI 제작 후 파일만 전달)
- 유저가 휴대폰/집 PC에서 **Suno (BGM)** + **ElevenLabs SFX (효과음)** 로 파일만 뽑아서 폴더(또는 구글 드라이브)에 넣어주면, 내가 규격 통일(44.1 kHz / 16-bit WAV, 노멀라이즈, 무음 트리밍) → UE 임포트 → C++ 전체 배선까지 일괄 처리.

---

## 4. 바로 써먹을 수 있는 AI 프롬프트 초안 (방안 A / C 선택 시)

### Suno / Udio BGM 프롬프트
- **타이틀 (목 위 페이크용):**
  `Cute upbeat Japanese slice-of-life anime visual novel title theme, bright acoustic guitar, glockenspiel, bouncy piano, cheerful sunny morning delivery shop vibe, loopable instrumental, 124 BPM, no vocals`
- **인게임 (도시/메인):**
  `Hyper-pop comic arcade action game BGM, Shibuya-kei brass funk, punchy slap bass, bouncy springy synth leads, energetic crazy delivery rush vibe like Persona 5 meets Jet Set Radio, loopable instrumental, 138 BPM, no vocals`
- **결과창 (클리어):**
  `Short punchy arcade victory fanfare transitioning into stylish upbeat jazzy pop results screen loop, brass stabs, funky bass, celebratory comic game feel, instrumental`

### ElevenLabs SFX 프롬프트
- `UI_TotalSlam`: `Punchy anime comic paper card slam slap impact on wooden table, crisp heavy thwack with subtle cartoon sparkle, short 0.5s`
- `UI_ToneSlide`: `Fast stylized comic swoosh paper whip transition sound, snappy 0.3s`
- `UI_TypeTick`: `Crisp retro arcade UI typewriter click pop, bright short 0.05s`
- `UI_IllustSwoosh`: `Anime character slide-in wind swoosh with bright cheerful chime, 0.4s`
- `Fail_Stinger`: `Funny cartoon game over fail trombone slide down wah-wah-waaah with spring boing, 1.2s`
- `BubblePop`: `Bright glossy soap bubble pop with tiny magical pocket watch chime, 0.3s`
- `ReboundHit`: `Arcade pinball rubber bumper bounce boing ding, snappy 0.25s`

---

## 5. 다음 결정 사항 (유저 선택 대기)
1. **방안 A (Suno/ElevenLabs + 내가 UI SFX/코드 배선)** / **방안 B (내가 전부 로컬 합성)** / **방안 C (유저가 파일 전달 → 내가 규격화·연동)** 중 어느 쪽으로 갈지 알려주시면 그때 오디오 작업을 착수하겠습니다!
2. C++ 쪽은 수정 허가만 주시면 **볼륨/피치 파라미터 지원, 결과창 연출 타이밍 1:1 SFX 호출, 슬로우 모션 피치 감속, BGM 크로스페이드** 구조를 바로 깔아둘 수 있습니다.
