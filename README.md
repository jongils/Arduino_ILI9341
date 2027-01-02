# Arduino UNO + 2.4" ILI9341 병렬 실드 / Arduino UNO + 2.4" ILI9341 Parallel Shield

## 한국어

ILI9341 드라이버 기반 2.4인치 TFT LCD 쉴드(8비트 병렬 인터페이스, 4선식 저항막
터치, microSD 슬롯)를 장착한 Arduino UNO용 시작 펌웨어입니다. 이 쉴드는 UNO
헤더에 직접 꽂는 방식이라 디스플레이/터치 자체에는 별도 배선이 필요 없습니다.

하드웨어 세부사항은 [`docs/hardware-spec.md`](docs/hardware-spec.md), 전체 핀
연결 맵은 [`docs/ICD.md`](docs/ICD.md), 터치 입력 관련 알려진 문제는
[`docs/known-issues.md`](docs/known-issues.md)를 참고하세요 (아래 **상태**
항목도 확인하세요).

### 앱 목록

`firmware/examples/` 아래의 독립 앱 17종입니다(각자 별도 스케치, 자체
`display.h`/`.cpp` 포함). 16개는 세로 방향으로 보정값을 공유하고,
페인트는 가로 방향으로 축이 뒤바뀐 별도의 터치 보정값을 씁니다:

| 앱 | 경로 | 방향 | 설명 | 크기(바이트) |
|---|---|---|---|---|
| 모래시계 (Sand Timer) | `firmware/examples/sand_timer` | 세로 | 1/5/10/30/60분 선택형 모래시계 카운트다운 타이머 | 8,812 |
| 계산기 (Calculator) | `firmware/examples/calculator` | 세로 | 입력한 식을 그대로 이어서 보여주는 4칙연산 계산기 | 10,660 |
| 자동차 게임 (Car Game) | `firmware/examples/car_game` | 세로 | 5차선 자동차 회피 게임, 100점마다 폭죽 축하하며 1000점까지 진행 | 9,466 |
| 중고차 매장 (Car Dealer) | `firmware/examples/car_dealer` | 세로 | 5×15 그리드의 중고차 매장 게임, 이 프로젝트 최초로 직접 만든 영문 텍스트 폰트 사용 | 9,218 |
| 페인트 (Paint) | `firmware/examples/paint_touch_demo` | 가로 | 터치로 그림 그리기 — 좌측 세로 팔레트, 캔버스에 그리기/지우기 | 5,768 |
| 오목 (Gomoku) | `firmware/examples/gomoku` | 세로 | 15×15 오목, 1인(컴퓨터 대전)/2인 선택 — 터치로 자리 선택 후 OK, 무르기/새 게임 | 9,224 |
| 볼링 (Bowling) | `firmware/examples/bowling` | 세로 | 10프레임 1인용 볼링 — 터치로 위치와 방향 정하기 | 11,122 |
| 구슬치기 (Marbles) | `firmware/examples/marbles` | 세로 | 원 안의 구슬을 쳐서 따먹기 — 컴퓨터 상대 또는 2인 | 12,782 |
| 청소기 (Vacuum) | `firmware/examples/vacuum` | 세로 | 먼지 빨아들이기, 충전대에서 충전·비우기, 사람을 움직여 충전대 먼지통 버리기 | 13,714 |
| 요리 (Yummy Chef) | `firmware/examples/cooking` | 세로 | 요리 20가지 중 무작위 하나, 장보기부터 담기까지, 모두 맞히면 100점 | 18,638 |
| 운전면허 시험장 (Driving Test) | `firmware/examples/driving_test` | 세로 | 자동 변속기 차로 코스 시험, 70점 이상 합격 | 14,686 |
| 3D 운전 교실 (3D Driving School) | `firmware/examples/driving_3d` | 세로 | 운전석 시점 3D 도로: 면허 시험(70점 합격)과 아키나 밤 내리막 레이스, 페달은 펜·핸들은 손가락 | 18,366 |
| 요리 후 청소 (Chef and Vacuum) | `firmware/examples/chef_vacuum` | 세로 | 요리 한 접시 뒤에 주방 청소, 먼지는 100개에서 300개까지 늘어남 | 27,188 |
| 요리와 청소기 (Cook and Clean) | `firmware/examples/cook_clean` | 세로 | 첫 화면에서 요리 게임과 청소기 게임 중 하나를 선택 | 27,146 |
| 주방 (Kitchen) | `firmware/examples/kitchen` | 세로 | 요리 후 청소, 요리, 청소 중 선택 | 27,522 |
| 운전 (Driving) | `firmware/examples/driving` | 세로 | 운전면허 시험, 3D 운전 교실, 아키나 레이스 중 선택 | 27,736 |
| 요리·청소기·운전면허 (Home Drive) | `firmware/examples/home_drive` | 세로 | 요리, 청소기, 운전면허 중 선택 (`build.sh`로 빌드) | 31,956 |

### 조합 앱

여러 게임을 한 앱에 담아 실제로 만든 것입니다. "업로드"는 보드에 올린 것까지를 뜻합니다.

