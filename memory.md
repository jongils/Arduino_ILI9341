# 진행 상황 요약 (성공한 것만) / Progress Summary (successes only)

## 한국어

이 문서는 실패했거나 결론이 나지 않은 시도는 제외하고, **실제로 확인되고
동작이 검증된 내용만** 정리한 것입니다. 자세한 배경은 각 항목에서 링크한
문서를 참고하세요.

### 1. 저장소 설정

- 로컬 git 저장소 생성, GitHub 원격 저장소(`jongils/Arduino_ILI9341`,
  private) 연결 및 push 완료.
- 라이브러리: 디스플레이는 이제 이 프로젝트 자체 제작 드라이버를 쓰므로
  외부 라이브러리가 필요 없습니다. 터치 입력에만 `Adafruit TouchScreen`
  라이브러리가 필요합니다.

### 2. 하드웨어 사양 (확인됨)

- 보드: Arduino UNO, `arduino:avr:uno`, `/dev/ttyACM0`로 연결.
- 쉴드: 2.4인치 TFT LCD, **드라이버 IC는 ILI9341로 확인됨**, 패널
  모델명 `QD243701`.
- 인터페이스: 8비트 병렬(SPI 아님), UNO 헤더에 직결되는 쉴드 형태.
- 터치: 4선식 저항막, LCD와 핀을 공유.
- 온보드 5V/3.3V 레벨시프팅 IC 탑재 — 제조사 페이지에서 확인:
  [lcdwiki.com/2.4inch_Arduino_Display](https://www.lcdwiki.com/2.4inch_Arduino_Display#Program_Download)
- 자세한 내용: [`docs/hardware-spec.md`](docs/hardware-spec.md)

### 3. 검증된 핀맵

| 기능 | 핀 |
|---|---|
| LCD RESET | A4 |
| LCD CS | A3 |
| LCD RS/CD | A2 |
| LCD WR | A1 |
| LCD RD | A0 |
| LCD 데이터 버스 | D2-D9 |
| 터치 XP | D6 |
| 터치 YP | A1 |
| 터치 XM | A2 |
| 터치 YM | D7 |

전체 다이어그램: [`docs/ICD.md`](docs/ICD.md)

### 4. 디스플레이: 근본 원인을 찾고 자체 드라이버로 해결함

`MCUFRIEND_kbv`와 제조사(LCDWIKI)의 `LCDWIKI_KBV` 라이브러리 모두 이
정확한 패널에서 화면이 깨지거나 흐릿하게 나오는 문제가 있었습니다.
근본 원인은 두 라이브러리 모두 사용하는 저수준 쓰기(WR strobe) 방식이
이 패널에는 너무 빨라서, 대량 연속 픽셀 쓰기 시 신호가 손상되는 것이었
습니다.

**해결책**: 제조사의 검증된 독립 실행형 예제(`readID()`가 아닌 확인된
칩 ID 사용, 그리고 매번 새로 핀을 조회하는 안전한 쓰기 방식 사용)를
참고해서, 프로젝트 자체 레지스터 레벨 드라이버(`display.h`/`.cpp`)를
만들었습니다. 라이브러리 없이 직접 초기화 레지스터 값을 쓰고, 안전한
쓰기 기법을 재구현했습니다. 이 드라이버로 `fillRect`, `drawRect`(외곽선),
`fillCircle`을 자체 구현했습니다.

**검증 결과**: `firmware/examples/paint_touch_demo`에서 완전히 정상
동작 확인 — 화면이 선명하고 흐릿함/깨짐이 전혀 없음.

### 5. 화면 방향 & 터치 보정 (모두 실측으로 확인됨)

- **화면 방향**: 가로(landscape)가 실제 보드를 보는 방향과 일치함을
  확인 (`MADCTL=0x28`, 320x240).
- **터치 보정**: 화면 네 모서리에 표시를 그려서 직접 측정. **원시 X축은
  화면의 세로 방향에, 원시 Y축은 화면의 가로 방향에 대응**합니다(일반
  적으로 가정하는 것과 축이 서로 바뀜). 실측값:
  `TS_X_TOP≈927`(위) / `TS_X_BOTTOM≈200`(아래) /
  `TS_Y_LEFT≈948`(왼쪽) / `TS_Y_RIGHT≈199`(오른쪽).
- 압력 임계값: `MINPRESSURE=10`, `MAXPRESSURE=4000` (실제 터치 시 z값이
  최대 약 3600까지 나옴을 측정으로 확인, 흔히 쓰이는 `~1000` 상한은
  너무 낮았음).

### 6. 완전히 동작 확인된 페인트 데모

`firmware/examples/paint_touch_demo` — 다음 기능이 모두 실제로 동작:

- 화면 좌측에 세로로 배치된 색상 팔레트(빨강/노랑/초록/시안/파랑/
  마젠타/검정)
- 모든 스와치에 얇은 흰색 테두리, 선택된 스와치는 굵은 테두리로 표시
  (스와치를 다시 채운 뒤 테두리를 그려서 선택 해제 시 테두리가 깔끔하게
  복원되도록 함)
- 검정색 지우개(더 큰 반경으로 지움)
- 정확한 터치 좌표로 캔버스에 원 그리기

### 7. 빌드/업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/paint_touch_demo
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/paint_touch_demo
```

### 8. `firmware/ili9341_shield` 실제 하드웨어 검증 완료

`display.cpp`/`touch.cpp`에 `paint_touch_demo`와 동일한 수정(가로 방향,
실측 터치 보정)을 반영한 뒤, 보드를 연결해서 업로드/확인했습니다 —
**화면 방향, 터치 좌표, 백라이트 토글 버튼 로직 모두 정상 동작**.
백라이트 자체는 하드웨어 배선이 안 되어 있어 물리적으로는 안 켜지고
꺼짐(예상된 동작, 개조 필요 — `docs/ICD.md` 참고).

### 9. 남은 작업 (실패 아님, 미완료 항목)

- `firmware/ili9341_shield`(격자무늬 + 백라이트 버튼 포함)에서만 화면
  가장자리에 아주 얇은 깜빡임이 있었으나, 동일한 드라이버를 쓰는
  `paint_touch_demo`(격자/버튼 없음)에서는 전혀 나타나지 않음 — 근본
  원인 미확인, 핵심 기능에는 영향 없음.
- 자세한 조사 과정: [`docs/known-issues.md`](docs/known-issues.md)

---

## English

This document keeps only what was **actually confirmed and verified
working** — failed or inconclusive attempts are intentionally left out.
See the linked docs for background on each item.

### 1. Repository setup

- Local git repo created; GitHub remote (`jongils/Arduino_ILI9341`,
  private) linked and pushed.
- Libraries: the display now uses this project's own driver, so no
  external library is needed for it. Touch input needs only the
  `Adafruit TouchScreen` library.

### 2. Hardware specification (confirmed)

- Board: Arduino UNO, `arduino:avr:uno`, connected at `/dev/ttyACM0`.
- Shield: 2.4" TFT LCD, **driver IC confirmed as ILI9341**, panel model
  `QD243701`.
- Interface: 8-bit parallel (not SPI), a direct plug-on shield for the
  UNO headers.
- Touch: 4-wire resistive, sharing pins with the LCD.
- Onboard 5V/3.3V level-shifting IC - confirmed via the manufacturer
  page:
  [lcdwiki.com/2.4inch_Arduino_Display](https://www.lcdwiki.com/2.4inch_Arduino_Display#Program_Download)
- Details: [`docs/hardware-spec.md`](docs/hardware-spec.md)

### 3. Verified pin map

| Function | Pin |
|---|---|
| LCD RESET | A4 |
| LCD CS | A3 |
| LCD RS/CD | A2 |
| LCD WR | A1 |
| LCD RD | A0 |
| LCD data bus | D2-D9 |
| Touch XP | D6 |
| Touch YP | A1 |
| Touch XM | A2 |
| Touch YM | D7 |

Full diagram: [`docs/ICD.md`](docs/ICD.md)

### 4. Display: root cause found and fixed with a custom driver

Both `MCUFRIEND_kbv` and the manufacturer's (LCDWIKI) own `LCDWIKI_KBV`
library produced a garbled/hazy screen on this exact panel. The root
cause: both libraries' low-level WR-strobe write mechanism is too fast
for this panel, corrupting sustained bulk pixel writes.

**The fix**: based on the manufacturer's verified standalone example
(hardcoded chip ID instead of `readID()`, and a safe write technique
that re-resolves the pin lookup on every call), this project now has its
own register-level driver (`display.h`/`.cpp`) - no library, direct
register writes for init, plus the same safe write technique. Built
`fillRect`, `drawRect` (outline), and `fillCircle` on top of it.

**Confirmed working**: fully verified in
`firmware/examples/paint_touch_demo` - crisp display, no haze or
corruption at all.

### 5. Orientation & touch calibration (both measured directly)

- **Orientation**: landscape matches how the physical board is actually
  viewed (`MADCTL=0x28`, 320x240).
- **Touch calibration**: measured by touching visible corner markers
  drawn on screen. **Raw X tracks the screen's vertical position, and
  raw Y tracks the horizontal position** (swapped from the usual
  assumption). Measured values: `TS_X_TOP≈927` (top) /
  `TS_X_BOTTOM≈200` (bottom) / `TS_Y_LEFT≈948` (left) /
  `TS_Y_RIGHT≈199` (right).
- Pressure threshold: `MINPRESSURE=10`, `MAXPRESSURE=4000` (measured
  real touches reaching up to `~3600`; the commonly-cited `~1000`
  ceiling was too low).

### 6. Fully confirmed working paint demo

`firmware/examples/paint_touch_demo` - all of the following actually
work:

- A vertical color palette down the left edge (red/yellow/green/cyan/
  blue/magenta/black)
- A thin white border on every swatch, with a bold border on the
  selected one (the swatch is repainted before redrawing its border, so
  deselecting cleanly restores the thin border)
- A black eraser (larger radius than the pen)
- Accurate touch coordinates for drawing circles on the canvas

### 7. Build/upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/paint_touch_demo
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/paint_touch_demo
```

### 8. `firmware/ili9341_shield` verified on real hardware

After porting the same fix as `paint_touch_demo` (landscape orientation,
measured touch calibration) into `display.cpp`/`touch.cpp`, the board
was connected and the firmware uploaded/checked - **display orientation,
touch coordinates, and the backlight toggle button logic all confirmed
working**. The backlight itself stays physically on/off regardless since
it isn't wired to the MCU yet (expected - needs the hardware
modification, see `docs/ICD.md`).

### 9. Remaining work (not a failure, just unfinished)

- `firmware/ili9341_shield` (which includes the grid pattern and
  backlight button) showed a very thin flickering line at the screen
  edge, but `paint_touch_demo` (same driver, no grid/button) never
  showed it - root cause not found, doesn't affect core functionality.
- Full investigation: [`docs/known-issues.md`](docs/known-issues.md)
