# 하드웨어 사양 / Hardware Specification

## 한국어

### Arduino UNO

| 항목 | 값 |
|---|---|
| MCU | ATmega328P |
| 로직 전압 | 5V |
| Flash / SRAM / EEPROM | 32KB / 2KB / 1KB |
| FQBN | `arduino:avr:uno` |
| 연결 | USB, 이 호스트에서는 `/dev/ttyACM0`로 인식됨 |
| 전원 | USB 5V (쉴드에도 함께 전원 공급) |

### TFT LCD 쉴드

일반적인 2.4인치 "MCUFRIEND 스타일" UNO 쉴드입니다. UNO의 디지털/아날로그
헤더에 직접 꽂는 방식으로, 디스플레이/터치용 별도 배선이 필요 없습니다.

| 항목 | 값 |
|---|---|
| 드라이버 IC | ILI9341 (`MCUFRIEND_kbv::readID()`로 런타임에 자동 감지; 이 보드의 일부 클론은 ST7789V 등 다른 ID를 반환하므로 펌웨어에 ID를 하드코딩하지 않음) |
| 해상도 | 240 x 320 |
| 인터페이스 | 8비트 병렬(Intel 8080 방식), SPI 아님 |
| 터치 패널 | 4선식 저항막, 공유 아날로그 핀으로 읽음 (XPT2046 같은 별도 SPI 터치 컨트롤러 아님) |
| 저장장치 | microSD 슬롯, SPI (UNO의 하드웨어 SPI 버스 사용) |
| 백라이트 | LED 백라이트가 쉴드에서 기본적으로 5V/3.3V에 직결 — MCU 제어 핀 없음. 소프트웨어 ON/OFF를 하려면 하드웨어 개조 필요 (`ICD.md` 참고) |
| 레벨시프터 | 온보드 5V/3.3V 레벨시프팅 IC 탑재 (제조사 페이지에서 확인) |
| 패널 모델 | QD243701 (37핀) |

제조사 페이지: [lcdwiki.com/2.4inch_Arduino_Display](https://www.lcdwiki.com/2.4inch_Arduino_Display#Program_Download) —
데이터시트와 Altium 회로도 라이브러리 링크 포함. 화면 흐릿함/색상 문제에
대한 조사와 결론은 [`known-issues.md`](known-issues.md) 참고.

### 알려진 제약: 핀 공유

터치 패널의 4개 아날로그 라인은 물리적으로 LCD의 데이터/제어 라인과 동일한
배선입니다(이런 유형의 저항막 터치 쉴드에서는 표준적인 방식). LCD 구동과
터치 패널 읽기를 동시에 할 수 없습니다 — 펌웨어는 터치 읽기를 마친 뒤(그리고
LCD 드라이버가 기대하는 핀 모드로 복원한 뒤) 다음 LCD 쓰기를 수행해야 합니다.

### 핀 검증에 대한 참고사항

LCD 제어/데이터 핀맵은 두 개의 독립적인 출처(이 쉴드 종류에 대한 배선
문서, 그리고 정확히 이 쉴드 계열 전용으로 만들어진 `MCUFRIEND_kbv`
라이브러리)를 대조해 정확히 일치함을 확인했으며, 이 실제 보드에서
개별적으로 실측하지는 않았습니다.

터치 패널 핀은 처음에 같은 출처에서 가정했으나 이 실제 보드에서는
**틀린 것**으로 판명되었습니다(터치가 전혀 반응하지 않음). `MCUFRIEND_kbv`에
내장된 `diagnose_Touchpins` 예제(풀업 저항을 테스트해 핀을 자동으로
탐지)를 실행해 수정했습니다 — 검증된 값과 이에 따른 코드 변경 사항은
`ICD.md`를 참고하세요. 디스플레이나 백라이트가 예상과 다르게 동작한다면,
문서만 믿지 말고 같은 방식으로 해당 핀들을 다시 확인하세요.

---

## English

### Arduino UNO

| Item | Value |
|---|---|
| MCU | ATmega328P |
| Logic level | 5V |
| Flash / SRAM / EEPROM | 32KB / 2KB / 1KB |
| FQBN | `arduino:avr:uno` |
| Connection | USB, appears as `/dev/ttyACM0` on this host |
| Power | USB 5V (also powers the shield) |

### TFT LCD Shield

Generic 2.4" "MCUFRIEND-style" UNO shield. Plugs directly onto the UNO's
digital and analog headers — no loose wiring required for display/touch.

| Item | Value |
|---|---|
| Driver IC | ILI9341 (auto-detected at runtime via `MCUFRIEND_kbv::readID()`; some clones of this board ship with ST7789V or other IDs, so the ID is not hardcoded in firmware) |
| Resolution | 240 x 320 |
| Interface | 8-bit parallel (Intel 8080-style), not SPI |
| Touch panel | 4-wire resistive, read via shared analog pins (not a separate SPI touch controller such as XPT2046) |
| Storage | microSD slot, SPI (uses the UNO's hardware SPI bus) |
| Backlight | LED backlight wired directly to 5V/3.3V on the shield by default — no MCU-controlled pin. Software ON/OFF requires a hardware modification (see `ICD.md`) |
| Level shifter | Onboard 5V/3.3V level-shifting IC present (confirmed on the manufacturer page) |
| Panel model | QD243701 (37-pin) |

Manufacturer page: [lcdwiki.com/2.4inch_Arduino_Display](https://www.lcdwiki.com/2.4inch_Arduino_Display#Program_Download) —
links a datasheet and an Altium schematic library. See
[`known-issues.md`](known-issues.md) for the investigation and
conclusion around the display haziness/color issue.

### Known constraint: shared pins

The touch panel's four analog lines are physically the same wires as the
LCD's data/control lines (this is standard for resistive-film touch shields
of this type). The LCD cannot be driven and the touch panel read at the same
instant — firmware must finish a touch read (and restore the pin modes the
LCD driver expects) before issuing the next LCD write.

### Note on pin verification

The LCD control/data pin map was cross-checked against two independent
sources (a wiring writeup for this shield class, and the `MCUFRIEND_kbv`
library, which is purpose-built for this exact shield family) and matched
exactly; it has not been individually measured on this physical board.

The touch panel pins were initially assumed from the same sources and
turned out to be **wrong** for this physical board (touch did not respond
at all). They were corrected by running `MCUFRIEND_kbv`'s built-in
`diagnose_Touchpins` example, which auto-probes the pins by testing pull-up
resistance — see `ICD.md` for the verified values and the resulting code
changes. If the display or backlight behaves unexpectedly, re-check those
pins the same way rather than trusting documentation alone.