| 앱 | 메뉴·진행 | 들어간 게임 | 크기(바이트) | 확인 |
|---|---|---|---|---|
| `chef_vacuum` | 요리를 마치면 청소 | 요리, 청소기 | 27,188 | 실기기에 업로드 |
| `cook_clean` | 요리 / 청소 선택 | 요리, 청소기 | 27,146 | 실기기에 업로드 |
| `kitchen` | 요리 후 청소 / 요리 / 청소 | 요리, 청소기 | 27,522 | 에뮬레이터 확인 |
| `driving` | 면허 시험 / 3D 교실 / 아키나 레이스 | 운전면허, 3D 운전 | 27,736 | 에뮬레이터 확인 |
| `home_drive` | 요리 / 청소기 / 운전면허 | 요리, 청소기, 운전면허 | 31,956 | 실기기에 업로드 |

### 주제별 앱 목록

SD 카드 없이 내장 메모리(플래시 32,256바이트, RAM 2,048바이트)에 담는 조합입니다. "실측" 표시가 없는 크기는 **추정치**이며 만들어 확인하지 않았습니다.

| 주제 | 앱 | 크기(바이트) | 남는 RAM | 만든 앱 |
|---|---|---|---|---|
| 스포츠·대전 | 오목, 볼링, 구슬치기 | 22,500 | 550 | - |
| 살림 | 요리, 청소기 | 27,400 | 1,060 | `kitchen`, `cook_clean`, `chef_vacuum` |
| 살림 + 놀이 | 요리, 청소기, 오목 | 31,000 | 450 | - |
| 살림 + 운전 | 요리, 청소기, 운전면허 | 31,956 (실측) | 398 | `home_drive` |
| 살림 + 운전 (요리) | 요리, 운전면허 | 28,300 | 680 | - |
| 살림 + 운전 (청소) | 청소기, 운전면허 | 23,400 | 680 | - |
| 운전 | 운전면허, 3D 운전 | 27,736 (실측) | 1,044 | `driving` |
| 가게·두뇌 | 중고차 딜러, 오목 | 12,500 | 510 | - |
| 운전 + 두뇌 | 운전면허, 오목 | 18,900 | 540 | - |
| 운전 + 스포츠 | 운전면허, 볼링, 구슬치기 | 28,000 | 300 | - |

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
- `firmware/examples/calculator`: **실제 하드웨어로 검증 완료** — 세로
  방향 4칙연산 계산기(4x5 버튼 그리드, 입력한 식을 그대로 이어서 표시,
  연속 `=` 반복 계산, 천단위 콤마, 0으로 나누면 "Err" 표시).
- `firmware/examples/car_game`: **실제 하드웨어로 검증 완료** — 세로
  방향 5차선 자동차 회피 게임(좌/우 차선 이동 버튼 + 시작 버튼, 빨간
  장애물을 피하는 게임, 노란색 보너스 블록에 닿으면 차량 색이 무작위로
  바뀜 — 마젠타가 나오면 보호막 획득, 점수 10점마다 낙하 속도 소폭
  증가, 100점 도달 시 폭죽 애니메이션과 함께 승리).
- `firmware/examples/car_dealer`: **실제 하드웨어로 검증 완료** — 세로
  방향 중고차 매장 게임(5x15=75칸 주차장, 칸을 선택하면 제조사/모델/
  연식/주행거리/연비/사고이력/예상가격 표시, SELL/CANCEL 버튼, 빈 칸
  선택 시 새 차량 랜덤 생성). 이 프로젝트 최초로 영문 텍스트 렌더링용
  5x7 픽셀 폰트를 직접 구현.
- `firmware/examples/gomoku`: **실제 하드웨어로 검증 완료** — 세로
  방향 15×15 오목(1인/2인 선택, 1인은 흑/백 선택 후 패턴 점수 방식
  컴퓨터와 대전. 터치로 자리 선택 후 OK 또는 재터치로 착수, UNDO, 두 번
  눌러야 메뉴로 가는 NEW, 5개 이상이면 승리, 금수 없음). AI 난이도 조정
  기록: [`docs/gomoku-ai.md`](docs/gomoku-ai.md).
- `firmware/examples/bowling`: **실제 하드웨어로 검증 완료** — 10프레임
  1인용 볼링(핀 충돌 물리, 스트라이크/스페어 점수).
- **남은 이슈**: 화면 가장자리의 미세한 깜빡임이 `firmware/ili9341_shield`,
  `sand_timer`에서 나타나며 원인 미확인 (핵심 기능에는 영향 없음).
  `sand_timer`, `calculator`, `car_game`, `car_dealer` 모두 화면
  가장자리에 두꺼운 흰색 테두리를 그려서 가리는 우회책을 적용함.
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
- `firmware/examples/calculator/` — 세로 방향 4칙연산 계산기 예제(독립
  스케치, 자체 `display.h`/`.cpp` 포함)
- `firmware/examples/car_game/` — 세로 방향 5차선 자동차 회피 게임
  예제(독립 스케치, 자체 `display.h`/`.cpp` 포함)
- `firmware/examples/car_dealer/` — 세로 방향 중고차 매장 게임 예제
  (독립 스케치, 자체 `display.h`/`.cpp` 포함)
