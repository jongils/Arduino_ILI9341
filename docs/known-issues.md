# 알려진 문제 / Known Issues

## 한국어

### 재업로드 후 화면이 깨짐 - 단순 리셋이 아니라 오래 전원을 꺼야 해결됨

**상태:** 수동 전원 재인가로 우회 가능; 우리가 확인한 바로는 펌웨어로는
고칠 수 없음.

#### 증상

새 스케치를 업로드한 뒤(특정 스케치 하나가 아니라 여러 스케치에서
재현됨), 패널이 가끔 예상한 화면 대신 깨진 텍스트/여분의 줄을 표시하며
켜집니다. `avrdude`로 다시 업로드해도 고쳐지지 않습니다. USB 케이블을
빠르게 뽑았다 꽂아도 안정적으로 고쳐지지 않습니다. **효과가 있는 것**은
오랜 시간(수십 초) 전원을 완전히 분리했다가 다시 연결하는 것입니다.

#### 시도한 것

- `displayInit()` 시작 부분, `readID()`/`begin()` 이전에 명시적으로
  `tft.reset()` 호출(패널의 하드웨어 RESET 라인 `A4`를 토글)을
  추가했습니다. `avrdude`의 업로드 시 리셋은 ATmega328P만 리셋하고 LCD
  컨트롤러는 리셋하지 않는다는 가설에서였습니다. 이것으로는 **해결되지
  않았습니다** — 리셋 호출을 포함해도 단순 재업로드 후 화면 깨짐이
  여전히 발생했습니다.
- `MCUFRIEND_kbv::reset()`이 이미 리셋 펄스를 유지하고 진행 전에
  대기(약 50~100ms)한다는 것을 확인했습니다. 즉 리셋 펄스 자체가 너무
  짧은 건 아니었습니다.

#### 유력한 가설 (미확인)

*로직 레벨* 리셋(RESET 핀, 또는 `avrdude`가 트리거하는 ATmega 리셋)으로는
해결되지 않지만 전원을 한동안 완전히 제거하면 해결된다는 점에서, 이는
디지털 문제가 아니라 아날로그/전원단 문제로 보입니다 — 예를 들어 패널
내부의 바이어스/부스트 회로(저가형 TFT 패널에서 LCD 글라스 구동 전압이나
백라이트 부스트를 만드는 데 흔히 쓰임)에 전원을 공급하는 벌크 커패시터가
완전히 방전되어야 패널 자체의 전원 인가 시퀀스가 제대로 동작하는 것일 수
있습니다. RESET 핀은 디지털 레지스터 상태만 리셋할 뿐, 그런 종류의
아날로그 전원단은 건드리지 못합니다. 이는 소프트웨어만으로는 재업로드 후
깨끗한 재초기화를 확실하게 강제할 수 없고, 전원을 제거해야만 해결된다는
것을 의미합니다.

#### 실용적인 결론

새 펌웨어를 올린 뒤 화면이 이상하게 나온다면, 재업로드나 리셋 호출을
더 추가하는 데 시간을 낭비하지 말고 — 잠깐이 아니라 충분히 오랫동안
전원을 분리했다가 다시 연결하세요.

### LCD가 활성화된 상태에서 터치 입력이 감지되지 않음

**상태:** 미해결, 보류. 디스플레이와 백라이트 ON/OFF는 정상 동작하지만,
현재 통합 펌웨어에서 터치 입력은 동작하지 않습니다.

#### 증상

`displayInit()`가 실행된 이후로는 `touchRead()`(`firmware/ili9341_shield/touch.cpp`)가
유효한 터치를 전혀 보고하지 않습니다. 독립적으로 다음을 확인했습니다:

- LCD를 초기화하지 **않은** 상태에서 `Adafruit TouchScreen` 라이브러리로
  핀 `XP=6, YP=A1, XM=A2, YM=7`을 읽으면 정상 동작합니다: 대기 상태에서는
  압력값 `z=0`, 실제로 터치하면 `z`가 수백에서 수천 초반까지 나옵니다.
