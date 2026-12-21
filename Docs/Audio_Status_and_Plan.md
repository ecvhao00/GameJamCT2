# Spring Drop — 사운드 구현 완료 맵 & 검수 체크리스트

> **상태:** 총 **31종 오디오 에셋**(`/CoilCourier/Audio/`, 기존 8종 + 신규 합성·임포트 23종)과 BGM/인게임/결과창 연출/와이프/실패 C++ 사운드 배선 완료.
> 스피커가 없는 실습 PC 환경이므로, **파형 자동 QA(44.1 kHz 16-bit PCM, DC 오프셋 제거, 피크 ≤ -1.0 dBFS, 루프 이음매 seam = 0.0000)** 를 통과시킨 뒤 UE 5.8 에디터에 임포트하고 `Check.cmd` 669개 전 구간 통과를 검증했습니다.

---

## 1. 신규 추가된 BGM 4곡 (스테레오 심리스 루프, `bLooping = True`)

| 에셋명 | 재생 위치 / 전환 조건 | 스타일 & 템포 | 길이 | RMS / Peak | 루프 이음매 |
| --- | --- | --- | ---: | ---: | ---: |
| `BGM_City` | 도시 낮 테마 (`Vista == 0`, Stage 01~04 & 기본 연습장) | 137 BPM 시부야케이 하이퍼팝 펑크 (슬랩 베이스 + EP + 신스 리드) | 14.01s | -15.9 / -1.2 dB | 0.0000 |
| `BGM_Forest` | 숲·호수 테마 (`Vista == 1`, Stage 05~07) | 130 BPM 알파인 피크닉 (마림바 아르페지오 + 플루트 + 어쿠스틱) | 14.77s | -16.0 / -1.2 dB | 0.0000 |
| `BGM_Desert` | 사막 석양 테마 (`Vista == 2`, Stage 08~10) | 140 BPM 웨스턴 펑크 (카플러스-스트롱 기타 + 갤럽 비트 + 브라스) | 13.71s | -16.3 / -1.2 dB | 0.0000 |
| `BGM_Result` | 결과창 톤 배경 안착 시 (`1.26s~`, `R`/`Enter` 시 테마곡 복귀) | 128 BPM 재지 팝아트 빅토리 라운지 (EP + 글로켄슈필) | 7.50s | -18.4 / -1.5 dB | 0.0000 |

- **동적 BGM 연출 (`ACourier::UpdateAudio`)**:
  - `V` 키로 원경 테마 전환 시 해당 테마 BGM으로 `0.35s` 크로스페이드.
  - `Shift` 슬로우 모션 중 BGM 피치가 `1.0 → 0.62`로 부드럽게 감속 + 볼륨 소폭 덕킹.
  - 성공 스플래시·실패 징글 재생 시 BGM 볼륨 자동 덕킹(`0.09~0.11`)으로 효과음 가독성 확보.

---

## 2. 인게임 게임플레이 SFX (기존 8종 보강 + 신규 7종)

| 에셋명 | 구분 | 트리거 위치 | 동작 / 동적 변주 |
| --- | --- | --- | --- |
| `SpringCharge` | **신규 루프** | `Courier.cpp` (`UpdateAudio`) | Space 충전 중 연속 재생, `Charge(0→1)`에 맞춰 피치 `0.84→1.56`·볼륨 상승 |
| `Full` | 기존 | `Courier.cpp` (`Move`) | 100% 완충 순간 알림 |
| `Launch` | 기존 **보강** | `Courier.cpp` (`Fire`) | 양발 점프는 충전량 비례 피치(`0.88→1.12`), 한 발(70%)은 낮은 피치(`0.72→0.82`)로 구분 |
| `Latch` | 기존 | `Courier.cpp` (`Tick`) | 발 착지 시 |
| `Flip` | **신규** | `Steering.cpp` (`TrackFlip`) | 공중제비 1회 완성 (기존 `Chime` 공용 해제), 콤보 횟수마다 피치 상승(`1.00→1.12→1.24→1.36`) |
| `BubblePop` | **신규** | `Delivery.cpp` (`Resolve`) | 회중시계 비눗방울 획득 시 맑은 방울 팝 + 시계 차임 (기존 `Bonus`와 레이어) |
| `Bonus` | 기존 | `Delivery.cpp` (`Resolve`) | `+2초` 획득 보너스 |
| `SlowIn` / `SlowOut` | **신규** | `Courier.cpp` (`SetSlowMotion`) | `Shift` 슬로우 진입(테이프 감속) / 해제(복귀 짚) |
| `ReboundHit` | **신규** | `Courier.cpp` (`UpdateAudio`) | 1·2·6·8·10번 반발 벽/범퍼 도탄 시 핀볼 범퍼 `보잉-딩!` (충격량 비례 볼륨) |
| `BodyThud` | **신규** | `Courier.cpp` (`UpdateAudio`) | 본체가 벽/바닥에 강하게 부딪힐 때 자판기 금속 쿵 + 캔 덜그럭 (쿨다운 0.16s) |
| `Beep` | 기존 **보강** | `Delivery.cpp` (`Resolve`) | 3·2·1초 카운트다운 피치 점진 상승 (`0.96 → 1.08 → 1.24`) |
| `Burst` | 기존 | `Delivery.cpp` (`Detonate`) | 0초 목걸이 폭탄 대폭발 |

