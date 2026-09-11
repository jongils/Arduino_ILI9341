# 알려진 문제 / Known Issues

## 한국어

### 재업로드 후 화면이 깨짐/흐릿함/흰색으로 나옴 - 쉴드 하드웨어 결함으로 추정 (미해결)

**상태:** 미해결. 소프트웨어로 시도할 수 있는 방법은 다 시도했고, 남은
가능성은 쉴드 자체의 하드웨어 결함(그리고 시간이 지나며 악화되는 것으로
보임)입니다. 아래에 증상 3가지 변형, 시도한 것, 그리고 최종적으로 배제한
원인들을 정리합니다.

#### 증상 정의 (3가지 변형)

같은 근본 원인에서 비롯된 것으로 보이는 서로 다른 겉보기 증상이 관찰
되었습니다:

1. **깨진 화면**: 알아볼 수 없는 문자/줄이 표시됨.
2. **완전한 흰 화면**: 배경도 내용도 구분 없이 전체가 흰색 (백라이트는
   켜져 있음). 이는 `readID()`가 드라이버 인식에 실패해서 초기화 명령이
   아예 전달되지 않았을 때의 증상과 일치함 (아래 참고).
3. **흰 배경 + 흐릿한 블록**: 전체적으로 흰 배경이지만, 그 뒤로 텍스트로
   읽히지는 않는 흐릿한 블록 형태가 보임. 일부 초기화/그리기 명령은
   전달됐지만 나머지가 손상된 것으로 보이는 상태.

정상 상태는 검정 배경에 흰색 글자/도형이 또렷하게 나오는 것입니다.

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
- **`readID()`가 신뢰할 수 없다는 것을 발견**: `readID()`는 8비트 버스를
  통해 LCD에서 값을 읽어오는 동작인데, 이 읽기 동작 자체가 불안정해서
  가끔 잘못된 ID(또는 인식 불가 값)를 반환하는 것을 확인했습니다. 이미
  확인된 ID(`0x9341`)를 `tft.readID()` 대신 코드에 직접 하드코딩하니 —
  일부 경우에는(예: 가장 단순한 `hello_world_test`) 문제가 해결되어
  선명하게 나왔습니다. 하지만 그림을 더 많이 그리는 스케치
  (`paint_touch_demo`, `ili9341_shield`)에서는 ID를 하드코딩해도 흐릿한
  증상이 계속 재발했습니다 — 즉 `readID()` 불안정성은 실제 문제였지만
  유일한 원인은 아니었습니다.
- 같은 코드(`hello_world_test`, ID 하드코딩됨)를 전원 차단 없이 연속으로
  재업로드했을 때 **한 번은 정상, 다음번엔 비정상**으로 나온 것을
  확인했습니다 — 코드 차이가 아니라 매번 결과가 달라지는 비결정적
  동작임을 보여줍니다.
- 이전에 효과가 있었던 "약 5~10분 전원 차단" 방법을 다시 시도했지만,
  이번에는 **효과가 없었습니다** — 예전에는 통했던 복구 방법이 더 이상
  통하지 않는 것으로 보아 상태가 악화되고 있을 가능성이 있습니다.
- **그리기 명령의 유무로 증상을 분리**: `setup()`에서 초기화(`tft.begin()`,
  `tft.setRotation()`)만 하고 `loop()`에서 아무것도 그리지 않으면 —
  **선명한 흰색 화면**이 나옵니다(패널 자체와 초기화는 정상이라는 뜻).
  하지만 `tft.fillScreen(TFT_BLACK)` 하나만 추가해도(텍스트 없이) —
  즉시 흐릿한 증상이 재현됩니다. 즉 문제는 초기화 명령(가끔, 느리게
  발생)이 아니라 **대량의 픽셀을 빠르게 연속으로 쓰는 동작**에서만
  나타납니다. 이는 짧은 시간에 많은 전류가 필요한 상황에서 전원
  공급이 순간적으로 처지는(디커플링 부족) 시나리오와 잘 맞습니다.

#### 배제한 원인 (호스트 쪽은 모두 배제됨)

문제를 좁히기 위해 호스트/연결 쪽 변수를 하나씩 바꿔가며 테스트했지만
모두 동일한 증상이 재현되었습니다:

- **Arduino 보드 자체를 다른 보드로 교체** → 동일한 증상 재현.
- **다른 USB 포트로 연결** → 동일한 증상 재현.
- **FPC(연성 케이블) 커넥터 점검** → 육안상 이상 없음, 재장착해도 동일.
- **시야각을 바꿔가며 확인** → 각도와 무관하게 동일하게 흐릿함(TN 패널의
  좁은 시야각 문제가 아님).
- **아두이노 보드에 외부 전원을 추가로 연결** → 동일한 증상. 다만 이걸로
  전원 원인을 완전히 배제할 수는 없습니다 — 쉴드는 어차피 아두이노
  보드 위의 5V 레귤레이터를 거쳐서 전원을 받으므로, 쉴드 자체(LCD
  드라이버 근처)의 국소적인 전원/디커플링 문제라면 아두이노 입력
  전원을 아무리 튼튼하게 해도 해결되지 않습니다.

