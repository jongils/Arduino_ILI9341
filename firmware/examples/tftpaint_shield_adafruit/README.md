# tftpaint_shield (Adafruit 원본) / tftpaint_shield (Adafruit original)

## 한국어

`Adafruit TFTLCD Library`(v1.0.4)에 포함된 `tftpaint_shield` 예제를
그대로 복사한 것입니다 (`arduino-cli lib install "Adafruit TFTLCD Library"`
로 설치 후 `examples/tftpaint_shield/tftpaint_shield.ino`에서 복사).

**이 보드에서는 작동하지 않습니다.** 이 예제는 `0x9325`, `0x9328`,
`0x7575` 드라이버 칩만 인식하며, 이 프로젝트가 사용하는 실제 드라이버인
ILI9341(`0x9341`)은 지원하지 않습니다 — 화면이 흰색으로만 나옵니다.
이 프로젝트에서 실제로 동작하는 페인트 데모는
[`firmware/examples/paint_touch_demo`](../paint_touch_demo)이며,
`MCUFRIEND_kbv` 라이브러리로 ILI9341을 포함한 다양한 클론 드라이버를
지원합니다.

이 파일을 컴파일하려면 `Adafruit_TFTLCD.h`에서
`USE_ADAFRUIT_SHIELD_PINOUT`을 활성화해야 합니다(라이브러리 자체의
주석에 설명되어 있음).

### 동작 로직 (참고용)

1. `setup()`: 드라이버 ID를 확인합니다. 지원하지 않는 ID면 여기서 끝납니다. 지원하면 상단에 40px 색상 칸 6개를 그립니다.
2. `loop()`: 압력이 10~1000 사이인 터치를 처리합니다.
3. 상단 칸을 누르면 색을 바꾸고 흰 테두리를 옮깁니다.
4. 그 아래를 누르면 반지름 4px 점을 찍습니다.
5. 터치 원시값이 아래쪽 끝을 벗어나면 캔버스를 지웁니다.

## English

A verbatim copy of the `tftpaint_shield` example bundled with the
`Adafruit TFTLCD Library` (v1.0.4), installed via
`arduino-cli lib install "Adafruit TFTLCD Library"` and copied from
`examples/tftpaint_shield/tftpaint_shield.ino`.

**This does not work on this board.** The example only recognizes driver
IDs `0x9325`, `0x9328`, and `0x7575` — not the ILI9341 (`0x9341`) this
project's actual shield uses — so the screen just comes up white. The
working paint demo for this project is
[`firmware/examples/paint_touch_demo`](../paint_touch_demo), which uses
the `MCUFRIEND_kbv` library that supports ILI9341 and many other clone
driver chips.

To compile this file, `USE_ADAFRUIT_SHIELD_PINOUT` must be enabled in
`Adafruit_TFTLCD.h` (as documented in the library's own comments).
