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
- **남은 이슈**: 화면 가장자리의 미세한 깜빡임이 `firmware/ili9341_shield`,
  `sand_timer`에서 나타나며 원인 미확인 (핵심 기능에는 영향 없음).
  `sand_timer`에서는 화면 가장자리에 두꺼운 흰색 테두리를 그려서
  가리는 우회책을 적용함.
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
- `firmware/ili9341_shield/` — 통합 시작 펌웨어(디스플레이 데모, 백라이트
  ON/OFF, 터치 입력)
- `docs/` — 하드웨어 사양 및 인터페이스/핀 문서

### 빌드 & 업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```

모래시계 예제는 별도 스케치이므로 따로 빌드/업로드합니다:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/sand_timer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/sand_timer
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
- **Remaining issue**: a very thin flickering line at the screen edge
  appears in both `firmware/ili9341_shield` and `sand_timer`, root cause
  unknown (doesn't affect core functionality). `sand_timer` masks it with
  a thick white border drawn along the screen edges.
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
- `firmware/ili9341_shield/` — the integrated starter firmware (display demo,
  backlight ON/OFF, touch input)
- `docs/` — hardware spec and interface/pin documentation

### Build & upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```

The sand-timer example is a separate sketch, built/uploaded on its own:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/sand_timer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/sand_timer
```
