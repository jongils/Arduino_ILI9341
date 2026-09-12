# Arduino UNO + 2.4" ILI9341 병렬 실드 / Arduino UNO + 2.4" ILI9341 Parallel Shield

## 한국어

ILI9341 드라이버 기반 2.4인치 TFT LCD 쉴드(8비트 병렬 인터페이스, 4선식 저항막
터치, microSD 슬롯)를 장착한 Arduino UNO용 시작 펌웨어입니다. 이 쉴드는 UNO
헤더에 직접 꽂는 방식이라 디스플레이/터치 자체에는 별도 배선이 필요 없습니다.

하드웨어 세부사항은 [`docs/hardware-spec.md`](docs/hardware-spec.md), 전체 핀
연결 맵은 [`docs/ICD.md`](docs/ICD.md), 터치 입력 관련 알려진 문제는
[`docs/known-issues.md`](docs/known-issues.md)를 참고하세요 (아래 **상태**
항목도 확인하세요).

### 상태

- 디스플레이: **해결됨** — 근본 원인은 `MCUFRIEND_kbv`/`LCDWIKI_KBV`
  라이브러리의 버스 쓰기 타이밍이 이 정확한 패널(QD243701)에 맞지
  않았던 것. 이제 프로젝트 자체 제작 레지스터 레벨 드라이버
  (`display.h`/`.cpp`)를 사용하며, `firmware/examples/paint_touch_demo`
  에서 완전히 정상 동작 확인됨(가로 방향, 흐릿함/깨짐 없음).
- 터치 입력: **정상 동작, 정확히 보정됨** — 화면 모서리 실측으로 좌표
  보정 완료(`paint_touch_demo` 기준).
- 페인트 데모 기능: 좌측 세로 팔레트, 선택된 색상 굵은 테두리 표시,
  검정 지우개 — 모두 `firmware/examples/paint_touch_demo`에서 확인됨.
- 백라이트 ON/OFF: 소프트웨어(터치→토글 로직) 정상 동작 확인됨. 물리적
  배선이 없어 실제 백라이트는 안 켜지고 꺼짐 — 하드웨어 개조 필요
  (`docs/ICD.md` 참고), 이는 예상된 동작.
- `firmware/ili9341_shield`: **실제 하드웨어로 검증 완료** — 가로 방향
  화면, 정확한 터치, 백라이트 버튼 토글 모두 정상 동작 확인.
- `firmware/examples/sand_timer`: **실제 하드웨어로 검증 완료** — 세로
  방향 모래시계 카운트다운 타이머(1/5/10/30/60분 선택 버튼, 흐르는 모래
  애니메이션, 화면을 터치해 일시정지, 완료 시 화면 전체 빨간색 점멸).
- `firmware/examples/calculator`: **실제 하드웨어로 검증 완료** — 세로
  방향 4칙연산 계산기(4x5 버튼 그리드, 입력한 식을 그대로 이어서 표시,
  연속 `=` 반복 계산, 천단위 콤마, 0으로 나누면 "Err" 표시).
- **남은 이슈**: 화면 가장자리의 미세한 깜빡임이 `firmware/ili9341_shield`,
  `sand_timer`에서 나타나며 원인 미확인 (핵심 기능에는 영향 없음).
  `sand_timer`, `calculator` 모두 화면 가장자리에 두꺼운 흰색 테두리를
  그려서 가리는 우회책을 적용함.
- 자세한 조사 과정: `docs/known-issues.md`

### 하드웨어

- 보드: Arduino UNO (`arduino:avr:uno`), `/dev/ttyACM0`로 연결됨
- 쉴드: 2.4인치 TFT LCD, ILI9341 드라이버(MCUFRIEND 호환 클론), 8비트 병렬
  버스, 4선식 저항막 터치, microSD 슬롯
- 백라이트는 기본적으로 5V에 직결되어 있습니다(항상 켜짐). 소프트웨어 ON/OFF
  제어를 하려면 하드웨어 개조가 필요합니다 — `docs/ICD.md` 참고.

### 라이브러리

디스플레이는 이제 자체 제작 드라이버(`display.h`/`.cpp`, 외부 라이브러리
불필요)를 사용합니다. 터치 입력에만 아래 라이브러리가 필요합니다:

```sh
arduino-cli lib install "Adafruit TouchScreen"
```

### 구성

- `firmware/examples/` — 브링업 단계에서 핀맵을 검증하는 데 쓰인 최소 참고
  스케치(디스플레이 전용 테스트, 터치 페인트 데모)
