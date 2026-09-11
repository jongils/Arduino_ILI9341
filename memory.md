# 진행 상황 요약 (성공한 것만) / Progress Summary (successes only)

## 한국어

이 문서는 실패했거나 결론이 나지 않은 시도는 제외하고, **실제로 확인되고
동작이 검증된 내용만** 정리한 것입니다. 자세한 배경은 각 항목에서 링크한
문서를 참고하세요.

### 1. 저장소 설정

- 로컬 git 저장소 생성, GitHub 원격 저장소(`jongils/Arduino_ILI9341`,
  private) 연결 및 push 완료.
- 라이브러리 설치 (`arduino-cli lib install`):
  - `MCUFRIEND_kbv` — 이 프로젝트의 메인 디스플레이 드라이버
  - `Adafruit GFX Library`
  - `Adafruit TouchScreen`

### 2. 하드웨어 사양 (확인됨)

- 보드: Arduino UNO, `arduino:avr:uno`, `/dev/ttyACM0`로 연결.
- 쉴드: 2.4인치 TFT LCD, **드라이버 IC는 ILI9341로 확인됨**
  (`MCUFRIEND_kbv::readID()` → `0x9341`).
- 인터페이스: 8비트 병렬(SPI 아님), UNO 헤더에 직결되는 쉴드 형태.
- 터치: 4선식 저항막, LCD와 핀을 공유.
- microSD 슬롯 있음(SPI, 미사용).
- 온보드 5V/3.3V 레벨시프팅 IC 탑재, 패널 모델명 `QD243701` — 제조사
  페이지에서 확인: [lcdwiki.com/2.4inch_Arduino_Display](https://www.lcdwiki.com/2.4inch_Arduino_Display#Program_Download)
- 자세한 내용: [`docs/hardware-spec.md`](docs/hardware-spec.md)

### 3. 검증된 핀맵

`MCUFRIEND_kbv`의 `diagnose_Touchpins` 예제로 실측 확인했고, Adafruit의
공식 `tftpaint_shield` 예제(별도로 설치해서 대조)와도 정확히 일치함을
확인했습니다.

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

### 4. 실제로 동작을 확인한 것

- **디스플레이**: `firmware/examples/hello_world_test`로 텍스트 출력
  확인. `MCUFRIEND_kbv`가 ILI9341을 정확히 인식하고 그려냄.
  `tft.readID()`가 신뢰할 수 없다는 것을 발견해서, 이미 확인된 ID
  (`0x9341`)를 코드에 직접 하드코딩하는 방식으로 개선함 — 다만 화면
  안정성 자체는 아직 완전히 해결되지 않은 상태 (아래 6번, 그리고
  [`docs/known-issues.md`](docs/known-issues.md) 참고).
- **터치 입력**: `firmware/examples/paint_touch_demo`에서 터치로 그림을
  그리는 것을 확인함. 핵심 수정 사항 3가지:
  1. 위 표의 검증된 터치 핀 사용 (기존 문서 가정이 틀렸었음).
  2. 압력 임계값을 `~1000`에서 `4000`으로 상향 (실제 터치 시 z값이
     최대 약 3600까지 나옴을 측정으로 확인).
  3. `readID()`/`begin()` 이전에 `tft.reset()` 호출 추가 — 이게 빠져
     있었던 게 터치가 전혀 반응하지 않았던 근본 원인으로 보임.
  - 좌표가 약간 어긋나는 문제는 남아있음(보정값 미세 조정 필요, 실패는
    아니고 튜닝 남은 상태).
- **백라이트**: 기본 배선(5V 직결) 상태에서 항상 켜짐 확인. 소프트웨어
  ON/OFF를 위한 하드웨어 개조 절차를 문서화함(점퍼 절단 + A5 배선) —
  [`docs/ICD.md`](docs/ICD.md) 참고. `backlightInit/On/Off/Toggle` 코드
  자체는 A5 핀을 digitalWrite로 제어하도록 작성 완료.
- **빌드/업로드**: 아래 명령으로 정상 컴파일 및 업로드 확인.

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
```

### 5. 펌웨어 구성

- `firmware/ili9341_shield/` — 통합 스타터 펌웨어 (display/touch/backlight
  모듈 분리).
- `firmware/examples/hello_world_test/` — 최소 디스플레이 테스트 (동작 확인됨).
- `firmware/examples/paint_touch_demo/` — 터치 페인트 데모 (동작 확인됨,
  검증된 핀맵의 근거이기도 함).
- `firmware/examples/tftpaint_shield_adafruit/` — Adafruit 공식 라이브러리
  원본 예제(참고용). 이 보드의 ILI9341 드라이버를 지원하지 않아 이
  예제 자체는 이 보드에서 못 쓰지만, **핀맵이 우리가 검증한 것과 정확히
  일치함을 확인**하는 데 유용했음.

### 6. 현재 미해결 상태: 디스플레이 안정성

디스플레이 자체는 (정상 동작할 때는) 확인됐지만, 재업로드 후 깨진
화면/흰 화면/흐릿한 화면이 불규칙하게 나타나는 문제가 아직 미해결
상태입니다. Arduino 보드 교체, USB 포트 교체, FPC 커넥터 점검, 시야각
확인까지 다 해봤지만 모두 배제되었고, 쉴드 자체의 하드웨어 결함으로
추정됩니다(시간이 지나며 악화되는 것으로 보임). 화면이 이상하면 우선
전원을 뽑고 5~10분 정도 기다렸다가 다시 연결해보되, 그래도 안 되면
쉴드 하드웨어 문제로 보고 다른 쉴드로 교체 테스트가 필요합니다. 자세한
내용은 [`docs/known-issues.md`](docs/known-issues.md) 참고.

---

## English

This document keeps only what was **actually confirmed and verified
working** — failed or inconclusive attempts are intentionally left out.
See the linked docs for background on each item.

### 1. Repository setup

- Local git repo created; GitHub remote (`jongils/Arduino_ILI9341`,
  private) linked and pushed.
- Libraries installed (`arduino-cli lib install`):
  - `MCUFRIEND_kbv` — the main display driver for this project
  - `Adafruit GFX Library`
  - `Adafruit TouchScreen`

### 2. Hardware specification (confirmed)

- Board: Arduino UNO, `arduino:avr:uno`, connected at `/dev/ttyACM0`.
- Shield: 2.4" TFT LCD, **driver IC confirmed as ILI9341**
  (`MCUFRIEND_kbv::readID()` → `0x9341`).
- Interface: 8-bit parallel (not SPI), a direct plug-on shield for the
  UNO headers.
- Touch: 4-wire resistive, sharing pins with the LCD.
- microSD slot present (SPI, unused so far).
- Onboard 5V/3.3V level-shifting IC, panel model `QD243701` — confirmed
  via the manufacturer page:
  [lcdwiki.com/2.4inch_Arduino_Display](https://www.lcdwiki.com/2.4inch_Arduino_Display#Program_Download)
- Details: [`docs/hardware-spec.md`](docs/hardware-spec.md)

### 3. Verified pin map

Confirmed on the physical board with `MCUFRIEND_kbv`'s
`diagnose_Touchpins` example, and cross-checked against Adafruit's
official `tftpaint_shield` example (installed separately for
comparison) — both matched exactly.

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

### 4. Confirmed working

- **Display**: text output confirmed via
  `firmware/examples/hello_world_test`. `MCUFRIEND_kbv` correctly
  identifies and drives the ILI9341. `tft.readID()` was found to be
  unreliable, so the already-confirmed ID (`0x9341`) is now hardcoded
  instead — though overall display stability is still not fully
  resolved (see item 6 and
  [`docs/known-issues.md`](docs/known-issues.md)).
- **Touch input**: confirmed drawing via touch in
  `firmware/examples/paint_touch_demo`. Three fixes made this work:
  1. Using the verified touch pins from the table above (earlier
     documentation had assumed the wrong ones).
  2. Raising the pressure threshold from `~1000` to `4000` (measured
     real touches reaching up to `~3600`).
  3. Adding a `tft.reset()` call before `readID()`/`begin()` — this
     missing call appears to have been the actual root cause of touch
     not registering at all.
  - Coordinate calibration is still slightly off (needs tuning, not a
    failure — just unfinished polish).
- **Backlight**: confirmed always-on with the default wiring (tied to
  5V). Documented the hardware modification procedure for software
  ON/OFF (cut jumper + wire to A5) — see
  [`docs/ICD.md`](docs/ICD.md). The `backlightInit/On/Off/Toggle` code
  itself is written and drives pin A5 via `digitalWrite`.
- **Build/upload**: compiles and uploads cleanly with:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
```

### 5. Firmware layout

- `firmware/ili9341_shield/` — integrated starter firmware (display,
  touch, and backlight split into separate modules).
- `firmware/examples/hello_world_test/` — minimal display test
  (confirmed working).
- `firmware/examples/paint_touch_demo/` — touch paint demo (confirmed
  working; also the basis for the verified pin map).
- `firmware/examples/tftpaint_shield_adafruit/` — Adafruit's own
  original library example (reference only). It doesn't support this
  board's ILI9341 driver so it can't actually be used here, but it was
  useful for **independently confirming our verified pin map matches
  Adafruit's own shield pinout exactly**.

### 6. Current unresolved state: display stability

The display itself works when it's in a good state, but garbled/white/
hazy screens still appear unpredictably after re-flashing, and this
remains unresolved. The Arduino board, USB port, FPC connector, and
viewing angle have all been swapped/checked and ruled out — the leading
suspect is a hardware fault in the shield itself, which seems to be
getting worse over time. If the screen looks wrong, try disconnecting
power for 5-10 minutes first; if that no longer helps, treat it as a
shield hardware issue and test with a different shield. See
[`docs/known-issues.md`](docs/known-issues.md) for details.