- `firmware/ili9341_shield/` — 통합 시작 펌웨어(디스플레이 데모, 백라이트
  ON/OFF, 터치 입력)
- `docs/` — 하드웨어 사양 및 인터페이스/핀 문서

### 빌드 & 업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```

모래시계, 계산기, 자동차 게임, 중고차 매장 예제는 별도 스케치이므로
따로 빌드/업로드합니다:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/sand_timer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/sand_timer

arduino-cli compile --fqbn arduino:avr:uno firmware/examples/calculator
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/calculator

arduino-cli compile --fqbn arduino:avr:uno firmware/examples/car_game
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/car_game

arduino-cli compile --fqbn arduino:avr:uno firmware/examples/car_dealer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/car_dealer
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

### App list

Seventeen standalone apps (separate sketches under `firmware/examples/`, each with its
own `display.h`/`.cpp`). Sixteen share a portrait board/touch calibration; Paint is
landscape and uses its own swapped-axis calibration instead:

| App | Path | Orientation | What it does | Size (bytes) |
|---|---|---|---|---|
| Sand Timer | `firmware/examples/sand_timer` | Portrait | Hourglass countdown timer with 1/5/10/30/60 minute presets | 8,812 |
| Calculator | `firmware/examples/calculator` | Portrait | 4-function calculator with a continuously-updated expression readout | 10,660 |
| Car Game | `firmware/examples/car_game` | Portrait | 5-lane car-dodging game, a fireworks celebration every 100 points up to 1000 | 9,466 |
| Car Dealer | `firmware/examples/car_dealer` | Portrait | Used-car-lot game over a 5x15 grid - the first app with real text, via a hand-authored 5x7 font | 9,218 |
| Paint | `firmware/examples/paint_touch_demo` | Landscape | Touch finger-painting - a vertical color palette down the left edge, draw/erase on the canvas | 5,768 |
| Gomoku | `firmware/examples/gomoku` | Portrait | Five-in-a-row on 15x15, vs. CPU or two players - tap to select, OK to place, undo/new game | 9,224 |
| Bowling | `firmware/examples/bowling` | Portrait | Ten-frame one-player bowling - tap to set position, then direction | 11,122 |
| Marbles | `firmware/examples/marbles` | Portrait | Knock marbles out of a ring to win them - vs. CPU or two players | 12,782 |
| Vacuum | `firmware/examples/vacuum` | Portrait | Vacuum up dust, charge and empty at the dock, steer a person to take the dock's box to the trash | 13,714 |
| Yummy Chef | `firmware/examples/cooking` | Portrait | One of 20 dishes at random, shopping to plating in touch mini-games, 100 points when flawless | 18,638 |
| Driving Test | `firmware/examples/driving_test` | Portrait | Drive a license test course with an automatic car, 70 or more passes | 14,686 |
| 3D Driving School | `firmware/examples/driving_3d` | Portrait | Driver's-eye road: a license test and the Akina night downhill race; pedals by pen, wheel by finger | 18,366 |
| Chef and Vacuum | `firmware/examples/chef_vacuum` | Portrait | Cook a dish, then vacuum the kitchen; 100 up to 300 crumbs | 27,188 |
| Cook and Clean | `firmware/examples/cook_clean` | Portrait | The cooking and vacuum games behind one title menu | 27,146 |
| Kitchen | `firmware/examples/kitchen` | Portrait | Cook then clean, cooking only, or cleaning only | 27,522 |
| Driving | `firmware/examples/driving` | Portrait | License test, 3D school or Akina race from one menu | 27,736 |
| Home Drive | `firmware/examples/home_drive` | Portrait | Cooking, vacuum or license test (build with `build.sh`) | 31,956 |

### Combined apps

Apps that put several games in one sketch. "uploaded" means flashed to the board, nothing more.

| App | Menu / flow | Games | Size (bytes) | Checked |
|---|---|---|---|---|
| `chef_vacuum` | Cook, then clean | Cooking, Vacuum | 27,188 | uploaded |
| `cook_clean` | Cooking or vacuum | Cooking, Vacuum | 27,146 | uploaded |
| `kitchen` | Cook then clean / cooking / vacuum | Cooking, Vacuum | 27,522 | emulator |
| `driving` | License test / 3D school / Akina race | Driving Test, 3D Driving School | 27,736 | emulator |
| `home_drive` | Cooking / vacuum / license test | Cooking, Vacuum, Driving Test | 31,956 | uploaded |

### Apps by theme

Bundles that fit in on-chip memory without SD (32,256 bytes of flash, 2,048 of RAM). Sizes not marked "measured" are **estimates** that have not been built.