- `firmware/examples/sand_timer/` — 세로 방향 모래시계 카운트다운 타이머
  예제(독립 스케치, 자체 `display.h`/`.cpp` 포함)
- `firmware/examples/calculator/` — 세로 방향 4칙연산 계산기 예제(독립
  스케치, 자체 `display.h`/`.cpp` 포함)
- `firmware/ili9341_shield/` — 통합 시작 펌웨어(디스플레이 데모, 백라이트
  ON/OFF, 터치 입력)
- `docs/` — 하드웨어 사양 및 인터페이스/핀 문서

### 빌드 & 업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```

모래시계와 계산기 예제는 별도 스케치이므로 따로 빌드/업로드합니다:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/sand_timer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/sand_timer

arduino-cli compile --fqbn arduino:avr:uno firmware/examples/calculator
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/calculator
```

---

## English

Starter firmware for an Arduino UNO with a 2.4" TFT LCD shield (ILI9341 driver,
8-bit parallel interface, 4-wire resistive touch, microSD slot). The shield
plugs directly onto the UNO headers — no jumper wiring is needed for the
display/touch itself.

See [`docs/hardware-spec.md`](docs/hardware-spec.md) for hardware details,
[`docs/ICD.md`](docs/ICD.md) for the full pin interconnect map, and
[`docs/known-issues.md`](docs/known-issues.md) for a known problem with
touch input (see **Status** below).

### Status

- Display: **resolved** — the root cause was that `MCUFRIEND_kbv`'s/
  `LCDWIKI_KBV`'s bus write timing didn't suit this exact panel
  (QD243701). The project now uses its own register-level driver
  (`display.h`/`.cpp`), confirmed fully working (landscape, no haze/
  corruption) in `firmware/examples/paint_touch_demo`.
- Touch input: **working and accurately calibrated** - calibrated
  against measured screen-corner touches (in `paint_touch_demo`).
- Paint demo features: vertical left-side palette, a bold border on the
  selected color, a black eraser - all confirmed in
  `firmware/examples/paint_touch_demo`.
- Backlight ON/OFF: software (touch-triggered toggle logic) confirmed
  working. The physical backlight itself stays on regardless, since it's
  not wired to the MCU yet - a hardware modification is required (see
  `docs/ICD.md`); this is expected, not a bug.
- `firmware/ili9341_shield`: **verified on real hardware** - landscape
  display, accurate touch, and the backlight toggle button all confirmed
  working.
- `firmware/examples/sand_timer`: **verified on real hardware** - a
  portrait-orientation hourglass countdown timer (1/5/10/30/60 minute
  preset buttons, a flowing-sand animation, pause by touching the screen,
  and a full-screen red flash on completion).
- `firmware/examples/calculator`: **verified on real hardware** - a
  portrait-orientation 4-function calculator (4x5 button grid, the typed
  expression shown continuously as you enter it, repeated "=" redoes the
  last operation, thousands-comma grouping, "Err" on divide-by-zero).
- **Remaining issue**: a very thin flickering line at the screen edge
  appears in both `firmware/ili9341_shield` and `sand_timer`, root cause
  unknown (doesn't affect core functionality). Both `sand_timer` and
  `calculator` mask it with a thick white border drawn along the screen
  edges.
- Full investigation: `docs/known-issues.md`

### Hardware

- Board: Arduino UNO (`arduino:avr:uno`), connected at `/dev/ttyACM0`
- Shield: 2.4" TFT LCD, ILI9341 driver (MCUFRIEND-compatible clone), 8-bit
  parallel bus, 4-wire resistive touch, microSD slot
- Backlight is wired directly to 5V by default (always on). Software ON/OFF
  control requires a hardware modification — see `docs/ICD.md`.

### Libraries

The display now uses its own driver (`display.h`/`.cpp`, no external
library needed). Touch input needs just:

```sh
arduino-cli lib install "Adafruit TouchScreen"
```

### Layout

- `firmware/examples/` — minimal reference sketches (display-only test, and a
  touch paint demo) used to validate the pin map during bring-up
- `firmware/examples/sand_timer/` — the hourglass countdown timer example
  (a standalone sketch with its own `display.h`/`.cpp`)
- `firmware/examples/calculator/` — the 4-function calculator example (a
  standalone sketch with its own `display.h`/`.cpp`)
- `firmware/ili9341_shield/` — the integrated starter firmware (display demo,
  backlight ON/OFF, touch input)
- `docs/` — hardware spec and interface/pin documentation

### Build & upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```