---

## 3. 결과창 연출 · 와이프 · 실패 UI SFX (신규 12종 + 기존 2종)

| 에셋명 | 트리거 위치 | 타이밍 & 연출 역할 |
| --- | --- | --- |
| `UI_Success` + `Chime`/`Delivered` | `Delivery.cpp` (`Finish`) | `Delivery Success!!` 스플래시 팡파르 |
| `UI_ToneSlide` | `CourierHUD.cpp` (`0.72s`) | 결과창 하프톤 톤 배경 우→좌 슬라이드 스우시 |
| `UI_ToneBounce` | `CourierHUD.cpp` (`1.00s`) | 왼쪽 벽 충돌 `퉁!` 고무 바운스 |
| `UI_TypeTick` | `CourierHUD.cpp` (Phase 2) | 배점 항목 한 글자씩 타이핑될 때마다 경쾌한 팝 틱 (미세 피치 변화 `0.94~1.08`, 저볼륨 `0.36`) |
| `UI_RowDone` | `CourierHUD.cpp` (Phase 2) | 각 배점 줄의 `+점수` 완성 시 상승 피치 `딩!` (`0.96 → 1.04 → 1.12 → 1.20`) |
| `UI_TotalLoom` | `CourierHUD.cpp` (Phase 3a) | 총점 3.3배 거대 확대 시 상승 텐션 스웰 |
| `UI_TotalSlam` | `CourierHUD.cpp` (Phase 3c) | 총점 원위치 **딱지치기 `딱!` 내려찍기** (종이 슬랩 + 서브베이스 쾅 + 코드 버스트) |
| `UI_IllustSwoosh` | `CourierHUD.cpp` (Phase 4) | 승리 일러스트 우→좌 **`슉~`** 바람 + 반짝임 |
| `UI_ButtonPop` | `CourierHUD.cpp` (Phase 5) | `다시하기` (`1.00x`) → `다음 스테이지` (`1.15x`) 카드 팝인 |
| `UI_WipeIn` / `UI_WipeOut` | `Courier.cpp` (`StartResetWipe` / `UpdateResetWipe`) | `R` 키 및 실패 자동 재시작 톤 커튼 덮기 / 퇴장 스윕 |
| `Fail_Stinger` | `Delivery.cpp` (`Finish(0, ...)`) | `Delivery Failed....` 코믹 하강 브라스 + 처진 스프링음 (`0.94s`, 1초 자동 와이프 직전 깔끔히 종료) |

---

## 4. 스피커 있는 환경에서 체크할 포인트
1. **볼륨 밸런스**: BGM(`CurrentBgmVol = 0.28`) 대비 SFX(`0.36~0.86`)가 적당한지 확인 (조절은 `Courier.cpp`의 `UpdateAudio` / `CourierHUD.cpp` 한 줄 수정으로 즉시 반영 가능).
2. **타이핑 틱 피로도**: `UI_TypeTick` 볼륨 `0.36`이 빠르고 상쾌한지, 더 줄이거나 키울지 확인.
3. **슬로우 모션 피치**: `Shift` 누를 때 BGM 피치 `0.62` + `SlowIn`/`SlowOut` 전환 감각 확인.
4. **교체 용이성**: 추후 Suno/ElevenLabs 등으로 마음에 드는 음원을 구하면 `/CoilCourier/Audio/`의 같은 이름 에셋만 덮어쓰기(Reimport)하면 C++ 수정 없이 바로 교체됩니다!
