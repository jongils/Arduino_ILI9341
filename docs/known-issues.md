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
전원을 완전히 분리하고 충분히 기다렸다가 다시 연결하는 것입니다 —
실측으로는 **약 5분 정도** 기다렸을 때 안정적으로 정상 화면이 나오는
것을 확인했습니다 (수십 초 정도로는 부족할 수 있습니다).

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
더 추가하는 데 시간을 낭비하지 말고 — **전원을 분리한 채 약 5분 정도
기다렸다가** 다시 연결하세요.

### LCD가 활성화된 상태에서 터치 입력이 감지되지 않음 (해결된 것으로 보임)

**상태:** 해결된 것으로 보임. 근본 원인은 `displayInit()`/`tft.begin()`
이전에 `tft.reset()`(하드웨어 리셋 핀 토글) 호출이 빠져있던 것으로
추정됩니다. 이 호출을 추가한 뒤 `firmware/examples/paint_touch_demo`에서
터치가 정상적으로 그림을 그리는 것을 확인했습니다(좌표 보정값은 아직
정밀하지 않음 — 아래 "남은 작업" 참고). `firmware/ili9341_shield`도 같은
`touch.cpp`/`display.cpp`를 사용하므로 동일하게 동작할 것으로 예상되지만,
디스플레이가 별도의 화면 깨짐 이슈(위 항목 참고)를 겪는 바람에 통합
펌웨어에서 백라이트 토글 버튼으로 독립적으로 재확인하지는 못했습니다.

#### 원래 증상 (해결 전)

`displayInit()`가 실행된 이후로는 `touchRead()`(`firmware/ili9341_shield/touch.cpp`)가
유효한 터치를 전혀 보고하지 않았습니다. 독립적으로 다음을 확인했습니다:

- LCD를 초기화하지 **않은** 상태에서 `Adafruit TouchScreen` 라이브러리로
  핀 `XP=6, YP=A1, XM=A2, YM=7`을 읽으면 정상 동작합니다: 대기 상태에서는
  압력값 `z=0`, 실제로 터치하면 `z`가 수백에서 수천 초반까지 나옵니다.
- `tft.begin()`을 호출한 뒤(이후 아무것도 그리지 않아도)에는, 압력 계산에
  사용되는 동일한 핀 읽기값이 터치 여부와 무관하게 `z=0`으로 나왔습니다(또는
  압력 계산에 필요한 중간 아날로그 읽기값이 `0`에 고정됨). 이는
  `Adafruit TouchScreen` 라이브러리와, 같은 압력 감지 기법을 직접 재구현한
  코드 양쪽에서 모두 확인됐습니다. **이 테스트들은 모두 `tft.reset()`을
  추가하기 전에 작성된 것으로, 지금 돌이켜보면 이게 원인이었을 가능성이
  높습니다.**

#### 당시 배제했던 원인 (참고용)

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

당시 세웠던 가설은 `MCUFRIEND_kbv`의 패널 초기화 과정에서 AVR 레벨의
상태가 바뀌어 `analogRead()`가 실제 핀 전압을 반영하지 못한다는
것이었는데, 결과적으로 이는 정확히 `tft.reset()`이 빠져서 패널이
깨끗한 초기 상태로 시작하지 못했기 때문이었을 가능성이 높습니다 —
즉 하드웨어 결함이 아니라 초기화 코드 누락이었던 것으로 보입니다.

#### 현재 펌웨어 상태 및 남은 작업

- `firmware/ili9341_shield/touch.cpp`와 `firmware/examples/paint_touch_demo`
  모두 검증된 핀맵, 압력 임계값, 그리고 `tft.reset()` 호출을 포함하고
  있습니다.
- **좌표 보정이 아직 정밀하지 않습니다** — 터치는 되지만 누른 위치와
  실제로 그려지는 위치가 조금 어긋납니다. `touch.cpp`/`paint_touch_demo.ino`의
  `TS_MINX/TS_MAXX/TS_MINY/TS_MAXY`(원시 ADC 보정값)를 이 보드에 맞게
  다시 측정해서 조정하면 해결될 것으로 보이는, 일반적인 저항막 터치
  보정 작업입니다.
- `firmware/ili9341_shield`의 백라이트 토글 버튼은 같은 터치 코드를
  쓰므로 정상 동작할 것으로 예상되지만, 별도의 화면 깨짐 이슈(위 항목)
  때문에 아직 독립적으로 재확인하지 못했습니다 — 화면이 정상일 때
  다시 확인이 필요합니다.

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
completely and waiting long enough before reconnecting — empirically,
waiting **around 5 minutes** reliably brought the display back; shorter
waits (tens of seconds) were not always enough.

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
re-uploading or adding more reset calls - disconnect power and wait
**around 5 minutes** (not just a quick unplug/replug) before
reconnecting.

### Touch input did not register while the LCD is active (appears resolved)

**Status:** appears resolved. The root cause was most likely a missing
`tft.reset()` call before `displayInit()`/`tft.begin()`. After adding
that call, touch was confirmed working (drawing responded to touch) in
`firmware/examples/paint_touch_demo` — coordinate calibration still
needs tuning, see "Current firmware status and remaining work" below.
`firmware/ili9341_shield` uses the same `touch.cpp`/`display.cpp` and
should behave the same way, but a separate display-corruption issue (see
above) got in the way of independently re-confirming it via the
integrated firmware's backlight toggle button.

#### Original symptom (before the fix)

`touchRead()` (in `firmware/ili9341_shield/touch.cpp`) never reported a
valid touch once `displayInit()` had run. Verified independently:

- With the LCD **not** initialized, reading the touch panel with the
  `Adafruit TouchScreen` library at pins `XP=6, YP=A1, XM=A2, YM=7` works
  correctly: idle pressure reads `z=0`, and a real touch reads `z` in the
  hundreds to low thousands.
- After `tft.begin()` is called (even with no further drawing), the same
  pin reads for the pressure calculation return `z=0` (or the intermediate
  analog reads code needs are stuck at `0`) regardless of touching the
  panel, using both the `Adafruit TouchScreen` library and a manual
  reimplementation of the same pressure-sensing technique. **All of this
  testing was done before `tft.reset()` was added, which in hindsight was
  likely the actual cause.**

#### What was ruled out at the time (for reference)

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

The hypothesis at the time was that something in `MCUFRIEND_kbv`'s panel
initialization changed AVR-level state so that `analogRead()` stopped
reflecting the true pin voltage. In hindsight, this was most likely just
the panel not starting from a clean state because `tft.reset()` was
missing — i.e. a missing initialization call, not a hardware defect.

#### Current firmware status and remaining work

- Both `firmware/ili9341_shield/touch.cpp` and
  `firmware/examples/paint_touch_demo` now include the verified pin map,
  pressure threshold, and the `tft.reset()` call.
- **Coordinate calibration still needs tuning** — touch registers, but
  the drawn point is a bit off from where you actually press. This is an
  ordinary resistive-touch calibration task: re-measure and adjust
  `TS_MINX`/`TS_MAXX`/`TS_MINY`/`TS_MAXY` (the raw ADC calibration
  constants) in `touch.cpp`/`paint_touch_demo.ino` for this specific
  panel.
- The backlight toggle button in `firmware/ili9341_shield` uses the same
  touch code and should work, but hasn't been independently re-confirmed
  yet because of the separate display-corruption issue above — retest
  once the display is in a known-good state.
