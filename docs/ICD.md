# 인터페이스 회로도 (ICD) / Interface Circuit Diagram (ICD)

## 한국어

Arduino UNO와 2.4인치 ILI9341 쉴드 간의 신호 레벨 연결입니다. 이 쉴드는
UNO 헤더에 직접 꽂는 방식으로, 아래 모든 신호는 UNO 자체 헤더 핀을 통해
전달되며 디스플레이/터치/SD용 별도 배선은 없습니다.

> LCD 제어/데이터 핀과 SD 핀은 이 쉴드 종류에 대한 문서와 `MCUFRIEND_kbv`
> 라이브러리의 목표 핀맵에서 가져온 것으로, 개별적으로 실측하지는
> 않았습니다. **터치 핀은 이 문서의 이전 버전에서 잘못되어 있었으며**
> (`XP=D8, YP=A3, XM=A2, YM=D9`로 가정했었음), 실제 보드에서
> `MCUFRIEND_kbv`의 `diagnose_Touchpins` 예제(풀업 저항을 테스트해 핀을
> 자동으로 탐지)를 실행해 이후 수정되었습니다. 아래 터치 행은 신뢰할 수
> 있지만, 다른 부분이 이상하게 동작한다면 멀티미터/실크스크린으로
> 다시 확인하세요.
>
> **화면 방향**: 실측 결과 가로(landscape, `MADCTL=0x28`, 320x240)가
> 실제 보드를 보는 방향과 일치합니다. **터치 좌표축**: 원시 X축은 화면의
> 세로 방향에, 원시 Y축은 화면의 가로 방향에 대응합니다(일반적으로
> 가정하는 것과 서로 바뀜) — 자세한 실측값은
> [`known-issues.md`](known-issues.md) 참고.

### 핀맵

| 기능 | 신호 | Arduino UNO 핀 |
|---|---|---|
| LCD 제어 | RESET | A4 |
| LCD 제어 | CS | A3 |
| LCD 제어 | RS / CD (데이터/명령) | A2 |
| LCD 제어 | WR | A1 |
| LCD 제어 | RD | A0 |
| LCD 데이터 버스 | D0 | D8 |
| LCD 데이터 버스 | D1 | D9 |
| LCD 데이터 버스 | D2 | D2 |
| LCD 데이터 버스 | D3 | D3 |
| LCD 데이터 버스 | D4 | D4 |
| LCD 데이터 버스 | D5 | D5 |
| LCD 데이터 버스 | D6 | D6 |
| LCD 데이터 버스 | D7 | D7 |
| 터치 (저항막) | XP | D6 (검증됨) |
| 터치 (저항막) | YP | A1 (검증됨) |
| 터치 (저항막) | XM | A2 (검증됨) |
| 터치 (저항막) | YM | D7 (검증됨) |
| microSD | CS | D10 (미검증 — 보드 실크스크린 확인 필요) |
| microSD | MOSI | D11 (하드웨어 SPI) |
| microSD | MISO | D12 (하드웨어 SPI) |
| microSD | SCK | D13 (하드웨어 SPI) |
| 백라이트 (LED) | LED+ | 쉴드에서 5V/3.3V에 직결, 기본적으로 MCU 핀 없음 |

터치 핀 XP/YM은 LCD 데이터 버스 라인 D6/D7과, YP/XM은 LCD 제어 라인
WR/RS와 같은 핀을 공유합니다. 이는 이런 종류의 쉴드에서 의도된 설계입니다:
같은 핀을 아날로그 입력으로 재사용해 터치를 읽은 뒤, 다시 LCD 버스
출력으로 복원합니다. **LCD 쓰기와 터치 패널 읽기를 동시에 할 수 없습니다.**

### 블록 다이어그램

```mermaid
graph LR
    subgraph UNO["Arduino UNO"]
        A0["A0 (RD)"]
        A1["A1 (WR / 터치 YP)"]
        A2["A2 (RS/CD / 터치 XM)"]
        A3["A3 (CS)"]
        A4["A4 (RESET)"]
        A5["A5 (여유 핀)"]
        D2_5["D2-D5 (LCD 버스)"]
        D6["D6 (LCD 버스 / 터치 XP)"]
        D7["D7 (LCD 버스 / 터치 YM)"]
        D8_9["D8-D9 (LCD 버스)"]
        D10_13["D10-D13 (SD: CS/MOSI/MISO/SCK)"]
    end

    subgraph SHIELD["2.4인치 ILI9341 쉴드 (UNO 헤더에 직결)"]
        LCD["ILI9341 패널\n8비트 병렬"]
        TOUCH["4선식 저항막 터치"]
        SD["microSD 슬롯"]
        LED["백라이트 LED"]
    end

    A0 --- LCD
    A1 --- LCD
    A2 --- LCD
    A3 --- LCD
    A4 --- LCD
    D2_5 --- LCD
    D6 --- LCD
    D7 --- LCD
    D8_9 --- LCD

    A1 -.공유.-> TOUCH
    A2 -.공유.-> TOUCH
    D6 -.공유.-> TOUCH
    D7 -.공유.-> TOUCH

    D10_13 --- SD

    PWR5V["UNO 5V 레일"] --> LED
    LED -. "하드웨어 개조: 점퍼 절단,\nA5로 배선" .-> A5
```

