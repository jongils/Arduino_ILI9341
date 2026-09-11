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

- 디스플레이: **원인 확정** — `MCUFRIEND_kbv` 라이브러리의 버스 쓰기
  타이밍이 이 정확한 패널(QD243701)에 맞지 않아 대량 연속 쓰기 시
  화면이 깨지거나 흐릿해짐. 쉴드/패널 자체는 정상임을 제조사 공식
  예제로 확인함. **`firmware/` 쪽은 아직 라이브러리 교체가 반영되지
  않은 상태** — `docs/known-issues.md`의 "최종 해결책" 참고.
- 백라이트 ON/OFF (하드웨어 개조 후): 정상 동작 (디스플레이가 정상일 때
  기준)
- 터치 입력: 정상 동작 확인됨 (`tft.reset()` 추가 + ID 하드코딩으로
  개선); 좌표 보정은 아직 조정 필요 — `docs/known-issues.md` 참고

### 하드웨어

- 보드: Arduino UNO (`arduino:avr:uno`), `/dev/ttyACM0`로 연결됨
- 쉴드: 2.4인치 TFT LCD, ILI9341 드라이버(MCUFRIEND 호환 클론), 8비트 병렬
  버스, 4선식 저항막 터치, microSD 슬롯
- 백라이트는 기본적으로 5V에 직결되어 있습니다(항상 켜짐). 소프트웨어 ON/OFF
  제어를 하려면 하드웨어 개조가 필요합니다 — `docs/ICD.md` 참고.

### 라이브러리

`arduino-cli`로 설치:

```sh
arduino-cli lib install "MCUFRIEND_kbv" "Adafruit GFX Library" "Adafruit TouchScreen"
```

### 구성

- `firmware/examples/` — 브링업 단계에서 핀맵을 검증하는 데 쓰인 최소 참고
  스케치(디스플레이 전용 테스트, 터치 페인트 데모)
- `firmware/ili9341_shield/` — 통합 시작 펌웨어(디스플레이 데모, 백라이트
  ON/OFF, 터치 입력)
- `docs/` — 하드웨어 사양 및 인터페이스/핀 문서

### 빌드 & 업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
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

- Display: **root cause confirmed** — `MCUFRIEND_kbv`'s bus write timing
  doesn't suit this exact panel (QD243701), causing garbled/hazy screens
  during sustained bulk writes. Confirmed the shield/panel itself is
  fine using the manufacturer's own example. **The firmware in this repo
  hasn't been migrated to the fixed library yet** — see "Final fix" in
  `docs/known-issues.md`.
- Backlight ON/OFF (post hardware-mod): working (when the display is in
  a good state)
- Touch input: confirmed working (`tft.reset()` plus hardcoding the
  driver ID helped); coordinate calibration still needs tuning — see
  `docs/known-issues.md`

### Hardware

- Board: Arduino UNO (`arduino:avr:uno`), connected at `/dev/ttyACM0`
- Shield: 2.4" TFT LCD, ILI9341 driver (MCUFRIEND-compatible clone), 8-bit
  parallel bus, 4-wire resistive touch, microSD slot
- Backlight is wired directly to 5V by default (always on). Software ON/OFF
  control requires a hardware modification — see `docs/ICD.md`.

### Libraries

Install with `arduino-cli`:

```sh
arduino-cli lib install "MCUFRIEND_kbv" "Adafruit GFX Library" "Adafruit TouchScreen"
```

### Layout

- `firmware/examples/` — minimal reference sketches (display-only test, and a
  touch paint demo) used to validate the pin map during bring-up
- `firmware/ili9341_shield/` — the integrated starter firmware (display demo,
  backlight ON/OFF, touch input)
- `docs/` — hardware spec and interface/pin documentation

### Build & upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```