| Theme | Apps | Size (bytes) | RAM left | Built as |
|---|---|---|---|---|
| Versus games | Gomoku, Bowling, Marbles | 22,500 | 550 | - |
| Housework | Cooking, Vacuum | 27,400 | 1,060 | `kitchen`, `cook_clean`, `chef_vacuum` |
| Housework + play | Cooking, Vacuum, Gomoku | 31,000 | 450 | - |
| Housework + driving | Cooking, Vacuum, Driving Test | 31,956 (measured) | 398 | `home_drive` |
| Housework + driving (cooking) | Cooking, Driving Test | 28,300 | 680 | - |
| Housework + driving (vacuum) | Vacuum, Driving Test | 23,400 | 680 | - |
| Driving | Driving Test, 3D Driving School | 27,736 (measured) | 1,044 | `driving` |
| Shop and wits | Car Dealer, Gomoku | 12,500 | 510 | - |
| Driving + wits | Driving Test, Gomoku | 18,900 | 540 | - |
| Driving + sports | Driving Test, Bowling, Marbles | 28,000 | 300 | - |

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
- `firmware/examples/calculator`: **verified on real hardware** - a
  portrait-orientation 4-function calculator (4x5 button grid, the typed
  expression shown continuously as you enter it, repeated "=" redoes the
  last operation, thousands-comma grouping, "Err" on divide-by-zero).
- `firmware/examples/car_game`: **verified on real hardware** - a
  portrait-orientation 5-lane car-dodging game (left/right lane-change
  buttons plus a start button, red obstacles to avoid, a yellow bonus
  block that randomizes the car's color on contact instead of ending the
  game - magenta grants a shield - a fall speed that ticks up a little
  every 10 points, and a fireworks celebration on reaching 100 points).
- `firmware/examples/car_dealer`: **verified on real hardware** - a
  portrait-orientation used-car-lot game (a 5x15 = 75-space grid; tapping
  a space shows make, model, year, mileage, MPG, accident history, and an
  estimated price, with SELL/CANCEL buttons; tapping an empty space
  generates a new random car for it). The first example in this project
  to need real text rendering, so it adds a small hand-authored 5x7 pixel
  font rather than pulling in a display/text library.
- `firmware/examples/gomoku`: **verified on real hardware** - portrait
  five-in-a-row on 15x15, one player (choose black or white against a
  pattern-scoring CPU) or two (tap to select, OK or tap again to place,
  UNDO, a two-tap NEW back to the menu, five or more wins, no forbidden
  moves). AI difficulty history: [`docs/gomoku-ai.md`](docs/gomoku-ai.md).
- `firmware/examples/bowling`: **verified on real hardware** - ten-frame
  one-player bowling with pin collisions and strike/spare scoring.