- `tft.begin()`을 호출한 뒤(이후 아무것도 그리지 않아도)에는, 압력 계산에
  사용되는 동일한 핀 읽기값이 터치 여부와 무관하게 `z=0`으로 나옵니다(또는
  압력 계산에 필요한 중간 아날로그 읽기값이 `0`에 고정됨). 이는
  `Adafruit TouchScreen` 라이브러리와, 같은 압력 감지 기법을 직접 재구현한
  코드 양쪽에서 모두 확인됐습니다.

#### 배제한 원인

- **핀 배선이 틀림.** `MCUFRIEND_kbv`의 `diagnose_Touchpins` 예제로 핀
  페어링(`A1`/`D7`, `A2`/`D6`)을 확인했으며, 이는 설치된 `MCUFRIEND_kbv`
  라이브러리 자체 문서(`extras/mcufriend_how_to.txt`: "이런 Mcufriend
  스타일 쉴드는 보통 A1, 7, A2, 6에 저항막 터치스크린이 있다")와도
  일치합니다.
- **압력 임계값이 틀림.** LCD를 아직 초기화하지 않은 상태에서 실제 터치가
  최대 약 3600까지 나오는 것을 측정한 뒤, 흔히 쓰이는 상한값 `~1000`에서
  `4000`으로 올렸습니다; 이것만으로는 `begin()` 이후의 문제를 해결하지
  못했습니다.
- **ADC 안정화 시간.** `pinMode(..., INPUT)`과 `analogRead()` 사이의
  지연시간을 2ms에서 300ms까지 늘려봐도 차이가 없었습니다 — 값이
  서서히 안정되는 게 아니라 완전히 `0`으로 고정되어 있었습니다.
- **어느 물리 핀이 "XM"이고 어느 게 "YP"인지.** 핀 역할 라벨을
  바꿔보았지만(`XM=A2, YP=A1` 대신 `XM=A1, YP=A2` 시도 — 둘 다 이 쉴드
  계열의 일반적인 구성으로 문서화되어 있음) 확실한 해결책이 되지
  못했습니다.
- **순수한 전기적/배선 결함.** 보드가 터치 읽기 코드가 사용하는 정확히
  같은 핀 구성으로 동작하는 상태에서 `A2` 핀을 멀티미터로 직접 측정한
  결과, 예상대로 동작했습니다: 누르지 않으면 약 0V, 누르면 약 1.3V.
  신호는 핀에 실제로 존재하지만, 이 상황에서 `analogRead()`가 이를
  반영하지 못하고 있습니다.

#### 유력한 가설 (미확인)

`MCUFRIEND_kbv`의 패널 초기화(`tft.begin()`) 과정에서 AVR 레벨의 상태 —
레지스터, 타이밍 가정, 또는 공유되는 `PORTC`/ADC 서브시스템의 다른 핀
상태 — 가 바뀌어서, 실제 핀 전압은 외부 계측기로 정상 확인되는데도 이
애플리케이션에서만 `analogRead()`가 이를 반영하지 못하게 되는 것으로
보입니다. 근본 원인은 찾지 못했습니다; 더 좁히려면 오실로스코프로 신호를
직접 확인(AVR 쪽 샘플링 문제인지 확인)하거나, 쉴드의 회로도/PCB를
확인(제어 라인에 버퍼나 레벨시프터 IC가 있는지 배제)해야 할 것입니다.

라이브러리 제작자가 만든 공식 보정 도구
(`MCUFRIEND_kbv/examples/TouchScreen_Calibr_native`, LCD가 활성화된
상태와 공존하도록 만들어진 패치된 `TouchScreen_kbv` 클래스를 포함)도 더
신뢰할 수 있는 진단 수단으로 시도해봤지만, 이 보드에서는 화면이
깨져버려서 결론을 낼 만큼 진행하지 못했습니다.

#### 현재 펌웨어 동작

`firmware/ili9341_shield/touch.cpp`에는 위에서 설명한 핀맵과 압력 임계값
수정 사항이 그대로 남아있습니다(원래 가정보다 개선된 것은 맞지만, 그것만
으로는 충분하지 않습니다). 이 문제가 해결되기 전까지는 화면에 그려지는
백라이트 토글 버튼이 터치에 반응하지 않습니다 — 터치가 고쳐지기 전에
백라이트 ON/OFF가 필요하다면, 당분간은 다른 방법(예: 임시로 하드코딩된
호출, 또는 예비 핀에 연결한 물리 버튼)으로 트리거해야 합니다.

#### 제안하는 다음 단계 (아직 시도 안 함)

- 쉴드의 앞/뒷면을 촬영해서 Arduino 헤더와 LCD/터치 커넥터 사이에
  로직 레벨 시프터/버퍼 IC(흔히 74HC245/74LVC245 계열의 20핀 부품)가
  있는지 확인.
- 정확한 쉴드 제품/모델을 확인해서 회로도를 찾기.
- `analogRead()` 호출 중에 오실로스코프로 `A2`/`XM` 라인을 직접
  프로빙(ADC 변환 구간을 로직 애널라이저로 캡처)해서, AVR이 실제로
  멀티미터가 보는 것과 다른 핀 상태를 샘플링하고 있는지 확인.

---

## English

### Display can come up garbled after re-flashing - needs a long power-off, not just a reset

**Status:** works around with a manual power cycle; not fixable from
firmware as far as we could tell.

#### Symptom

After uploading a new sketch (this reproduced with several different
sketches, not just one), the panel sometimes comes up showing garbled
text/extra lines instead of the expected screen. Re-uploading again over
`avrdude` does not fix it. A quick unplug/replug of the USB cable does
not reliably fix it either. What **does** fix it is disconnecting power
for an extended period (tens of seconds), then reconnecting.

#### What was tried

- Added an explicit `tft.reset()` call (which toggles the panel's
  hardware RESET line, `A4`) at the start of `displayInit()` before
  `readID()`/`begin()`, on the theory that `avrdude`'s upload-time reset
  only resets the ATmega328P, not the LCD controller. This did **not**
  fix it — the garbled screen still occurred after a plain re-upload,
  reset-call included.
- Confirmed `MCUFRIEND_kbv::reset()` already holds the reset pulse and
  waits (~50-100ms) before proceeding, i.e. the reset pulse itself is
  not too short.

#### Leading hypothesis (unconfirmed)

Since a *logic-level* reset (the RESET pin, or the ATmega reset that
`avrdude` triggers) doesn't fix it, but fully removing power for a while
does, this looks like an analog/power-rail issue rather than a digital
one - e.g. a bulk capacitor feeding the panel's internal bias/boost
circuitry (common on cheap TFT panels for generating the LCD glass drive
voltage or backlight boost) that needs to fully discharge before the
panel's own power-on sequence behaves correctly. The RESET pin only
resets digital register state, not that kind of analog supply. This
would mean firmware cannot reliably force a clean re-init after a
software-only reset; only removing power resolves it.

#### Practical takeaway

If the screen looks wrong after flashing new firmware, don't waste time
re-uploading or adding more reset calls - disconnect power for a good
while (not just a quick unplug/replug) and reconnect.

### Touch input does not register while the LCD is active

**Status:** unresolved, deferred. Display and backlight ON/OFF work
normally; touch input does not currently work on the integrated firmware.

#### Symptom

`touchRead()` (in `firmware/ili9341_shield/touch.cpp`) never reports a
valid touch once `displayInit()` has run. Verified independently:

- With the LCD **not** initialized, reading the touch panel with the
  `Adafruit TouchScreen` library at pins `XP=6, YP=A1, XM=A2, YM=7` works
  correctly: idle pressure reads `z=0`, and a real touch reads `z` in the
  hundreds to low thousands.
- After `tft.begin()` is called (even with no further drawing), the same
  pin reads for the pressure calculation return `z=0` (or the intermediate
  analog reads code needs are stuck at `0`) regardless of touching the
  panel, using both the `Adafruit TouchScreen` library and a manual
  reimplementation of the same pressure-sensing technique.

#### What was ruled out

- **Wrong pins.** `MCUFRIEND_kbv`'s `diagnose_Touchpins` example confirmed
  the pin pairing (`A1`/`D7` and `A2`/`D6`); this matches the library's own
  documentation for this shield family (see `extras/mcufriend_how_to.txt`
  in the installed `MCUFRIEND_kbv` library: "these Mcufriend-style shields
  tend to have a resistive TouchScreen on A1, 7, A2, 6").
- **Wrong pressure threshold.** Raised from the commonly-cited `~1000`
  ceiling to `4000` after measuring real touches reaching up to `~3600`
  with the LCD *not* yet initialized; this alone did not fix the
  post-`begin()` case.
- **ADC settling time.** Increasing the delay between `pinMode(..., INPUT)`
  and `analogRead()` from 2ms up to 300ms made no difference — the reading
  was hard-`0`, not a slowly-settling value.
- **Which physical pin is "XM" vs "YP".** Swapping the pin-role labels
  (trying `XM=A1, YP=A2` instead of `XM=A2, YP=A1` — both are documented as
  common configurations for this shield family) did not produce a reliable
  fix either.
- **A pure electrical/wiring fault.** A multimeter directly on the `A2`
  pin (while the board ran the exact pin configuration the touch read
  code uses) showed the expected behavior: ~0V untouched, ~1.3V when
  pressed. The signal is present on the pin; `analogRead()` in this
  context is not reflecting it.

#### Leading hypothesis (unconfirmed)

Something in `MCUFRIEND_kbv`'s panel initialization (`tft.begin()`)
changes AVR-level state — a register, timing assumption, or pin state
elsewhere on the shared `PORTC`/ADC subsystem — that causes
`analogRead()` specifically for this application to stop reflecting the
true pin voltage, even though the voltage itself is verified correct with
external instrumentation. This was not root-caused; it would need an
oscilloscope on the signal (to see if it's an AVR-side sampling problem)
and/or a look at the shield's schematic/PCB (to rule out a buffer or
level-shifter IC on the control lines) to pin down further.

The library's own official calibration tool
(`MCUFRIEND_kbv/examples/TouchScreen_Calibr_native`, which ships a patched
`TouchScreen_kbv` class meant to coexist with an active LCD) was tried as
a more authoritative diagnostic, but produced a corrupted/garbled display
on this board and did not get far enough to give a conclusive answer.

#### Current firmware behavior

`firmware/ili9341_shield/touch.cpp` still contains the pin map and
pressure-threshold fixes described above (they are correct improvements
over the original assumptions, just not sufficient on their own). The
backlight toggle button drawn on screen will not respond to touch until
this is resolved — for now, backlight ON/OFF would need to be triggered
some other way (e.g. temporarily via a hardcoded call, or a physical
button wired to a spare pin) if needed before touch is fixed.

#### Suggested next steps (not yet attempted)

- Photograph the shield's front and back and check for a logic-level
  shifter/buffer IC (commonly a 20-pin part like a 74HC245/74LVC245
  family chip) between the Arduino header and the LCD/touch connector.
- Identify the exact shield product/model to find its schematic.
- Probe the `A2`/`XM` line with an oscilloscope during an `analogRead()`
  call (a logic analyzer capturing the ADC conversion window) to see
  whether the AVR is actually sampling a different pin state than a
  multimeter sees.