The sand-timer and calculator examples are separate sketches, built/uploaded on their own:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/sand_timer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/sand_timer

arduino-cli compile --fqbn arduino:avr:uno firmware/examples/calculator
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/calculator
```

---

## 세션 기록 / Session Log

### 2026-09-12

- `firmware/examples/sand_timer` 신규 추가: 세로 방향 모래시계 카운트다운
  타이머(1/5/10/30/60분 버튼, 부드러운 곡선의 모래시계, 목 부분 시계
  박스, 모래 높이 애니메이션, 떨어지는 모래 파티클, 화면 터치로
  일시정지, 종료 시 화면 전체 빨간 점멸). 실제 하드웨어에서 동작 확인.
- 깜빡임 개선: 매초 전체 화면을 다시 그리던 것을 모래 표면이 실제로
  이동한 행만, 그리고 시계 숫자는 값이 바뀐 자리만 다시 그리도록 변경.
  모래시계 상/하단 테두리가 지워지던 버그도 함께 수정.
  화면 가장자리 자체 깜빡임(패널의 알려진 이슈)은 두꺼운 흰색 테두리로
  가리는 우회책 적용.
- `paint_touch_demo`의 팔레트/캔버스 경계 여백 수정(이전 세션에서 완료됐
  으나 커밋되지 않고 남아있던 변경)을 함께 커밋.
- 문서 갱신: `README.md`, `memory.md`, `docs/known-issues.md`.
- 커밋 & 푸시 완료 (`origin/main`).
- 후속 버그 수정 두 가지: (1) 모래 채움 범위/시간 비율 계산이 목(neck)
  기준이라 시계 박스보다 넓게 그려져서, 아래쪽이 다 차면 박스를 덮고
  위쪽은 실제 시간보다 훨씬 일찍 비어 보이던 문제 — 박스 가장자리
  기준으로 재계산하도록 수정. (2) 위쪽 모래 파티클이 실제로는 모래가
  다 빠진 자리에도 강제로 노란색을 그려 "빈 곳에서 모래가 떨어지는"
  것처럼 보이던 문제 — 실제로 모래가 남아있는 위치에서만 그리도록 수정.
  자세한 내용은 `memory.md` 11번 항목 참고.

This work session added the `sand_timer` example and its flicker fixes,
folded in a previously-uncommitted `paint_touch_demo` fix, updated the
docs above, and pushed everything to `origin/main`. See `memory.md`
items 10-11 and `docs/known-issues.md` for full detail.

Two follow-up bug fixes were also made: (1) the sand fill range and
timing math were scaled to the neck point, which is narrower than the
clock box, so a full bottom pile painted over the box and the top
chamber looked empty well before the countdown actually finished -
fixed by rescaling both to the box's edges instead. (2) the top sand
particles kept forcing yellow even after the real sand there had
drained, looking like sand falling from nothing - fixed to only draw
where sand genuinely remains. See `memory.md` item 11 for detail.

- `firmware/examples/calculator` 신규 추가: 세로 방향 4칙연산 계산기
  (4x5 버튼 그리드: 숫자, `.`, `C`, `+ - × ÷`, `=`). 입력한 식을
  "5+3"처럼 그대로 이어서 표시하고, `=`를 반복 누르면 마지막 연산을
  결과에 계속 적용(8→11→14...), 천단위 콤마 표시, 0으로 나누면 "Err"
  표시 후 `C`로 복구. 화면 가장자리 깜빡임 방지용 흰색 테두리도 처음부터
  포함. sand_timer와 같은 세로 방향/터치 보정값 재사용. 실제 하드웨어
  에서 동작 확인 후 커밋 & 푸시. 자세한 내용은 `memory.md` 12번 항목
  참고.

Added a new `firmware/examples/calculator` example: a portrait
4-function calculator (4x5 button grid: digits, `.`, `C`, `+ - * /`,
`=`). The typed expression is shown continuously as entered (e.g.
"5+3"), repeated "=" presses redo the last operation against the result
(8→11→14...), results show thousands-comma grouping, and divide-by-zero
shows "Err" until cleared with `C`. Includes the edge-flicker border from
the start, reusing sand_timer's portrait orientation and touch
calibration. Verified on real hardware, then committed and pushed. See
`memory.md` item 12 for detail.