즉 Arduino 보드, USB 케이블/포트, FPC 연결, 시야각은 모두 원인에서
배제되었고, 남은 공통 변수는 **쉴드(TFT 패널) 자체**뿐입니다.

#### 색상 순환 테스트: 데이터 손상이 아니라 바이어스/VCOM 전압 문제로 좁혀짐

화면 전체를 여러 색(검정, 흰색, 빨강, 초록, 파랑, 시안, 마젠타, 노랑,
5초 간격)으로 순차적으로 채워본 결과: **색상은 매번 정확히 바뀌지만,
항상 밝은 흰색이 섞여서 어떤 색도 온전한 채도/대비로 표현되지 않았습니다.**

이는 데이터/버스 손상과는 확연히 다른 패턴입니다 — 버스가 손상됐다면
엉뚱한 색이나 노이즈, 뒤섞인 패턴이 나와야 하는데, **어떤 색을
표시하든 일관되게 흰색이 덮이는 것**은 그런 것과 다릅니다. 표시하려는
색과 무관하게 균일한 흰색 편향이 나타나는 것은, LCD 유리가 어떤
상태에서도 백라이트를 완전히 차단하지 못하고 있다는 신호이며, 이는
패널 내부의 바이어스/VCOM 생성 회로(액정층을 구동하는 전압을 만드는
승압/전하펌프 회로)가 충분한 전압에 도달하지 못하고 있음을 가리킵니다
— 맨 처음 세웠던 "해당 회로의 벌크 커패시터 문제" 가설과 일치합니다.
이는 부품 수준의 결함으로, 펌웨어로는 손댈 수 없는 부분입니다.

#### 최종 결론 (미해결)

*로직 레벨* 리셋이나 ID 하드코딩만으로는 완전히 해결되지 않고, 호스트
쪽 변수를 모두 배제한 상태에서도 재현된다는 점, 그리고 한때 효과가
있었던 "긴 전원 차단" 복구법마저 나중에는 통하지 않게 됐다는 점을
종합하면 — 이는 **쉴드 내부의 아날로그 전원단(예: LCD 바이어스/부스트
회로의 벌크 커패시터, 또는 8비트 버스의 특정 신호 무결성)에 있는
하드웨어 결함이며, 시간이 지나면서(혹은 오늘 반복된 전원 인가/케이블
작업으로) 악화되고 있는 것**으로 보입니다. 이 시점에서는 추가적인
소프트웨어 수정으로 안정적으로 해결하기는 어려워 보이며, 쉴드 교체가
필요할 수 있습니다.

#### 실용적인 결론

- 새 펌웨어를 올린 뒤 화면이 이상하게 나온다면, 우선 **전원을 분리한 채
  5~10분 정도 기다렸다가** 다시 연결해보세요 — 예전에는 이걸로 대부분
  해결됐습니다.
- 그래도 해결되지 않는다면, 이는 재업로드나 리셋 호출로 고칠 수 있는
  문제가 아니라 **쉴드 하드웨어 결함**일 가능성이 높습니다. 이 경우
  다른 쉴드로 교체해서 같은 펌웨어가 정상 동작하는지 확인해보는 것이
  가장 확실한 다음 단계입니다.

#### 참고 자료