### 백라이트 ON/OFF 하드웨어 개조 (소프트웨어 제어에 필요)

기본적으로 `LED+`는 쉴드 PCB에서 5V(또는 3.3V) 레일에 직결되어 있어, 이
개조 없이는 Arduino에서 백라이트를 끌 방법이 전혀 없습니다(해당 회로에
MCU 핀이 전혀 물려 있지 않기 때문).

> **제조사 User Manual에서 확인된 근거**: 제조사가 제공하는 C51/STM32용
> 참고 코드에는 각각 `//sbit LCD_BL=P3^2;` (C51), `//#define LED 4`
> (STM32)처럼 백라이트 제어 신호가 **주석 처리**되어 있고, 주석에
> "제어가 필요 없으면 3.3V에 연결하라"고 명시되어 있습니다. 즉 이
> 쉴드는 설계상 백라이트를 MCU로 제어할 수 있는 옵션이 있지만, 우리가
> 실제 사용하는 UNO용 20핀 헤더에는 이 `LCD_BL` 신호가 아예 포함되어
> 있지 않습니다 — 즉 PCB 위 어딘가의 솔더 패드/점퍼로만 존재하며,
> 기본 연결 전압은 **3.3V일 가능성이 높습니다**(자료마다 5V로도
> 언급되므로 실제 배선은 실측 확인 필요).

1. UNO의 전원을 끄고 분리합니다.
2. 쉴드 PCB 뒷면에서 백라이트 LED 핀 근처의 솔더 점퍼 패드나 절단 가능한
   트레이스를 찾습니다(보통 `LED`, `BL`, `LITE` 등으로 실크스크린 표기되어
   있으나, 정확한 라벨/위치는 제조사마다 다릅니다 — 범용 사진은 없으니
   실제 보유한 보드를 직접 확인하세요).
3. `LED+`가 더 이상 5V에 직접 연결되지 않도록 트레이스/점퍼를 절단합니다.
4. `LED+`에서 예비 Arduino 핀으로 전선을 납땜합니다. `A5`를 권장합니다 —
   위 디스플레이/터치/SD 배선 이후 완전히 비어있는 유일한 핀입니다.
   (`D0`/`D1`도 비어있지만 USB 시리얼과 공유되므로, 런타임에 `Serial`을
   쓰지 않는 경우가 아니라면 피하세요.)
5. 펌웨어에서 그 핀을 `HIGH`로 구동하면 백라이트가 켜지고 `LOW`면
   꺼집니다(ON/OFF만 필요하면 일반 디지털 I/O 핀으로 충분 — PWM 불필요).
   이 프로젝트의 `firmware/ili9341_shield/backlight.h`가 이 용도로
   `BACKLIGHT_PIN`을 정의하고 있으니, 다른 핀으로 배선했다면 이 값을
   수정하세요.

이 개조를 하기 전까지는 보드에 전원이 들어와 있는 한 펌웨어 동작과 무관하게
백라이트가 항상 켜져 있습니다 — 이는 버그가 아니라 예상된 동작입니다.

---

## English

Signal-level interconnect between the Arduino UNO and the 2.4" ILI9341
shield. The shield is a direct plug-on shield: every signal below rides on
the UNO's own header pins, there is no loose wiring for display/touch/SD.

> LCD control/data pins and the SD pins are derived from documentation for
> this shield class and the `MCUFRIEND_kbv` library's target pinout, not
> individually measured. The **touch pins were wrong in an earlier version
> of this document** (assumed `XP=D8, YP=A3, XM=A2, YM=D9`) and have since
> been corrected by running `MCUFRIEND_kbv`'s `diagnose_Touchpins` example
> on the physical board, which auto-probes the pins by testing pull-up
> resistance. Trust the touch row below; still re-verify the rest with a
> multimeter/silkscreen if something else misbehaves.
>
> **Orientation**: measured directly - landscape (`MADCTL=0x28`, 320x240)
> matches how the physical board is actually viewed. **Touch axes**: raw
> X tracks the screen's vertical position and raw Y tracks the horizontal
> position (swapped from the usual assumption) - see
> [`known-issues.md`](known-issues.md) for the measured values.

### Pin map