- **Remaining issue**: a very thin flickering line at the screen edge
  appears in both `firmware/ili9341_shield` and `sand_timer`, root cause
  unknown (doesn't affect core functionality). `sand_timer`, `calculator`,
  `car_game`, and `car_dealer` all mask it with a thick white border drawn
  along the screen edges.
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
- `firmware/examples/calculator/` — the 4-function calculator example (a
  standalone sketch with its own `display.h`/`.cpp`)
- `firmware/examples/car_game/` — the 5-lane car-dodging game example (a
  standalone sketch with its own `display.h`/`.cpp`)
- `firmware/examples/car_dealer/` — the used-car-lot game example (a
  standalone sketch with its own `display.h`/`.cpp`)
- `firmware/ili9341_shield/` — the integrated starter firmware (display demo,
  backlight ON/OFF, touch input)
- `docs/` — hardware spec and interface/pin documentation

### Build & upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```

The sand-timer, calculator, car-game, and car-dealer examples are separate sketches, built/uploaded on their own:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/sand_timer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/sand_timer

arduino-cli compile --fqbn arduino:avr:uno firmware/examples/calculator
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/calculator

arduino-cli compile --fqbn arduino:avr:uno firmware/examples/car_game
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/car_game

arduino-cli compile --fqbn arduino:avr:uno firmware/examples/car_dealer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/car_dealer
```

---

## 세션 기록 / Session Log

### 2026-09-12

- `firmware/examples/sand_timer` 신규 추가: 세로 방향 모래시계 카운트다운
  타이머(1/5/10/30/60분 버튼, 부드러운 곡선의 모래시계, 목 부분 시계
  박스, 모래 높이 애니메이션, 떨어지는 모래 파티클, 화면 터치로
  일시정지, 종료 시 화면 전체 빨간 점멸). 실제 하드웨어에서 동작 확인.
- 깜빡임 개선: 매초 전체 화면을 다시 그리던 것을 모래 표면이 실제로
  이동한 행만, 그리고 시계 숫자는 값이 바뀐 자리만 다시 그리도록 변경.
  모래시계 상/하단 테두리가 지워지던 버그도 함께 수정.
  화면 가장자리 자체 깜빡임(패널의 알려진 이슈)은 두꺼운 흰색 테두리로
  가리는 우회책 적용.
- `paint_touch_demo`의 팔레트/캔버스 경계 여백 수정(이전 세션에서 완료됐
  으나 커밋되지 않고 남아있던 변경)을 함께 커밋.
- 문서 갱신: `README.md`, `memory.md`, `docs/known-issues.md`.
- 커밋 & 푸시 완료 (`origin/main`).
- 후속 버그 수정 두 가지: (1) 모래 채움 범위/시간 비율 계산이 목(neck)
  기준이라 시계 박스보다 넓게 그려져서, 아래쪽이 다 차면 박스를 덮고
  위쪽은 실제 시간보다 훨씬 일찍 비어 보이던 문제 — 박스 가장자리
  기준으로 재계산하도록 수정. (2) 위쪽 모래 파티클이 실제로는 모래가
  다 빠진 자리에도 강제로 노란색을 그려 "빈 곳에서 모래가 떨어지는"
  것처럼 보이던 문제 — 실제로 모래가 남아있는 위치에서만 그리도록 수정.
  자세한 내용은 `memory.md` 11번 항목 참고.

This work session added the `sand_timer` example and its flicker fixes,
folded in a previously-uncommitted `paint_touch_demo` fix, updated the
docs above, and pushed everything to `origin/main`. See `memory.md`
items 10-11 and `docs/known-issues.md` for full detail.

Two follow-up bug fixes were also made: (1) the sand fill range and
timing math were scaled to the neck point, which is narrower than the
clock box, so a full bottom pile painted over the box and the top
chamber looked empty well before the countdown actually finished -
fixed by rescaling both to the box's edges instead. (2) the top sand
particles kept forcing yellow even after the real sand there had
drained, looking like sand falling from nothing - fixed to only draw
where sand genuinely remains. See `memory.md` item 11 for detail.

- `firmware/examples/calculator` 신규 추가: 세로 방향 4칙연산 계산기
  (4x5 버튼 그리드: 숫자, `.`, `C`, `+ - × ÷`, `=`). 입력한 식을
  "5+3"처럼 그대로 이어서 표시하고, `=`를 반복 누르면 마지막 연산을
  결과에 계속 적용(8→11→14...), 천단위 콤마 표시, 0으로 나누면 "Err"
  표시 후 `C`로 복구. 화면 가장자리 깜빡임 방지용 흰색 테두리도 처음부터
  포함. sand_timer와 같은 세로 방향/터치 보정값 재사용. 실제 하드웨어
  에서 동작 확인 후 커밋 & 푸시. 자세한 내용은 `memory.md` 12번 항목
  참고.

Added a new `firmware/examples/calculator` example: a portrait
4-function calculator (4x5 button grid: digits, `.`, `C`, `+ - * /`,
`=`). The typed expression is shown continuously as entered (e.g.
"5+3"), repeated "=" presses redo the last operation against the result
(8→11→14...), results show thousands-comma grouping, and divide-by-zero
shows "Err" until cleared with `C`. Includes the edge-flicker border from
the start, reusing sand_timer's portrait orientation and touch
calibration. Verified on real hardware, then committed and pushed. See
`memory.md` item 12 for detail.

### 2026-09-13

- `firmware/examples/car_game` 신규 추가: 세로 방향 5차선 자동차 회피
  게임. 파란 차량(위쪽이 뾰족한 5각형 모양)이 좌/우 버튼으로 차선을
  이동, 빨간 장애물을 피하고 노란 보너스 블록(약 10개 중 1개 확률)에
  닿으면 차량 색이 무작위로 바뀜. 점수 10점마다 낙하 속도가 조금씩
  빨라짐(상한 있음). sand_timer/calculator와 같은 세로 방향·터치
  보정값·가장자리 테두리 재사용.
- 버그 수정: 장애물이 도로 하단 경계 근처에서 높이만큼 잘리지 않고
  그려져 버튼 영역까지 침범하며 버튼 배경/테두리를 지우던 문제 —
  도로 경계에서 정확히 잘리도록(clip) 수정.
- 성능 수정: 버튼을 누를 때마다 디바운스로 `delay(150)`을 걸어 전체
  루프를 블로킹하던 것이, 장애물 낙하/생성까지 같이 멈추게 해서 "차량
  이동시 화면이 멈추는" 것처럼 보이는 원인이었음 — `millis()` 기반
  논블로킹 디바운스로 교체. 이동 버튼의 테두리 깜빡임 연출도 제거해서
  누를 때마다 발생하던 불필요한 화면 갱신을 줄임. (비교용으로 별도
  스케치를 만들어 검증한 뒤 이 버전을 기준으로 확정, 임시 스케치는
  삭제.) 디스플레이 드라이버(`display.h`/`.cpp`)의 느리지만 안전한 WR
  스트로브 방식은 그대로 유지 — 이 패널의 화면 깨짐 방지에 필요한
  의도적인 선택이므로 손대지 않음.
- **100점 승리 + 폭죽 애니메이션 추가**: 점수 100점 도달 시 게임을
  멈추고 도로를 검은 화면으로 바꾼 뒤, 무작위 위치·무작위 색(빨강/
  노랑/초록/시안/파랑/마젠타/흰색)의 폭죽을 계속 터뜨림(최대 3개
  동시). 시작 버튼으로 재시작 가능.
- **버그 수정**: 차량이 도로 하단에서 6px밖에 안 떨어져 있어서,
  장애물이 하단 경계에서 얇게 잘려 보이는 지점에서는 시각적으로 이미
  지나간 것처럼 보이는데도 히트박스가 살짝 겹쳐서 차선을 옮기면 걸리는
  문제가 있었음 — 차량을 30px 위로 올려서 여유를 둠.
- 자세한 내용은 `memory.md` 13번 항목 참고.

Added a new `firmware/examples/car_game` example: a portrait 5-lane
car-dodging game. The blue car (a pentagon shape with a pointed nose)
moves lanes via left/right buttons, dodges red obstacles, and touching a
yellow bonus block (about 1 in 10 spawns) randomizes the car's color
instead of ending the game. Fall speed ticks up a little every 10 points
(capped). Reuses sand_timer/calculator's portrait orientation, touch
calibration, and edge-flicker border.

Bug fix: obstacles weren't clipped near the bottom of the road, so a
fast-moving one could draw past the boundary into the button row,
painting over button backgrounds and erasing their borders - fixed by
clipping the draw/erase height to the road's bottom edge.

Performance fix: every button press used to block the whole loop with
`delay(150)` as a debounce, which also froze obstacle falling/spawning
for that same window - reported as the car's movement stalling. Replaced
with a non-blocking, `millis()`-based debounce, and dropped the move
buttons' border-flash effect (an extra pair of full-border redraws per
press). Verified as a separate comparison sketch first, then adopted as
the baseline and the temporary sketch removed. display.h/.cpp's
slower-but-safe WR-strobe technique was left untouched - it's a
deliberate, hardware-necessary tradeoff for this panel, not something to
optimize away.

Added a win condition and celebration: reaching a score of 100 stops the
game, clears the road to black, and keeps launching random-position,
random-color (red/yellow/green/cyan/blue/magenta/white) firework bursts
(up to 3 at once); the start button restarts from there.

Bug fix: the car sat only 6px above the road's bottom edge, where
obstacles render as a thin clipped sliver that looks well past the car -
but the hitboxes still overlapped by a few pixels there, so changing
lanes felt like getting caught by a block that had already passed. Fixed
by raising the car to 30px above the bottom edge. See `memory.md` item 13
for full detail.

### 2026-09-27

- 다른 PC에서 작업한 두 커밋(`CLAUDE.md` 신규 추가, car_game 보라색
  보호막 기능)을 `git pull`로 fast-forward 병합(로컬 충돌 없음).
- 보라색 보호막을 하드웨어에서 검증하던 중 "보라색이 됐는데 빨간
  장애물에 부딪히면 게임이 끝난다"는 문제 발견 — 코드 로직상 버그는
  못 찾았고, 보호막 색(보라)이 마젠타와 헷갈리기 쉽고 이 패널이
  시야각에 따라 색이 변하는 것으로 이미 알려져 있어서 실제로는
  다른 색이 나왔는데 착각했을 가능성이 높다고 판단. 보호막이 있을 때
  차량 주위에 흰색 테두리 링을 추가로 그려서 색상과 무관하게 명확히
  구분되도록 수정.
- 사용자 요청으로 보라색과 마젠타를 완전히 통일 — 색상 목록에서
  보라색을 제거하고 마젠타를 보호막 색으로 지정.
  사용하지 않는 `TFT_PURPLE` 정의도 제거.
- 노란색(보너스) 블록 생성 확률을 10%에서 20%로 상향.
- 자세한 내용은 `memory.md` 13번 항목 참고.

Pulled in two commits made on another PC (`CLAUDE.md`, and car_game's
purple shield pickup) via a clean fast-forward `git pull`. Testing the
purple shield on hardware surfaced a report that the game still ended
after hitting a red obstacle while purple - static review found no logic
bug (the `carInvincible` check was correctly in place), so the likely
cause was the shield color being visually close to magenta on a panel
already known to shift colors with viewing angle. Added a white outline
ring around the car while shielded so the state is unambiguous regardless
of body color, then - per user request - unified purple and magenta into
one color (magenta grants the shield, `TFT_PURPLE` removed), and raised
the yellow bonus-block spawn rate from 10% to 20%. See `memory.md` item
13 for full detail.

- `firmware/examples/car_dealer` 신규 추가: 세로 방향 중고차 매장 게임.
  5x15(75칸) 주차장 그리드로 시작하며 모든 칸이 랜덤한 차로 채워진
  상태로 시작. 칸을 선택하면 제조사/모델/연식/주행거리/연비/사고이력/
  예상가격(원화, 천원 단위)을 보여주는 상세 화면으로 전환되고, 하단에
  SELL(초록)/CANCEL(흰색) 버튼이 있음. SELL을 누르면 칸이 검정(빈칸)이
  되고, 빈 칸을 선택하면 그 자리에서 바로 새 차량을 랜덤 생성해서 같은
  상세 화면을 보여줌. 제조사/모델은 10개 고정 조합 중에서 뽑고, 연식·
  주행거리·연비·사고이력은 각각 범위 내에서 무작위 생성.
- 이 프로젝트 최초로 실제 영문 텍스트(자동차 이름, 항목 라벨 등)를
  그려야 해서, 라이브러리 없이 A-Z/0-9/공백/콜론/쉼표/마침표로 이루어진
  5x7 픽셀 폰트를 직접 만들어 넣음(비트 단위로 직접 인코딩, 한 행에서
  연속된 픽셀은 하나의 사각형 그리기 호출로 합쳐서 그리기 호출 수를
  줄임).
- 사용자 요청에 따라 예상가격을 달러 → 원화로 변경했다가, 자릿수가
  너무 커져서(예: 19,750,000) 읽기 쉽도록 천단위 콤마를 추가하고, 다시
  천원 단위로 줄여 "19,750 K"처럼 표시(단위를 "K.KRW"로 했다가 폭이
  안 맞아 "K"로 축약, 그 대신 다른 항목과 같은 글자 크기 유지).
- 화면 가장자리 깜빡임 방지 테두리, 논블로킹 터치 디바운스 등 이전
  예제들에서 겪었던 문제들을 처음부터 반영해서 만듦.
- 실제 하드웨어에서 동작 확인 후 커밋 & 푸시. 자세한 내용은 `memory.md`
  14번 항목 참고.

Added a new `firmware/examples/car_dealer` example: a portrait
used-car-lot game. Starts with a 5x15 (75-space) grid, every space
stocked with a randomly generated car. Tapping a space opens a detail
screen showing make, model, year, mileage, MPG, accident history, and an
estimated price (Korean won, shown in thousands), with SELL (green) and
CANCEL (white) buttons at the bottom. SELL empties the space (drawn
black); tapping an empty space immediately generates a new random car and
opens the same detail screen. Make/model come from 10 fixed combos; year,
mileage, MPG, and accident history are each randomized within a range.

This is the first example in the project needing real English text (car
names, field labels), so it adds a hand-authored 5x7 pixel font (A-Z,
0-9, space, colon, comma, period) instead of a display/text library -
each bit encoded by hand, with consecutive lit pixels in a row merged
into a single rectangle draw to keep the higher text volume from being
slow. The estimated price went through a few iterations per user
feedback: dollars to Korean won, then thousands-comma grouping once the
raw won figures got hard to read (e.g. 19,750,000), then rescaled to
thousands of won to shorten it further (e.g. "19,750 K" - "K.KRW" was
tried first but didn't fit the value column at the same text size as the
other fields, so it was shortened to just "K"). Built from the start with
this project's established screen-corruption lessons: the edge-flicker
border, and a non-blocking touch debounce. Verified on real hardware,
then committed and pushed. See `memory.md` item 14 for full detail.

### 2026-10-01

- `car_game`의 100점 승리 조건을 확장: 이제 점수가 100의 배수가 될
  때마다(100, 200, ..., 1000) 폭죽 축하 화면이 나오고, 1000점 미만
  단계에서는 시작 버튼으로 점수를 유지한 채 이어서 진행, 1000점(최종)
  에서는 시작 버튼으로 0점부터 재시작. 실제 하드웨어에서 확인 후 커밋.
- 4개 앱(모래시계/계산기/자동차 게임/중고차 매장)을 "앱 목록"으로
  정의해서 `README.md`와 `CLAUDE.md`에 표로 정리. `CLAUDE.md`에
  누락되어 있던 `car_dealer` 관련 언급(세로 방향 목록, 가장자리 테두리
  목록)도 함께 보완.
- 자세한 내용은 `memory.md` 13번 항목 참고.

Extended `car_game`'s 100-point win condition: the fireworks celebration
now repeats at every multiple of 100 (100, 200, ..., 1000); pressing
start below the final 1000 resumes with the score kept, and pressing
start at 1000 fully restarts from zero. Verified on real hardware, then
committed.

Also defined the four apps (Sand Timer, Calculator, Car Game, Car Dealer)
as a single "app list" and added a table for it to both `README.md` and
`CLAUDE.md`, and filled in a few places in `CLAUDE.md` that had been
missing `car_dealer` (the portrait-orientation list, the edge-flicker
border list). See `memory.md` item 13 for full detail.

### 2026-10-04

- 사용자가 자체 제작 디스플레이 드라이버(라이브러리 미사용)에 대해
  성능/화면 깜빡임 관련 질문 — 알려진 가장자리 얇은 깜빡임과는 별개로,
  움직이는 모션(장애물 낙하 등) 중에 전체적으로 깜빡이는 것처럼
  보인다는 보고. 분석: 더블 버퍼링/동기화 없이 패널 GRAM에 직접 쓰는
  구조라, "지우기"와 "그리기"를 분리된 두 번의 쓰기로 할 때 그 사이의
  짧은 틈이 패널의 자체 스캔과 겹치면 깜빡임처럼 보일 수 있음. 이
  드라이버는 안전을 위해 일부러 느린 WR 스트로브 방식을 쓰고 있어서
  그 틈이 더 넓다고 판단.
- `firmware/examples/car_game_flicker_fix`를 별도 스케치로 만들어
  실험 — 장애물이 떨어질 때 "이전 위치 전체 지우기 + 새 위치 전체
  그리기" 대신, 겹치지 않는 윗부분 한 줄만 지우고 나머지 겹치는 영역은
  한 번의 쓰기로 바로 새 색을 덮어쓰도록 수정. WR 스트로브 타이밍 자체는
  건드리지 않음. 기존 `car_game`은 그대로 유지. 컴파일은 성공했으나
  보드가 연결되어 있지 않아 **아직 실기기 검증은 못함**.
- `car_dealer`에서 제조사별로 모델이 1개뿐이라는 피드백을 받아, 제조사
  10개 각각에 모델 3개씩(총 30개 조합)을 갖도록 데이터 구조를 바꿈
  (제조사를 먼저 고르고 그 제조사의 모델 목록 안에서만 다시 고르는
  방식). RAM 사용량이 61%→74%로 올라갔지만(517 bytes 여유) 아직 예산
  안쪽. 보드 연결이 안 되어 있어 업로드는 대기 중.
- 자세한 내용은 `memory.md` 13(car_game 실험)/14(car_dealer)번 항목
  참고.

The user asked whether the custom (library-free) display driver causes
a performance problem, since the screen flickers often - separate from
the already-known thin edge-flicker. Diagnosis: this is a direct-write-
to-GRAM architecture with no double buffering or sync to the panel's own
scan-out, so splitting an "erase" and a "redraw" into two separate bus
writes leaves a gap where the panel could scan a blank intermediate
state - and this driver's deliberately slower WR-strobe timing (chosen
for stability, not speed) widens that gap.

Built `firmware/examples/car_game_flicker_fix` as a separate sketch to
test a fix: for falling obstacles, only erase the sliver of the old rect
not covered by the new one, instead of a full erase-then-redraw, so the
overlapping area never passes through a blank state. The WR-strobe
timing itself was left untouched. `car_game` itself is unmodified. It
compiles, but no board was connected to verify on real hardware yet.

Also reworked `car_dealer`'s car data after feedback that each make only
ever showed one model: now 10 makes each have their own list of 3
models (30 combinations total), picking the make first and then a model
from within that make's list only. RAM usage rose from 61% to 74% (517
bytes free) but is still within budget. Upload is pending a board
connection. See `memory.md` items 13 (car_game experiment) and 14
(car_dealer) for full detail.

- 사용자가 "아두이노 공간이 계속 부족해지는데 ILI9341 보드의 SD카드
  슬롯을 활용할 수 있나"라고 질문 → SD카드는 느리고(폰트처럼 자주
  읽는 데이터엔 부적합) `SD` 라이브러리 자체도 RAM을 적지 않게 써서
  (512 bytes 섹터 버퍼) 역효과 가능성이 있다고 판단, **PROGMEM**을
  먼저 적용하기로 함.
- `car_dealer`의 폰트 글리프 테이블(38글자)과 제조사/모델 이름 문자열
  전체(10개+30개)를 `PROGMEM`으로 이동. 포인터 배열/구조체는 RAM에
  그대로 둬서 변경을 최소화하고, 실제 글자 데이터만 플래시로 옮김.
  결과: RAM 1,531 bytes(74%) → 993 bytes(48%), 538 bytes 절약. 보드가
  연결되어 있지 않아 업로드는 대기 중.
- 자세한 내용은 `memory.md` 14번 항목 참고.

The user asked whether the ILI9341 board's microSD slot could help with
the Arduino running low on space. Verdict: SD is the wrong tool for this
- it's slow (bad for frequently-read data like a font) and the `SD`
library itself uses a fair amount of RAM (a 512-byte sector buffer), so
it could make things worse. **PROGMEM** was applied first instead.

Moved `car_dealer`'s font glyph tables (38 glyphs) and all of its make/
model name strings (10 makes + 30 models) into `PROGMEM`. The pointer
arrays and structs stay in ordinary RAM to keep the change minimal -
only the actual characters moved to flash. Result: RAM dropped from
1,531 bytes (74%) to 993 bytes (48%), a 538-byte saving. Upload is
pending a board connection. See `memory.md` item 14 for full detail.

### 2026-10-16

- 보드가 다시 연결되어, 지난번 컴파일까지만 해뒀던 것들을 업로드/검증.
- `firmware/examples/car_game_flicker_fix`(움직임 중 깜빡임 개선 실험)를
  실기기에 업로드해서 테스트한 결과 "잘 작동한다"고 확인됨 →
  `car_game.ino`에 그대로 병합하고, "실험적, 미검증"이라고 적어뒀던
  헤더 주석을 "실기기에서 검증됨"으로 수정, 임시 비교용 스케치는 삭제.
- `car_game`(메인 버전)도 재업로드해서 동작 확인.
- 자세한 내용은 `memory.md` 13번 항목 참고.

With a board connected again, uploaded and verified what had only been
compiled last time. `firmware/examples/car_game_flicker_fix` (the
motion-flicker experiment) was flashed and tested on real hardware and
confirmed to work well, so its contents were merged into `car_game.ino`
(the "experimental, not yet verified" header comment updated to reflect
the now-confirmed fix) and the temporary comparison sketch deleted.
`car_game` (the main version) was also re-uploaded and confirmed working.
See `memory.md` item 13 for full detail.

### 2026-11-07

- `sand_timer`를 재업로드해서 동작 확인.
- `paint_touch_demo`를 다시 컴파일/검토하고 위 "앱 목록"에 5번째 앱으로
  추가. 세로 방향인 다른 4개 앱과 달리 **가로 방향**(320x240)이고,
  축이 뒤바뀐 별도의 터치 보정값을 쓴다는 점을 표에 명시함.

Re-uploaded `sand_timer` and confirmed it works. Recompiled/reviewed
`paint_touch_demo` and added it to the app list above as a 5th app -
noted explicitly that, unlike the other four, it's **landscape**
(320x240) and uses its own swapped-axis touch calibration rather than
the shared portrait one.