[lcdwiki.com/2.4inch_Arduino_Display](https://www.lcdwiki.com/2.4inch_Arduino_Display#Program_Download) —
이 쉴드 계열의 제조사 페이지. 온보드 5V/3.3V 레벨시프팅 IC가 실제로
탑재되어 있음을 확인해주고, 패널 모델명이 `QD243701`임을 알려주며,
데이터시트와 Altium 회로도 라이브러리
(`Altium_2.4_37pin_QD243701_Package_library.zip`)를 링크해두어, 나중에
하드웨어 수리를 시도할 경우 실제 바이어스/백라이트 회로 부품을 찾는 데
활용할 수 있습니다. 페이지 자체에는 화면 품질 관련 알려진 이슈는
기록되어 있지 않습니다.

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

### Display can come up garbled/hazy/white after re-flashing - likely a shield hardware fault (unresolved)

**Status:** unresolved. Every software-side avenue was tried; what's left
pointing to is a hardware defect in the shield itself, which appears to
be getting worse over time. Below: the three symptom variants, what was
tried, and the host-side causes that were ultimately ruled out.

#### Symptom (three variants)

Different-looking symptoms were observed that appear to share the same
root cause:

1. **Garbled screen**: unreadable characters/extra lines.
2. **Fully white screen**: no visible content at all, uniformly white
   (backlight still on). This matches what happens when `readID()` fails
   to identify the driver, so no init commands ever get sent (see below).
3. **White background with hazy blocks**: mostly white, with blurry
   block shapes visible behind it that don't read as text. Some
   init/draw commands seem to get through while others are corrupted.

Normal operation is a black background with crisp white text/shapes.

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
- **Discovered `readID()` is unreliable**: `readID()` reads a value back
  from the LCD over the 8-bit bus, and that read-back itself proved
  flaky, occasionally returning a wrong/unrecognized ID. Hardcoding the
  already-confirmed ID (`0x9341`) instead of calling `tft.readID()`
  fixed it in some cases (e.g. the minimal `hello_world_test`), but the
  hazy symptom kept recurring in sketches that draw more
  (`paint_touch_demo`, `ili9341_shield`) even with the ID hardcoded — so
  `readID()` unreliability was real, but not the only cause.
- Re-uploading the exact same code (`hello_world_test`, ID hardcoded)
  back-to-back with no power cycle in between produced **working once,
  broken the next time** — i.e. non-deterministic behavior with
  identical code, not a code difference.
- Retried the "~5-10 minute power-off" recovery that had worked before;
  this time it **did not help** — a previously-working recovery method
  no longer working suggests the condition is worsening.
- **Isolated the symptom by presence of drawing**: with `setup()` doing
  only `tft.begin()`/`tft.setRotation()` and `loop()` drawing nothing,
  the screen comes up **crisp white** (the panel and its init are fine).
  Adding just `tft.fillScreen(TFT_BLACK)` (no text) immediately
  reproduces the hazy symptom. So the problem isn't the init commands
  (infrequent, slow) — it only shows up during **bulk, fast, sustained
  pixel writes**. That fits a scenario where power delivery briefly sags
  under the higher instantaneous current draw of rapid bus toggling
  (insufficient decoupling), corrupting some of the writes.

#### Causes ruled out (all host-side factors eliminated)

To narrow this down, host/connection variables were swapped one at a
time; the same symptom reproduced every time:

- **Swapped the Arduino board itself** for a different one → same
  symptom.
- **Switched to a different USB port** → same symptom.
- **Inspected the FPC (flex cable) connector** → looked fine physically,
  reseating it made no difference.
- **Checked from multiple viewing angles** → equally hazy regardless of
  angle (not a narrow-viewing-angle TN panel artifact).
- **Added external power directly to the Arduino board** (not just USB)
  → same symptom. Note this doesn't fully rule out a power-related
  cause: the shield is powered through the Arduino's own onboard 5V
  regulator either way, so a *local* power/decoupling issue on the
  shield itself (near the LCD driver) wouldn't be fixed by a more
  robust upstream supply to the Arduino.

That rules out the Arduino board, USB cable/port, FPC connection, and
viewing angle. The only remaining common factor is **the shield (TFT
panel) itself**.

#### Color-cycle test: pinpoints a bias/VCOM voltage issue, not bus corruption

Filling the screen with a sequence of different colors (black, white,
red, green, blue, cyan, magenta, yellow, one every 5s) showed: **the
color does change each time, but a bright white is always mixed in on
top, so no color renders at full, accurate saturation/contrast.**

This is an important distinction from data/bus corruption, which would
be expected to produce wrong colors, noise, or scrambled patterns - not
a *consistent white wash over every color*. A uniform white bias
regardless of the color being driven is the signature of the LCD glass
not being able to fully block backlight in any state, which points at
the panel's internal bias/VCOM generation (the boost/charge-pump circuit
that produces the drive voltages for the liquid crystal layer) not
reaching an adequate level - consistent with the very first hypothesis
about a bulk capacitor in that circuit. This is a component-level fault
that isn't reachable from firmware.

#### Conclusion (unresolved)

Neither a logic-level reset nor hardcoding the ID fully fixes this, it
reproduces with every host-side variable ruled out, and a previously
effective recovery method (long power-off) stopped working. Taken
together, this points to **a hardware fault inside the shield's analog
supply (e.g. a bulk capacitor in the LCD bias/boost circuit, or bus
signal integrity) that appears to be worsening over time** (or from
today's repeated power/cable handling). At this point further software
changes are unlikely to fix this reliably; the shield itself may need to
be replaced.

#### Practical takeaway

- If the screen looks wrong after flashing new firmware, first try
  disconnecting power and waiting **5-10 minutes** before reconnecting -
  this used to resolve most cases.
- If that no longer helps, this is likely not something a re-upload or
  reset call can fix - it's probably a shield hardware fault. The most
  conclusive next step would be trying the same firmware on a different
  shield.

#### Reference

[lcdwiki.com/2.4inch_Arduino_Display](https://www.lcdwiki.com/2.4inch_Arduino_Display#Program_Download) —
manufacturer page for this shield class. Confirms an onboard 5V/3.3V
level-shifting IC is present, identifies the panel as model `QD243701`,
and links a datasheet plus an Altium schematic library
(`Altium_2.4_37pin_QD243701_Package_library.zip`) that could be used to
identify the actual bias/backlight circuit components if someone wants
to pursue a hardware repair. The page does not document any known
display-quality issues.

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