| Function | Signal | Arduino UNO pin |
|---|---|---|
| LCD control | RESET | A4 |
| LCD control | CS | A3 |
| LCD control | RS / CD (data/command) | A2 |
| LCD control | WR | A1 |
| LCD control | RD | A0 |
| LCD data bus | D0 | D8 |
| LCD data bus | D1 | D9 |
| LCD data bus | D2 | D2 |
| LCD data bus | D3 | D3 |
| LCD data bus | D4 | D4 |
| LCD data bus | D5 | D5 |
| LCD data bus | D6 | D6 |
| LCD data bus | D7 | D7 |
| Touch (resistive) | XP | D6 (verified) |
| Touch (resistive) | YP | A1 (verified) |
| Touch (resistive) | XM | A2 (verified) |
| Touch (resistive) | YM | D7 (verified) |
| microSD | CS | D10 (unverified — check board silkscreen) |
| microSD | MOSI | D11 (hardware SPI) |
| microSD | MISO | D12 (hardware SPI) |
| microSD | SCK | D13 (hardware SPI) |
| Backlight (LED) | LED+ | tied to 5V/3.3V on the shield, no MCU pin by default |

Notice touch pins XP/YM alias LCD data-bus lines D6/D7, and YP/XM alias LCD
control lines WR/RS. This is intentional on this class of shield: the touch
panel is read by re-purposing those same pins as analog inputs, then
restoring them to LCD-bus outputs afterward. **The LCD cannot be written to
and the touch panel read at the same instant.**

### Block diagram

```mermaid
graph LR
    subgraph UNO["Arduino UNO"]
        A0["A0 (RD)"]
        A1["A1 (WR / touch YP)"]
        A2["A2 (RS/CD / touch XM)"]
        A3["A3 (CS)"]
        A4["A4 (RESET)"]
        A5["A5 (spare)"]
        D2_5["D2-D5 (LCD bus)"]
        D6["D6 (LCD bus / touch XP)"]
        D7["D7 (LCD bus / touch YM)"]
        D8_9["D8-D9 (LCD bus)"]
        D10_13["D10-D13 (SD: CS/MOSI/MISO/SCK)"]
    end

    subgraph SHIELD["2.4in ILI9341 Shield (stacks directly on UNO headers)"]
        LCD["ILI9341 panel\n8-bit parallel"]
        TOUCH["4-wire resistive touch"]
        SD["microSD slot"]
        LED["Backlight LED"]
    end

    A0 --- LCD
    A1 --- LCD
    A2 --- LCD
    A3 --- LCD
    A4 --- LCD
    D2_5 --- LCD
    D6 --- LCD
    D7 --- LCD
    D8_9 --- LCD

    A1 -.shared.-> TOUCH
    A2 -.shared.-> TOUCH
    D6 -.shared.-> TOUCH
    D7 -.shared.-> TOUCH

    D10_13 --- SD

    PWR5V["UNO 5V rail"] --> LED
    LED -. "hardware mod: cut jumper,\nwire to A5" .-> A5
```

### Backlight ON/OFF hardware modification (required for software control)

By default `LED+` is hard-wired to the 5V (or 3.3V) rail on the shield PCB —
there is no way to turn the backlight off from the Arduino without this
modification, since no MCU pin is in that circuit at all.

> **Confirmed from the manufacturer's User Manual**: the manufacturer's
> reference code for C51 and STM32 both have the backlight-control signal
> commented out - `//sbit LCD_BL=P3^2;` (C51) and `//#define LED 4`
> (STM32) - with a comment saying "if you do not need control, connect
> 3.3V". So this shield family is designed with an optional MCU-controlled
> backlight signal, but it isn't present on the 20-pin header we actually
> use for the UNO - it only exists as a solder pad/jumper somewhere on the
> PCB, and the default tie-off is most likely **3.3V** (some material also
> says 5V, so verify by measurement on the actual board).

1. Power off and disconnect the UNO.
2. Inspect the back of the shield PCB near the backlight LED pin for a
   solder-jumper pad or a cuttable trace (often silkscreened `LED`, `BL`, or
   `LITE`; exact label/location vary by manufacturer — there is no universal
   photo for this, inspect the specific board in hand).
3. Cut the trace/jumper so `LED+` is no longer connected to 5V directly.
4. Solder a wire from `LED+` to a spare Arduino pin. `A5` is recommended —
   it is the only fully free pin left after the display/touch/SD wiring
   above. (`D0`/`D1` are free but shared with USB serial; avoid unless you
   are not using `Serial` at runtime.)
5. In firmware, drive that pin `HIGH` to turn the backlight on and `LOW` to
   turn it off (a plain digital I/O pin is sufficient for ON/OFF — no PWM
   needed). This project's `firmware/ili9341_shield/backlight.h` defines
   `BACKLIGHT_PIN` for this purpose; update it if you wire to a different
   pin.

Until this modification is done, the backlight stays on whenever the board
is powered, regardless of what the firmware does — this is expected, not a
bug.
