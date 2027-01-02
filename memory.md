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

### 10. 페인트 데모: 팔레트/캔버스 경계 여백 추가 (완전히 동작 확인됨)

`firmware/examples/paint_touch_demo`에 팔레트(왼쪽 34px)와 캔버스 사이에
6px짜리 회색(`TFT_DARKGREY`) 데드존을 추가했습니다. 터치 좌표가 경계
부근에서 오차가 있어, 여백 없이는 캔버스 획이 팔레트로 잘못 인식되거나
그 반대의 경우가 생겼기 때문입니다. `drawCanvasDot()`이 원/지우개를
그릴 때 이 경계를 넘어가지 않도록 왼쪽을 잘라내며, `loop()`은 데드존
안의 터치는 무시합니다.

### 11. sand_timer 예제: 세로 방향 모래시계 카운트다운 타이머 (완전히 동작 확인됨)

`firmware/examples/sand_timer` — 독자적인 스케치(자체 `display.h`/`.cpp`
포함, `MADCTL=0x48`로 세로 방향 240x320)로, 다음 기능이 모두 실제
하드웨어에서 확인됨:

- 하단에 1/5/10/30/60분 선택 버튼 5개(7-세그먼트 스타일 자체 제작 숫자
  렌더링, "1"처럼 잉크가 좁은 숫자도 실제 잉크 폭 기준으로 정확히 중앙
  정렬).
- 상단에 부드러운 곡선(제곱근 이징)으로 그린 모래시계, 목(neck) 부분에
  MM:SS 카운트다운을 표시하는 테두리 박스가 있어 그 자체로 목의 위치
  표시 역할도 겸함.
- 매초 모래 높이가 갱신되지만, 전체를 다시 그리지 않고 **표면이 실제로
  이동한 행(row)만** 다시 칠해서 깜빡임을 최소화함(`drawSand()`는
  증분 갱신, `drawSandFull()`은 타이머 시작 시 한 번만 쓰는 전체 갱신).
  같은 이유로 시계 숫자도 박스 테두리는 한 번만 그리고(`drawClockFrame()`),
  분/초 숫자는 값이 바뀔 때만 다시 그림(`drawClockDigits()`).
- 목 부분 위/아래로 작은 노란 사각 파티클 4개가 150ms 간격으로 순환
  이동하며 "모래가 떨어지는" 느낌을 줌 — 실제 모래 더미 시뮬레이션이
  아니라 장식용 애니메이션.
- 화면(버튼 영역 아닌 곳)을 터치하면 타이머 일시정지/재개.
- 카운트다운 종료 시 화면 전체가 빨간색으로 바뀜.
- 화면 가장자리 깜빡임(다른 예제에서도 나타난 이슈, 9번 항목 참고)을
  가리기 위해 상/좌/우 가장자리에 3px 흰색 테두리를 그림(하단은 버튼
  테두리가 이미 덮음).
- 터치 보정은 세로 방향 기준으로 실측함(가로 예제와 달리 축이 바뀌지
  않음): `TS_X_LEFT≈200`, `TS_X_RIGHT≈915`, `TS_Y_TOP≈953`,
  `TS_Y_BOTTOM≈197`.

#### 버그 수정: 모래-시계 박스 겹침, 파티클이 빈 공간에서 계속 표시되던 문제

두 가지 문제를 함께 해결함:

1. 모래 채움 범위가 목(neck) 지점까지 그려졌는데, 시계 박스가 목보다
   넓어서(박스 104px vs 목 부근 통로 폭) 아래쪽 모래가 다 차오르면
   박스를 덮어버리고, 시간 비율 계산도 여전히 목 기준이라 위쪽 모래가
   실제로는 아직 남았는데도 시각적으로 훨씬 일찍 다 빠진 것처럼 보임.
   → 채움 범위와 시간 비율 계산 기준을 목이 아니라 **시계 박스 가장자리**
   로 바꿈(`topSandRowAt()`/`bottomSandRowAt()`), 박스를 절대 침범하지
   않으면서 카운트다운 진행률과 정확히 맞아떨어지게 함.
2. 위쪽 파티클 존은 박스에 가장 가까운, 가장 나중에 비는 구간이라 실제
   모래가 이미 다 빠진 뒤에도 파티클이 강제로 노란색을 계속 그려서
   "빈 곳에서 모래가 떨어지는" 것처럼 보였음. → 위쪽 파티클은 실제로 그
   위치에 모래가 남아있을 때만 그리도록 수정(`expectedChamberColor()`로
   실제 상태 확인). 아래쪽 파티클은 그대로 유지(착지 전 공중에 있는
   모래를 표현하는 것이므로 정상 동작).

#### 빌드/업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/sand_timer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/sand_timer
```

### 12. calculator 예제: 세로 방향 4칙연산 계산기 (완전히 동작 확인됨)

`firmware/examples/calculator` — sand_timer와 같은 방식(독자적 스케치,
자체 `display.h`/`.cpp`, 세로 방향, 같은 터치 보정값 재사용)으로 만든
간단한 계산기. 다음 기능이 실제 하드웨어에서 확인됨:

- 상단 70px 결과창 + 하단 4x4 숫자/연산자 버튼(7 8 9 ÷ / 4 5 6 × / 1 2 3
  − / C 0 . +) + 맨 아래 전체 폭 `=` 버튼(총 4x5 그리드).
- 숫자는 sand_timer와 동일한 7-세그먼트 방식, 연산자(`+ − × ÷ =`)와
  소수점은 사각형 조합으로 직접 그린 자체 제작 글리프.
- **값 기반 계산 + 텍스트 기반 표시를 병행**: 실제 연산은
  `displayValue`/`accumulator`/`pendingOp`로 값 단위로 처리하지만,
  화면에는 `exprBuf`라는 문자열 버퍼에 눌린 문자를 그대로 이어붙여
  "5+3"처럼 입력한 식 그대로 표시함. `=`를 누르면 이 버퍼가 계산
  결과 문자열로 통째로 교체됨.
- **연속 `=` 반복 계산**: `5+3=`로 8이 나온 뒤 `=`를 계속 누르면 마지막
  연산자/피연산자(+3)를 결과에 반복 적용(8→11→14...) — 일반적인
  계산기의 "constant" 동작과 동일. 숫자를 새로 입력하면 반복이 취소됨.
- **천단위 콤마**: 화면에 그릴 때만 정수부에 3자리마다 쉼표를 끼워
  넣음(`buildGroupedDisplay()`) — 저장된 값/문자열 자체는 건드리지
  않아 계산 로직에 영향 없음. 콤마는 소수점과 헷갈리지 않게 작은
  사각형+꼬리 모양의 별도 글리프로 표시.
- 유효자릿수 최대 7자리로 제한해 결과창 폭에 항상 들어맞게 함
  (`formatValue()`); 초과하거나 0으로 나누면 세그먼트로 그린 "Err"
  표시 후 `C`로 복구.
- 화면 가장자리 깜빡임 방지용 3px 흰색 테두리를 처음부터 포함
  (`drawScreenBorder()`/`refreshDisplayFrame()`) — 결과창은 매 입력마다
  다시 그려지므로 그 부분 테두리도 매번 함께 다시 그림.
- 버튼을 누르면 테두리가 노란색으로 잠깐 표시된 후 흰색으로 복귀.

#### 빌드/업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/calculator
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/calculator
```

### 13. car_game 예제: 세로 방향 5차선 자동차 회피 게임 (완전히 동작 확인됨)

`firmware/examples/car_game` — sand_timer/calculator와 같은 방식(독자적
스케치, 자체 `display.h`/`.cpp`, 세로 방향, 같은 터치 보정값 재사용).
다음 기능이 실제 하드웨어에서 확인됨:

- 상단 30px 점수 표시 + 중간 5차선 도로 + 하단 좌/시작/우 3버튼(4x5류
  레이아웃과 달리 3열 구성). 시작 버튼은 초록 테두리 + ▶ 아이콘, 좌/우
  버튼은 흰 테두리 + ◀▶ 아이콘(전부 사각형 조합으로 그린 삼각형 글리프).
- 차량: 파란색, 위쪽이 뾰족한 5각형(사각 몸체 + 삼각 코) 모양. 코 부분은
  타이트한 곡선을 위해 8단계로 한 행씩 그림 — 더 적은 단계(3단계)로 그린
  버전은 그리기 호출이 적어 가볍지만 각져 보여서 최종적으로는 8단계 유지.
- 장애물: 빨간색(위험) / 노란색(보너스, 약 5개 중 1개 확률)이 무작위
  차선에 생성되어 아래로 낙하. 최대 3개 동시 진행, 같은 차선에 이미
  떨어지는 장애물이 있으면 그 차선은 피해서 생성.
- **충돌 처리 분기**: 빨간 장애물과 부딪히면(장애물이 떨어지다 닿거나,
  버튼으로 차가 그 차선에 들어가거나) 게임 종료. 노란 장애물과 부딪히면
  게임이 끝나지 않고 대신 차량 색이 파랑/초록/시안/마젠타/흰색 중
  무작위로 바뀜(빨강·노랑·검정 제외, 장애물/도로와 안 헷갈리게).
- **마젠타 보호막**: 노란 블록으로 바뀐 색이 마젠타면 차량이 보호막
  상태가 되어(`carInvincible`) 빨간 장애물에 한 번 부딪혀도 게임이
  끝나지 않고 보호막만 소모되며 기본 파란색으로 돌아옴. 보호막이 있는
  동안은 색상과 무관하게 알아볼 수 있도록 차량 주위에 흰색 테두리
  링을 추가로 그림(`paintShieldRing()`).
- 점수: 장애물을 하나 피할 때마다(부딪히지 않고 도로 하단까지 통과하면)
  1점 증가. 10점 넘을 때마다 낙하 속도가 조금씩 빨라짐(상한 있음,
  `fallStep()`).
- **100점마다 반복되는 폭죽 축하 + 최종 1000점**: 점수가 100의 배수가
  될 때마다(`kMilestoneStep=100`) 게임을 멈추고(`STATE_WIN`) 도로를
  검은 화면으로 바꾼 뒤, 무작위 위치에서 8방향으로 퍼지는 작은 점들로
  이루어진 폭죽이 계속 터짐. 폭죽 색은 빨강/노랑/초록/시안/파랑/
  마젠타/흰색 중 매번 무작위로 선택되고, 최대 3개가 동시에 터질 수
  있음(`Firework` 구조체, `winTick()`/`trySpawnFirework()`/
  `paintFireworkRing()`). 삼각함수 없이 고정된 8방향 벡터로 구현.
  1000점(`kFinalScore`) 미만의 중간 단계에서 시작 버튼을 누르면
  점수는 유지한 채 도로/차량/장애물만 초기화되어 이어서 진행
  (`resumeGame()`, `resetRoundState()`로 `startGame()`과 로직 공유).
  1000점(최종 단계)에서 시작 버튼을 누르면 0점부터 완전히 재시작.
  (최초 구현은 100점에서 게임이 완전히 끝나는 단일 승리 조건이었으나,
  반복되는 중간 축하 + 1000점 최종 목표로 확장함.)
- 화면 가장자리 깜빡임 방지용 3px 흰색 테두리 처음부터 포함.

#### 버그 수정: 차량이 화면 하단에 너무 가까워서 "이미 지난 장애물"에도 걸리던 문제

차량이 도로 하단에서 6px 떨어진 위치에 있었는데, 장애물은 도로 하단
경계(`gameAreaBottom`)에서 클리핑되어 그 근처에서는 아주 얇게만 보임.
이 얇게 클리핑된 잔여 부분이 시각적으로는 차량보다 훨씬 아래에 있는
것처럼 보이지만, 실제 히트박스(차량 y범위와 장애물 y범위)는 몇 픽셀
정도 여전히 겹쳐 있어서 "이미 지나간 것처럼 보이는데 차선을 옮기면
걸리는" 것처럼 느껴졌음. → 차량을 도로 하단에서 30px 떨어진 위치로
올려서(`kCarBottomMargin`, 6→30) 충돌 판정 구간과 하단 클리핑 구간
사이에 여유를 둠.

#### 버그 수정: 장애물이 도로 하단 경계를 넘어 버튼 영역에 그려지던 문제

장애물 사각형이 도로 하단 경계(`gameAreaBottom`) 근처에 이르렀을 때
높이(24px)를 그대로 그리면, 남은 도로 공간이 24px보다 작은 순간부터
사각형의 아랫부분이 버튼 영역까지 삐져나가면서 버튼 배경을 빨간색으로
덮어쓰고 버튼 테두리까지 지워버림. → 그리기/지우기 높이를 도로 경계에서
정확히 잘리도록(clip) 계산하는 `clippedObstacleH()`를 추가해서 절대
버튼 영역을 침범하지 않게 함.

#### 성능 수정: 버튼 누를 때 블로킹 `delay()`로 인한 게임 정지

기존에는 버튼 디바운스를 위해 `delay(150)`으로 `loop()` 전체를
블로킹했는데, 이 동안 장애물 낙하/생성(`gameTick()`)도 같이 멈춰서
차선 이동 버튼을 누를 때마다 게임 전체가 150ms씩 정지하는 것처럼
보였음(사용자가 "화면 깜빡임이나 움직임이 멈춘다"고 보고). →
`millis()` 타임스탬프 기반 논블로킹 디바운스로 교체해서 버튼을 눌러도
게임 진행(낙하/생성/점수)이 멈추지 않게 함. 이동 버튼(좌/우)의 눌림
피드백(테두리 노란색→흰색 깜빡임)도 제거해서 누를 때마다 발생하던
불필요한 화면 갱신을 줄임(시작 버튼은 자주 안 눌리므로 유지).

이 최적화는 먼저 `firmware/examples/car_game_optimized`라는 별도
스케치로 만들어 기존 버전과 비교 검증한 뒤(차량 모양만 3단계로 바꿨다가
너무 각져 보여서 원래 8단계로 되돌림), 이 버전을 최종본으로 확정하고
`car_game`에 병합, 임시 비교용 스케치는 삭제함.

**중요**: 디스플레이 드라이버(`display.h`/`.cpp`)의 WR 스트로브
방식(매번 새로 핀을 조회하는, 느리지만 안전한 기법)은 이번 최적화에서
전혀 건드리지 않음 — 이는 이 패널의 화면 깨짐을 막기 위한 의도적인
선택으로, 캐시된 포인터 방식으로 "최적화"하면 예전에 겪었던 깨짐
문제가 재발함([`docs/known-issues.md`](docs/known-issues.md) 참고).

#### 다른 PC에서 작업한 내용 병합 + 마젠타 보호막 다듬기

다른 PC의 세션에서 `CLAUDE.md`(코드베이스 가이드 문서)와 car_game의
"보라색 보호막" 기능을 각각 커밋해 뒀고(보라색 보호막 커밋은 "실제
하드웨어에서 아직 검증 안 됨"이라고 명시), 이 세션에서 `git pull`로
그대로 받아옴(로컬에 충돌할 변경사항이 없어 fast-forward로 깔끔하게
반영됨). 이후 실제 하드웨어에서 검증하고 다듬은 과정:

1. 보라색 보호막을 업로드해서 테스트했더니 "보라색이 됐는데 빨간
   장애물에 부딪히면 게임이 끝난다"는 문제가 보고됨. 코드 로직 자체는
   `triggerGameOver()` 호출 전에 `carInvincible` 체크가 정확히 들어가
   있어 버그를 찾지 못함 — 대신 보호막 색(`TFT_PURPLE`, 0x8010)이
   마젠타(0xF81F)와 시각적으로 헷갈리기 쉽고, 이 패널이 시야각에 따라
   색이 변하는 것으로 이미 알려져 있어서(`docs/known-issues.md`) 실제로
   보라색이 아닌 다른 색이 나왔는데 육안으로 착각했을 가능성이 높다고
   판단함.
2. 이 애매함을 없애기 위해, 보호막이 활성화되어 있을 때 차량 주위에
   흰색 테두리 링을 추가로 그리도록 수정(`paintShieldRing()`, 색상과
   무관하게 보호막 유무를 명확히 표시).
3. 사용자 요청으로 보라색과 마젠타를 아예 하나로 통일 — 색상 목록에서
   `TFT_PURPLE`을 완전히 제거하고, 보호막을 부여하는 색을 마젠타로
   변경. 더 이상 쓰이지 않는 `TFT_PURPLE` 정의도 `display.h`에서 삭제.
4. 노란색(보너스) 블록 생성 확률을 10개 중 1개(10%)에서 5개 중
   1개(20%)로 상향.

#### 빌드/업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/car_game
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/car_game
```

#### 움직임 중 깜빡임 줄이기 (실기기 검증 완료, `car_game`에 병합됨)

사용자가 "전체적으로 움직이는 모션(장애물 낙하 등)에서 깜빡임처럼
보인다"고 보고 — 기존에 알려진 화면 가장자리 얇은 깜빡임(위 항목들,
`docs/known-issues.md`)과는 다른 증상. 원인 분석: 이 패널은 자체
GRAM을 동기화 없이 계속 스캔해서 보여주는데, 장애물이 한 칸 떨어질
때마다 "이전 위치 전체를 검정으로 지우기" + "새 위치 전체를 색으로
그리기"를 완전히 분리된 두 번의 버스 쓰기로 처리하고 있었음. 이
드라이버는 이 패널의 화면 깨짐을 막기 위해 일부러 느린(매번 핀을
새로 조회하는) WR 스트로브 방식을 쓰고 있어서(`docs/known-issues.md`),
그 "지우기↔그리기" 사이의 틈이 더 넓어지고, 패널이 하필 그 틈에
해당 줄을 스캔하면 깜빡이는 것처럼 보일 가능성이 있다고 판단함.

**시도한 수정**: 장애물의 낙하 속도(`fallStep()`, 3~9px)가 장애물
높이(24px)보다 항상 훨씬 작기 때문에, 이전 사각형과 새 사각형은
대부분 겹침. 겹치지 않는 윗부분 한 줄(`step`만큼)만 검정으로 지우고,
나머지 겹치는 영역은 지우는 과정 없이 새 사각형을 그리는 한 번의
쓰기로 바로 덮어씀 — 겹치는 영역이 "잠깐 비어있는" 상태를 거치지
않게 해서 깜빡임 노출 시간을 줄이는 시도. WR 스트로브 타이밍 자체는
전혀 건드리지 않음(CLAUDE.md에서 금지한 부분).

기존 `car_game`과 비교 검증하기 위해 별도 스케치
`firmware/examples/car_game_flicker_fix`로 복사해서 수정 — 기존
`car_game`은 손대지 않음(이전 `car_game_optimized` 실험과 같은 패턴).
다음 세션에서 보드가 연결된 상태로 업로드/실기기 테스트를 진행한 결과
"잘 작동한다(works well)"고 확인됨 → `car_game_flicker_fix`의 내용을
`car_game.ino`로 그대로 옮기고 임시 비교용 스케치는 삭제, "실험적"이라고
적어뒀던 헤더 주석도 "실기기에서 검증됨"으로 정리.

### 14. car_dealer 예제: 중고차 매장 게임 + 이 프로젝트 최초의 텍스트 폰트 (완전히 동작 확인됨)

`firmware/examples/car_dealer` — sand_timer/calculator/car_game와 같은
방식(독자적 스케치, 자체 `display.h`/`.cpp`, 세로 방향, 같은 터치
보정값 재사용). 다음 기능이 실제 하드웨어에서 확인됨:

- **5x15(75칸) 주차장 그리드**로 시작, 모든 칸이 처음부터 랜덤한 차로
  채워짐. 칸이 차 있으면 파란색+제조사 첫 글자 1개 표시, 비어있으면
  검정색.
- 칸을 선택하면 **상세 화면**으로 전환: MAKE, MODEL, YEAR, MILES, MPG,
  ACCIDENT(YES/NO), PRICE 7개 항목을 보여주고, 하단에 SELL(초록 테두리)
  / CANCEL(흰 테두리) 버튼.
- 동작 흐름(요청 문구가 다소 모호해서 다음과 같이 해석해서 구현):
  - 차 있는 칸 선택 → 기존 정보 그대로 표시. SELL → 칸이 빈칸(검정)이
    되고 그리드로 복귀. CANCEL → 변화 없이 그리드로 복귀.
  - 빈 칸 선택 → **그 자리에서 즉시 새 차량을 랜덤 생성**하고 같은
    상세 화면 표시. SELL/CANCEL 동작은 위와 동일(SELL을 누르면 방금
    생성한 차도 다시 빈칸으로 되돌아감).
- **차량 데이터**: 제조사 10개, 각 제조사마다 모델 3개씩(예: TOYOTA →
  COROLLA/CAMRY/RAV4, HYUNDAI → ELANTRA/SONATA/TUCSON) — 처음엔
  제조사·모델이 1:1로 고정된 조합 10개뿐이었으나, 제조사별로 모델이
  하나뿐이라는 피드백을 받고 제조사별 모델 목록(`cardb::Make` 구조체,
  `name`/`models`/`modelCount`)으로 바꿈. 차량 생성 시 제조사를 먼저
  무작위로 고르고, 그 제조사의 모델 목록 안에서만 다시 무작위로
  골라서 "FORD인데 모델명이 SOUL" 같은 비현실적인 조합은 나오지 않게
  함. 연식 2008~2023, 연비 15~45, 주행거리 5,000~150,000마일, 사고이력
  25% 확률은 그대로 — 모두 미리 정의된 값 범위(사전 "데이터베이스")에서
  무작위로 뽑음.
- **예상가격**: 별도로 저장하지 않고 연식/주행거리/사고이력으로부터
  매번 계산(`computePrice()`) — RAM을 아끼기 위한 선택. 기준가
  2,000만원에서 시작해 1년마다 80만원, 주행거리 1,000마일당 5만원,
  사고 있으면 150만원을 차감하고 최저 50만원으로 하한선을 둠. 화면에는
  천원 단위로 줄이고 천단위 콤마를 붙여 표시(예: "19,750 K") — 자세한
  경위는 아래 참고.

#### 이 프로젝트 최초의 텍스트 렌더링: 직접 만든 5x7 픽셀 폰트

지금까지의 예제들은 숫자만(7-세그먼트 방식) 그렸을 뿐 실제 영문
텍스트(자동차 이름, 항목 라벨 등)를 그린 적이 없었음. 이 예제부터
필요해져서, 라이브러리를 새로 들이는 대신(이 프로젝트의 "디스플레이
라이브러리 없음" 방침 유지) A-Z/0-9/공백/콜론/쉼표/마침표로 이루어진
5x7 비트맵 폰트를 직접 만들어 넣음:

- 각 글자는 7행 × 5비트로 손으로 직접 인코딩(이진 리터럴 `0b01110`
  형태로 작성해서 손으로 그린 모양과 코드가 1:1로 대응하도록 함).
- `drawChar()`는 한 행 안에서 연속으로 켜진 픽셀을 하나의
  `displayFillRect()` 호출로 합쳐서 그림 — car_game 성능 조사에서 배운
  교훈(디스플레이 드라이버 호출당 오버헤드가 크다는 것)을 반영해서,
  텍스트 양이 많은 이 예제에서 미리 최적화해 둠.
- 대문자만 지원(간단하게 유지하기 위해 소문자는 구현하지 않음).

#### 예상가격 표시 단위를 놓고 여러 차례 조정한 경위

1. 처음엔 달러(`$`) 단위로 구현.
2. 사용자 요청으로 원화로 변경 — 기준가/차감액을 1000배 정도 키워서
   원화 단위에 맞는 숫자 범위(50만원~2,000만원)로 재조정.
3. 원화 숫자가 커서(예: 19750000) 읽기 어려워짐 → 쉼표 폰트 글리프를
   추가하고 3자리마다 콤마를 넣는 `formatWithCommas()` 함수 작성
   (calculator 예제의 콤마 표시 로직과 같은 방식).
4. 자릿수를 줄여달라는 요청으로 천원 단위로 나눠서 표시(예:
   "19,750,000 WON" → "19,750 K.KRW"). 다만 "K.KRW"까지 붙이면 값 칸
   폭(110px)에 비해 너무 길어서(최대 15자, scale 2 기준 144px) 다른
   항목보다 작은 글자 크기(scale 1)로 표시할 수밖에 없었음.
5. 다른 항목과 글자 크기를 맞춰달라는 요청으로, 단위를 "K.KRW"에서
   "K"로 더 줄여서(최대 8자, 96px) 다른 항목과 같은 크기(scale 2)로
   표시하도록 최종 수정. 마침표(`.`) 폰트 글리프도 이 과정에서 추가함
   (나중에 "K"만 쓰게 되면서 실제로는 안 쓰이지만, 폰트 완성도를 위해
   유지).

#### 이전 예제들에서 겪은 화면 오류를 처음부터 반영한 부분

- 화면 가장자리 깜빡임 방지용 흰 테두리: 그리드 화면은 4변 전체(버튼이
  없어서), 상세 화면은 위/좌/우만(아래는 버튼이 덮음) — 화면을 지울
  때마다 다시 그림.
- 블로킹 `delay()` 없이 `millis()` 기반 논블로킹 터치 디바운스로 처음부터
  작성 (car_game에서 겪었던 "버튼 누르면 멈추는" 문제 재발 방지).
- 셀 크기가 화면 크기에 정확히 맞아떨어지게 계산(5×48=240,
  15×21=315≤320)해서 칸이 화면 밖으로 나가거나 다른 영역을 침범할
  가능성을 애초에 차단.

#### RAM 사용량 참고 → PROGMEM 적용으로 해결

컴파일 시 RAM 1,232~1,260 bytes(약 60~61%, 전체 2,048 bytes 중) 사용 —
75칸 데이터(칸당 6 bytes)와 폰트 테이블(글자당 7 bytes) 때문에 다른
예제들보다 여유가 적은 편(free 792~816 bytes)이었음. 제조사별 모델
3개로 늘린 뒤에는 1,531 bytes(74%, free 517 bytes)까지 올라감 — 모델
이름 문자열과 칸당 데이터가 1바이트(`combo` → `make`+`model`) 늘어난
만큼 커짐.

이후 사용자가 "아두이노 공간이 계속 부족해진다, SD카드 슬롯을 활용할
수 있나" 질문 → SD카드는 느리고(폰트처럼 자주 읽는 데이터엔 부적합)
라이브러리 자체도 RAM(섹터 버퍼 512 bytes)을 먹어서 역효과 가능성이
있다고 판단, 대신 **PROGMEM**(상수 데이터를 RAM이 아니라 플래시에
저장)을 먼저 적용하기로 함:

- 폰트 글리프 테이블(38글자 × 7 bytes = 266 bytes)을 `PROGMEM`으로
  이동, `drawChar()`에서 `pgm_read_byte()`로 읽도록 수정.
- 제조사/모델 이름 문자열 전체(제조사 10개 + 모델 30개)를 각각
  `PROGMEM` 문자열로 선언. 포인터 배열(`kToyotaModels[]` 등)과
  `Make` 구조체 배열(`kMakes[]`) 자체는 코드 변경을 최소화하기 위해
  그대로 RAM에 둠 — 실제 글자 바이트만 플래시로 옮긴 것. 화면에
  표시할 때는 `strcpy_P()`로 임시 스택 버퍼에 복사해서 기존
  `drawText()`/`drawInfoLine()`을 그대로 재사용(폰트 코드 자체를
  PROGMEM 인식용으로 중복 작성하지 않음). 한 글자만 필요한 그리드
  힌트는 `pgm_read_byte()`로 직접 읽음.

**결과**: RAM 1,531 bytes(74%) → 993 bytes(48%)로 538 bytes 절약(여유
517 → 1,055 bytes), 플래시는 거의 그대로(26%, PROGMEM은 데이터를
플래시의 다른 섹션으로 옮기는 것뿐이라 추가 비용이 거의 없음). 다른
예제들과 비슷한 수준의 여유를 되찾음.

#### 빌드/업로드

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/car_dealer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/car_dealer
```

### 15. gomoku 예제: 2인 대전 오목 (완전히 동작 확인됨)

- `firmware/examples/gomoku`, 세로 방향, 15×15 판(교차점 간격 15px).
- 간격이 좁아 저항막 터치로는 한 번에 착수하기 어려우므로, 첫 터치는
  커서만 옮기고 OK 또는 같은 자리 재터치로 착수.
- UNDO, 두 번 눌러야 초기화되는 NEW, 5개 이상이면 승리(렌주 금수 없음).
- 터치는 20ms 안정화 후 재측정하고, 한 번 누를 때 한 동작만 처리.
- 플래시 22%, SRAM 27%.

### 16. gomoku 1인용 모드: 패턴 점수 방식 AI (완전히 동작 확인됨)

- 시작 화면에서 1인/2인 선택, 1인은 흑(선공)/백 선택. NEW는 메뉴로 복귀.
- `ai.cpp`: 빈칸마다 공격·수비 패턴 점수를 매겨 최고점에 착수(탐색 없음).
  Arduino에 의존하지 않아 PC에서도 시험 가능.
- 1인용 UNDO는 내 수와 컴퓨터의 응수를 함께 무름.
- PC 시험: 승리 우선, 4/열린 3/띄운 3/가장자리 4 막기 통과. AI끼리 200판은
  흑이 전부 승리.
- 플래시 28%, SRAM 31%.
- 이후 난이도 하향: 복합 위협(4-3, 쌍삼) 미인식, 수비 가중치 절반, 4번 중
  1번 수비 생략, 점수에 무작위 변화. 승리와 4 막기는 항상 수행. PC 시험에서
  이전 AI 상대로 200판 중 흑 25승, 백 6승, 열린 3은 1000번 중 724번 막음.
- 초보자용으로 추가 하향: 수비 생략 2번 중 1번, 수비 가중치 1/4, 무작위 변화
  최대 +100%. PC 시험에서 직전 AI 상대로 200판 중 흑 88승, 백 34승, 열린 3은
  1000번 중 492번 막음.
- 한 단계 더 하향(수비 4번 중 1번, 무작위 +200%). 단계별 파라미터 표는
  `docs/gomoku-ai.md`.

### 17. bowling 예제: 10프레임 볼링 (완전히 동작 확인됨)

- `firmware/examples/bowling`, 세로 방향. 터치 두 번(위치, 방향)으로 투구.
- `lane.cpp`(원 충돌 물리), `score.cpp`(점수)는 Arduino에 의존하지 않아 PC
  시험 가능.
- PC 시험에서 공이 핀에 밀려 거의 멈추면 투구가 끝나지 않는 문제를 발견해,
  공은 항상 전진하도록 수정.
- 플래시 34%, SRAM 21%.

### 18. marbles 예제: 구슬치기

- `firmware/examples/marbles`, 세로 방향, 컴퓨터 상대/2인. 겨누고 힘 막대를
  멈춰 쏜다.
- 실기기에서 해 본 의견으로 난이도를 여러 번 조정. 마지막 조정(사람 구슬
  2배 무게, 컴퓨터는 약한 힘) 결과는 따로 확인받지 않음.
- 같은 무게의 구슬은 정면으로 맞으면 그 자리에 서므로, 사람 구슬을 무겁게 함.
- PC 시험: 첫 샷 획득 비율 사람 65%(정확히 겨눈다고 가정), 컴퓨터 33%.

### 19. vacuum 예제: 청소기

- `firmware/examples/vacuum`, 세로 방향. 터치로 청소기를 움직여 먼지 흡수.
- 충전대에서 충전하며 청소기 먼지를 충전대 먼지통으로 옮김. 그 통이 차면
  사람이 나타나고, 터치로 사람을 움직여 쓰레기통에 비움.
- 실기기 의견으로 배터리·먼지통 크기와 비우는 방식을 조정. 마지막 버전의
  동작 결과는 따로 확인받지 않음.
- 이후 추가: 5단계(가구 장애물, 4단계부터 고양이), 배터리 45초, 방전 시 단계
  재시작, 가구 색별 충돌 감점. 업로드까지만 확인.

### 20. cooking 예제: Yummy Chef

- `firmware/examples/cooking`, 세로 방향. 재료 고르기, 썰기, 달걀 깨기, 볶기,
  부치기 5단계 × 4번, 한 번에 5점.
- PC에서 화면·터치를 흉내 내 확인: 모두 맞히면 100점, 안 하거나 틀리면 0점
  (각 300판). 첫 버전(오므라이스 1가지)은 실기기에서 동작 확인.
- 이후 확장: 요리 20가지(`kDishList` 표), 요리당 25번 × 4점, 장보기 외우기,
  문지르기·붓기·담기 추가. PC에서 20가지 모두 100점/0점, 20판 안에 중복 없음
  확인. 확장판은 실기기에서 업로드까지만 확인.

### 21. driving_test 예제: 운전면허 시험장

- `firmware/examples/driving_test`, 세로 방향. 언덕, 신호, 돌발, 가속, 후진
  주차, 선 밟기를 채점해 70점 이상 합격. 가운데 세로 기어 레버, 길 안내 화살표.
- 실기기 의견으로 고친 것: 터치가 잠깐 끊기면 언덕 3초가 초기화되던 문제,
  레버 보호 벽에 차가 얼어붙던 문제, 평지에서는 손을 떼면 정지하고 언덕에서만
  뒤로 미끄러지게 변경.
- PC 자동 운전으로 200번 감점 없이 완주 확인. 마지막 버전의 실기기 결과는
  따로 확인받지 않음.

### 22. driving_3d 예제: 3D 운전 교실

- `firmware/examples/driving_3d`, 세로 방향. 운전석 시점의 도로를 줄마다 색이
  바뀐 구간만 다시 칠해 그림. 보드에서 잰 갱신 시간은 장애물 추가 후 평균
  80ms.
- 저항막 터치는 두 점을 동시에 읽지 못해, 페달은 한 번 치면 유지되고 손가락은
  핸들만 잡는 방식.
- 실기기에서 "오른쪽이 안 돌아감": 터치 값은 정상(오른쪽 끝 x=227)이었고,
  곡선에서 바깥으로 미는 힘이 작은 핸들 각도보다 셌음. 곡선 안쪽으로 꺾는
  동안에는 밀지 않게 수정.
- 장애물 6개 추가. PC 자동 운전 100번 감점 없이 완주. 장애물 버전은 실기기에서
  업로드까지만 확인.
- 아키나 밤 내리막 레이스 추가(첫 화면에서 선택, 5연속 헤어핀, 기록 측정).
- "차가 뒤로 가" 의견: 레이스 화면이 한 장에 평균 107ms라 도로 무늬가 거꾸로
  흐르는 착시 가능 → 무늬 이동량을 제한. 이어서 충돌 때 튕기며 뒤로 가는
  느낌 → 가드레일을 긁으며 전진하게 변경. 마지막 수정은 업로드까지만 확인.

### 23. SD 카드 앱 선택기

- `firmware/launcher`: 4KB SD 부트로더(2978바이트)와 앱 선택 메뉴. 전원 켜기/
  리셋 때 `LAUNCHER.BIN`을 플래시에 쓰고, 고른 앱을 다시 써서 실행.
- simavr와 가상 SD 카드로만 확인(FAT32/SDHC, FAT16/SDSC, 앱 12개, 쓰기 중 전원
  차단, 카드 없음, USB 업로드). 실기기 확인, 부트로더 굽기, SD 배선 확인은 아직.

### 24. 요리와 청소기를 합친 앱 2종

- `chef_vacuum`: 요리 뒤에 청소, 먼지 100/150/200/250/300개. 실기기에는
  업로드까지만 확인.
- `cook_clean`: 첫 화면에서 두 게임 중 선택. 실기기에는 업로드까지만 확인.
  에뮬레이터에서 5단계까지 돌렸고 가장 깊게 쓸 때도 RAM 465바이트 남음.
- 먼지 300개면 정적 변수를 빼고 남는 RAM이 600바이트 안팎.

### 25. kitchen 앱과 주제별 조합 검토

- `kitchen`: 요리 후 청소 / 요리 / 청소 중 선택(27,522바이트). 에뮬레이터에서는
  메뉴와 각 항목의 첫 화면까지 확인, 업로드 안 함.
- SD 없이 내장 메모리에 묶는 주제별 조합 추정표를 README에 정리.

### 26. driving, home_drive 조합 앱

- `driving`: 운전면허 + 3D 운전. 글자를 플래시로 옮겨 RAM 해결(27,736바이트).
  에뮬레이터 확인, 업로드 안 함.
- `home_drive`: 요리 + 청소기 + 운전면허. 37,030 → 31,956바이트(컴파일 옵션,
  그림을 표로, 터치 공유, 16비트 난수). 그림 44개 화면은 원본과 픽셀 동일.
  에뮬레이터에서 청소 5단계 RAM 여유 211바이트. 실기기에는 업로드까지만 확인.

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

### 10. Paint demo: added a palette/canvas boundary gap (fully confirmed working)

Added a 6px grey (`TFT_DARKGREY`) dead zone between the palette (left
34px) and the canvas in `firmware/examples/paint_touch_demo`. Touch
coordinates have some error near the boundary, so without a gap a canvas
stroke could register as a palette tap or vice versa. `drawCanvasDot()`
clips its left edge so a pen/eraser stroke can't bleed across the
boundary, and `loop()` ignores touches that land inside the dead zone.

### 11. sand_timer example: portrait hourglass countdown timer (fully confirmed working)

`firmware/examples/sand_timer` - a standalone sketch (own
`display.h`/`.cpp`, `MADCTL=0x48` for portrait 240x320), with all of the
following confirmed on real hardware:

- Five preset duration buttons (1/5/10/30/60 min) along the bottom,
  using a custom 7-segment-style digit renderer that centers by actual
  ink width (so a narrow digit like "1" still looks centered).
- A hourglass drawn with a smoothed, sqrt-eased curve at the top; the
  neck holds a bordered box showing the MM:SS countdown, doubling as the
  neck's visual marker.
- The sand level is redrawn every second, but only the rows where the
  surface actually moved get repainted - not the whole chamber - to
  minimize flicker (`drawSand()` is the incremental per-tick update,
  `drawSandFull()` is the one-time full redraw used when a timer starts).
  The clock box border/colon are likewise drawn once
  (`drawClockFrame()`), and the minute/second digits are only redrawn
  when their value actually changes (`drawClockDigits()`).
- Four small yellow particles cycle through short zones just above/below
  the clock box every 150ms, giving a "falling sand" impression - purely
  decorative, not a real sand simulation.
- Touching the screen outside the button row pauses/resumes the timer.
- The whole screen flashes red when the countdown reaches zero.
- A 3px white border is drawn along the top/left/right screen edges to
  mask the same edge-flicker issue seen elsewhere (see item 9); the
  bottom edge is already covered by the button row's own borders.
- Touch calibration was measured directly in portrait orientation (axes
  are NOT swapped here, unlike the landscape examples):
  `TS_X_LEFT≈200`, `TS_X_RIGHT≈915`, `TS_Y_TOP≈953`, `TS_Y_BOTTOM≈197`.

#### Bug fixes: sand covering the clock box, particles showing over already-empty sand

Two related problems, fixed together:

1. The sand fill range extended all the way to the neck point, but the
   clock box is wider than the pinched passage there (104px vs the
   narrow neck), so a fully-risen bottom pile painted right over the box
   - and the fraction-to-pixel mapping was still scaled to the
   neck-to-cap distance, so the top chamber looked fully drained well
   before the countdown actually finished. Fixed by rescaling both the
   fillable range and the fraction math to stop at the **clock box's
   edges** instead of the neck (`topSandRowAt()`/`bottomSandRowAt()`),
   so the fill can never touch the box and stays in sync with the actual
   time remaining.
2. The top particle zone sits right next to the box - the last part of
   the pile to drain - so once the real sand there was gone, the
   particles kept forcing yellow anyway, looking like sand falling out
   of empty space. Fixed by only drawing a top-zone particle when that
   row genuinely still has sand (checked via `expectedChamberColor()`).
   Bottom-zone particles are left unconditional, since they represent
   sand still in transit before landing - showing them ahead of the bulk
   fill there is correct.

#### Build/upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/sand_timer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/sand_timer
```

### 12. calculator example: portrait 4-function calculator (fully confirmed working)

`firmware/examples/calculator` - a simple calculator built the same way
as sand_timer (standalone sketch, own `display.h`/`.cpp`, portrait,
reusing the same touch calibration). Confirmed working on real hardware:

- A 70px readout at the top plus a 4x4 digit/operator grid below it
  (7 8 9 ÷ / 4 5 6 × / 1 2 3 − / C 0 . +) plus a full-width `=` button
  on a fifth row (4x5 grid total).
- Digits use the same 7-segment scheme as sand_timer; the operators
  (`+ - * / =`) and the decimal point are custom glyphs built from plain
  rectangles.
- **Value-based computation alongside text-based display**: the actual
  arithmetic runs on `displayValue`/`accumulator`/`pendingOp` as values,
  but the readout shows `exprBuf`, a text buffer that mirrors the literal
  button presses (e.g. "5+3"). Pressing "=" replaces that buffer wholesale
  with the formatted result string.
- **Repeated "=" redoes the last operation**: after "5+3=" gives 8,
  pressing "=" again reapplies the last operator/operand (+3) to the
  result (8→11→14...), matching a typical calculator's "constant"
  behavior. Typing a new digit cancels the repeat.
- **Thousands-comma grouping**: commas are inserted into the integer part
  only at draw time (`buildGroupedDisplay()`) - the stored value/string
  itself is untouched, so the arithmetic is unaffected. The comma glyph
  (a small square with a tail) is deliberately distinct from the decimal
  point so the two aren't confused.
- Results are capped at 7 significant digits so they always fit the
  readout width (`formatValue()`); overflow or divide-by-zero shows a
  segment-drawn "Err" until cleared with `C`.
- Includes the 3px white edge-flicker border from the start
  (`drawScreenBorder()`/`refreshDisplayFrame()`) - the readout redraws on
  every keystroke, so its share of the border is redrawn every time too.
- Pressing a button briefly highlights its border yellow, then restores
  white.

#### Build/upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/calculator
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/calculator
```

### 13. car_game example: portrait 5-lane car-dodging game (fully confirmed working)

`firmware/examples/car_game` - built the same way as sand_timer/
calculator (standalone sketch, own `display.h`/`.cpp`, portrait, reusing
the same touch calibration). Confirmed working on real hardware:

- A 30px score bar at the top, a 5-lane road in the middle, and a 3-button
  row at the bottom (left/start/right, a 3-column layout rather than the
  4/5-column grids in the other examples). The start button has a green
  border and a play-triangle icon; left/right have white borders and
  arrow icons (all built from plain-rectangle triangle glyphs).
- The car: blue, a pentagon shape (rectangular body plus a pointed nose
  on top). The nose is drawn one row at a time (8 steps) for a smooth
  point - a cheaper 3-step version was tried but looked visibly blocky,
  so the smooth version was kept as final.
- Obstacles: red (hazard) or yellow (bonus, about 1 in 5 spawns) at
  random lanes, falling downward. Up to 3 active at once; spawning avoids
  a lane that already has an active obstacle.
- **Branching collision handling**: hitting a red obstacle (either it
  falls into the car, or the car moves into its lane via the buttons)
  ends the game. Hitting a yellow one doesn't - instead the car's color
  randomizes among blue/green/cyan/magenta/white (excluding red/yellow/
  black so it never blends into the obstacles or the road).
- **Magenta shield**: if the yellow pickup rolls magenta, the car becomes
  shielded (`carInvincible`) and survives one hit from a red obstacle -
  the hit just consumes the shield and reverts the car to its default
  blue instead of ending the game. While shielded, a white outline ring
  is drawn around the car (`paintShieldRing()`) so the state is
  unmistakable regardless of body color.
- Score: +1 for every obstacle dodged (passed without a collision). Every
  10 points, the fall speed ticks up a little (capped, see `fallStep()`).
- **A repeating fireworks celebration every 100 points, up to a final
  1000**: reaching a multiple of 100 (`kMilestoneStep=100`) stops the
  game (`STATE_WIN`), clears the road to black, and keeps launching small
  8-point fireworks bursts at random positions - each a random color from
  red/yellow/green/cyan/blue/magenta/white, up to 3 bursts active at once
  (`Firework` struct, `winTick()`/`trySpawnFirework()`/
  `paintFireworkRing()`). Built from 8 fixed direction vectors instead of
  trig. Pressing start at any milestone below 1000 (`kFinalScore`)
  resumes with the score kept and the road/car/obstacles reset
  (`resumeGame()`, sharing `resetRoundState()` with `startGame()`);
  pressing start at 1000 fully restarts from zero. (The original version
  ended the game outright at a single 100-point win condition; this
  extends it to repeating mid-game celebrations with a 1000-point final
  goal.)
- Includes the 3px white edge-flicker border from the start.

#### Bug fix: the car sat too close to the bottom edge, catching "already-passed" obstacles

The car sat only 6px above the road's bottom edge, but obstacles are
clipped right at that edge, so near it they render as only a thin sliver
- visually well below the car. The actual hitboxes still overlapped by a
few pixels at that point though, so moving lanes there felt like getting
caught by a block that had already passed. Fixed by raising the car to
30px above the bottom edge (`kCarBottomMargin`, 6→30), giving clear
separation between the collision zone and the clipped bottom sliver.

#### Bug fix: obstacles drawing past the road into the button row

Drawing an obstacle at its full height (24px) once it got close to the
road's bottom edge (`gameAreaBottom`) let its rectangle extend into the
button row once the remaining road space was less than 24px - painting
red over the button background and erasing the button borders. Fixed
with `clippedObstacleH()`, which clips the draw/erase height exactly at
the road's bottom edge so it can never spill into the buttons.

#### Performance fix: a blocking delay() on every button press froze the game

Button debouncing used to block the whole `loop()` with `delay(150)`,
which also froze obstacle falling/spawning (`gameTick()`) for that same
window - reported as the game stalling every time a lane-change button
was pressed. Replaced with a `millis()`-timestamp-based non-blocking
debounce, so gameplay keeps running while a press is being debounced.
Also dropped the move buttons' press feedback (a border flash from white
to yellow and back), which was an extra pair of full-border redraws on
every single press (the start button, pressed far less often, keeps it).

This was first built and verified as a separate comparison sketch,
`firmware/examples/car_game_optimized` (where the car's nose was also
tried at 3 steps before being reverted to 8, per above), then adopted as
the new baseline for `car_game` and the temporary sketch deleted.

**Important**: none of this touched the display driver
(`display.h`/`.cpp`)'s WR-strobe technique (re-resolving the pin lookup
on every call instead of caching a pointer) - that's a deliberate,
hardware-necessary tradeoff for this panel, documented in
[`docs/known-issues.md`](docs/known-issues.md). "Optimizing" it back to a
cached pointer is exactly what caused the original garbled-display
problem.

#### Merging work from another machine + refining the magenta shield

A session on another PC had committed `CLAUDE.md` (a codebase-guidance
doc) and car_game's "purple shield" feature separately (the shield commit
explicitly noted it was "not yet flashed/verified on real hardware").
This session pulled both in with `git pull` - a clean fast-forward, no
local changes to conflict with - then verified and refined on real
hardware:

1. Uploading and testing the purple shield surfaced a report of "the car
   turned purple, but hitting a red obstacle still ended the game."
   Static review found the collision logic correctly checked
   `carInvincible` before calling `triggerGameOver()` in both places, so
   no code bug was found - the more likely explanation was that the
   shield color (`TFT_PURPLE`, 0x8010) looks close enough to magenta
   (0xF81F) to be mistaken for it, especially since this panel's colors
   are already known to shift with viewing angle
   (`docs/known-issues.md`) - so the roll may well have not actually been
   purple.
2. To remove that ambiguity, added a white outline ring around the car
   whenever the shield is active (`paintShieldRing()`), making the state
   unmistakable regardless of body color.
3. Per user request, unified purple and magenta into a single color
   entirely - removed `TFT_PURPLE` from the color pool and made magenta
   the shield-granting color instead. Deleted the now-unused
   `TFT_PURPLE` definition from `display.h`.
4. Raised the yellow (bonus) block spawn rate from 1-in-10 (10%) to
   1-in-5 (20%) per user request.

#### Build/upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/car_game
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/car_game
```

#### Reducing flicker during motion (verified on hardware, merged into `car_game`)

The user reported flicker that "looks like it's in the overall moving
motion (falling obstacles, etc.)" - distinct from the already-known thin
edge flicker covered above (`docs/known-issues.md`). Suspected cause:
this panel scans its own GRAM out continuously with no sync to our
writes, and falling obstacles were being erased (a full black fill at
the old rect) and redrawn (a full color fill at the new rect) as two
fully separate bus writes every tick. This driver deliberately uses a
slower WR-strobe technique (re-resolving the pin lookup every call,
instead of caching a pointer) to avoid corrupting this exact panel
(`docs/known-issues.md`), which widens the gap between those two writes
- if the panel's scan-out happens to land in that gap, the row shows
briefly blank, which could read as flicker.

**Fix tried**: since an obstacle's fall step (`fallStep()`, 3-9px) is
always much smaller than its own height (24px), the new rect overlaps
most of the old one. Only the sliver of the old rect the new rect won't
cover gets erased; the overlapping region goes straight from old color
to new color in a single write instead of passing through a blank state.
The WR-strobe timing itself was left completely untouched (CLAUDE.md
forbids changing that).

Built as a separate sketch, `firmware/examples/car_game_flicker_fix` (a
full copy, with `car_game` itself left untouched), to compare against the
known-working version - same pattern as the earlier `car_game_optimized`
experiment. In a later session, with a board connected, it was flashed
and tested on real hardware and confirmed to work well. Its contents
were then copied into `car_game.ino` (the "experimental, not yet
verified" header comment updated to reflect the now-confirmed fix) and
the temporary comparison sketch deleted.

### 14. car_dealer example: used-car-lot game + this project's first text font (fully confirmed working)

`firmware/examples/car_dealer` - built the same way as sand_timer/
calculator/car_game (standalone sketch, own `display.h`/`.cpp`, portrait,
reusing the same touch calibration). Confirmed working on real hardware:

- A **5x15 (75-space) parking-lot grid**, every space stocked with a
  randomly generated car from the start. An occupied space shows blue
  plus one letter (the make's first initial); an empty one is black.
- Tapping a space opens a **detail screen**: MAKE, MODEL, YEAR, MILES,
  MPG, ACCIDENT (YES/NO), and PRICE, with SELL (green border) / CANCEL
  (white border) buttons at the bottom.
- Interaction flow (the request's wording was a little ambiguous, so this
  is the interpretation implemented):
  - Tapping an occupied space shows its existing data as-is. SELL empties
    it (drawn black) and returns to the grid; CANCEL returns unchanged.
  - Tapping an empty space **immediately generates a new random car**
    right there and shows the same detail screen. SELL/CANCEL behave the
    same way (SELL on a just-generated car puts it right back to empty).
- **Car data**: 10 makes, each with its own list of 3 models (e.g.
  TOYOTA -> COROLLA/CAMRY/RAV4, HYUNDAI -> ELANTRA/SONATA/TUCSON) -
  originally a flat list of 10 fixed 1:1 make/model combos, changed
  after feedback that every make only ever showed one model. Generating
  a car now rolls the make first, then rolls a model from within just
  that make's list (`cardb::Make` struct: `name`/`models`/`modelCount`),
  so it can never produce an unrealistic pairing like a Ford Soul. Year
  2008-2023; MPG 15-45; mileage 5,000-150,000 miles; 25% chance of an
  accident are unchanged - all randomized from pre-defined ranges (the
  "database").
- **Estimated price**: not stored, computed on the fly from
  year/mileage/accident (`computePrice()`) to save RAM. Starts at 20
  million won, minus 800,000 won per year of age, minus 50,000 won per
  1,000 miles, minus 1.5 million won for an accident, floored at 500,000
  won. Shown in thousands with comma grouping (e.g. "19,750 K") - see
  below for how that display format evolved.

#### This project's first real text rendering: a hand-authored 5x7 pixel font

Every earlier example only ever drew digits (via the 7-segment scheme) -
none had needed actual English text (car names, field labels) before
this one. Rather than pulling in a display/text library, a small 5x7
bitmap font (A-Z, 0-9, space, colon, comma, period) was hand-authored,
consistent with this project's "no display library" approach:

- Each glyph is hand-encoded as 7 rows of 5 bits, written as binary
  literals (`0b01110`) so the code reads the same as the letter's drawn
  shape.
- `drawChar()` merges consecutive lit pixels within a row into a single
  `displayFillRect()` call - a lesson carried over from the car_game
  performance investigation (per-call driver overhead adds up), applied
  proactively here since this sketch draws far more text than any other.
- Uppercase only, to keep the font small.

#### Several rounds of adjusting the price display unit

1. Started in dollars (`$`).
2. Changed to Korean won per user request - rescaled the base price and
   deductions roughly 1000x to land in a won-appropriate range
   (500,000-20,000,000 won).
3. The raw won figures were hard to read (e.g. 19750000), so a comma
   glyph was added and `formatWithCommas()` inserts thousands separators
   every 3 digits (same technique as the calculator example's comma
   display).
4. Asked to shorten the digit count further, so the amount is now shown
   in thousands of won (e.g. "19,750,000 WON" -> "19,750 K.KRW"). But
   "K.KRW" made the string too wide for the value column at the normal
   text scale (up to 15 characters, 144px at scale 2 against a 110px
   column), so it had to be drawn at a smaller scale than every other
   field.
5. Asked to match the other fields' text size, so the unit was shortened
   further from "K.KRW" to just "K" (up to 8 characters, 96px), which
   fits the value column at the same scale as everything else. A period
   glyph was added along the way too (unused now that only "K" remains,
   but kept since the font support is trivial to keep complete).

#### Earlier examples' screen problems, avoided from the start

- Edge-flicker border: the grid screen redraws all 4 edges (no buttons
  anywhere to cover any of them); the detail screen redraws top/left/
  right only (the button row covers the bottom) - both redrawn after
  every full clear.
- A non-blocking, `millis()`-based touch debounce from the start, no
  `delay()` - avoids repeating car_game's "the game freezes on every
  button press" bug.
- Cell sizing divides the screen exactly (5*48=240, 15*21=315<=320), so
  cells can never extend outside the screen or into another region.

#### RAM note -> fixed with PROGMEM

Compiles to 1,232-1,260 bytes of RAM (about 60-61% of the 2,048-byte
budget) - less headroom than the other examples (792-816 bytes free),
mostly from the 75-space grid data (6 bytes/space) and the font table (7
bytes/glyph). After expanding to 3 models per make, this climbed to
1,531 bytes (74%, 517 bytes free) - the model name strings plus 1 extra
byte per space (`combo` -> `make`+`model`).

The user then asked whether the Arduino running low on space could be
helped by the shield's microSD slot. Verdict: SD is the wrong tool here
- it's slow (bad for data read as often as the font) and the SD library
itself eats RAM (a 512-byte sector buffer alone), which could make
things worse rather than better. **PROGMEM** (storing constant data in
flash instead of RAM) was applied first instead:

- The font glyph tables (38 glyphs x 7 bytes = 266 bytes) moved to
  `PROGMEM`, read via `pgm_read_byte()` in `drawChar()`.
- Every make/model name string (10 makes + 30 models) was declared as
  its own `PROGMEM` string. The pointer arrays (`kToyotaModels[]` etc.)
  and the `Make` struct array (`kMakes[]`) were deliberately left as
  plain RAM arrays to keep the change minimal - only the actual
  characters moved to flash. Displaying a name copies it into a small
  stack buffer with `strcpy_P()` so the existing `drawText()`/
  `drawInfoLine()` could be reused unchanged (no PROGMEM-aware
  duplicate of the font-drawing code needed); the single-character grid
  hint reads directly with `pgm_read_byte()`.

**Result**: RAM dropped from 1,531 bytes (74%) to 993 bytes (48%) - 538
bytes saved (517 -> 1,055 bytes free) - while flash barely moved (still
~26%; PROGMEM just relocates data within flash, it doesn't add much).
Headroom is now back in line with the other examples.

#### Build/upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/examples/car_dealer
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/examples/car_dealer
```

### 15. gomoku example: two-player five-in-a-row (fully confirmed working)

- `firmware/examples/gomoku`, portrait, 15x15 board (15px between points).
- Points are too close for single-tap placement on a resistive panel, so the
  first tap only moves a cursor; OK or tapping the same point places.
- UNDO, a two-tap NEW, five or more wins (no renju forbidden moves).
- Touch is re-read after 20ms to settle; one action per press.
- Flash 22%, SRAM 27%.

### 16. gomoku one-player mode: pattern-scoring AI (fully confirmed working)

- Start menu picks one or two players; one player picks black (first) or white.
  NEW returns to the menu.
- `ai.cpp`: scores attack and defense patterns for every empty cell and plays
  the best (no search). No Arduino dependency, so it can be tested on a PC.
- One-player UNDO takes back your move and the CPU's reply.
- PC checks passed: win first; block four, open three, gapped three, edge four.
  In 200 AI-vs-AI games black won every one.
- Flash 28%, SRAM 31%.
- Later made easier: combined threats (four-three, double three) are not
  recognized, defense counts for half and is skipped 1 turn in 4, and scores
  get random noise. It still always wins when it can and blocks fours. On a
  PC, against the previous AI: 25 of 200 wins as black, 6 as white; an open
  three was blocked 724 of 1000 times.
- Made easier again for beginners: defense skipped 1 turn in 2 and weighted
  1/4, noise up to +100%. On a PC, against the previous version: 88 of 200
  wins as black, 34 as white; an open three was blocked 492 of 1000 times.
- Lowered once more (alert 1 turn in 4, noise up to +200%). Parameter table per
  step: `docs/gomoku-ai.md`.

### 17. bowling example: ten-frame bowling (fully confirmed working)

- `firmware/examples/bowling`, portrait. Two taps per roll (position, direction).
- `lane.cpp` (circle collisions) and `score.cpp` have no Arduino dependency and
  can be tested on a PC.
- PC testing found that a ball nearly stopped by pins never ended the roll; the
  ball now always moves forward.
- Flash 34%, SRAM 21%.

### 18. marbles example: knock marbles out of a ring

- `firmware/examples/marbles`, portrait, vs. CPU or two players. Aim, then stop
  the power gauge.
- Difficulty was adjusted several times from play on the real board. The last
  change (heavy shooter for people, weak CPU shots) has not been confirmed.
- Equal-mass marbles stop dead on a head-on hit, hence the heavier shooter.
- PC test, first-shot capture: 65% for a person (assuming exact aim), 33% CPU.

### 19. vacuum example: vacuum cleaner game

- `firmware/examples/vacuum`, portrait. Touch to drive the vacuum over dust.
- The dock charges it and moves its dust into the dock's box; when that is full
  a person appears and is steered by touch to empty it into the trash can.
- Battery, bin size and emptying were adjusted from use on the real board. The
  final version has not been confirmed.
- Added later: five levels (furniture, a cat from level 4), 45-second battery,
  level restart when it runs out, bump cost by furniture color. Only checked up
  to a successful upload.

### 20. cooking example: Yummy Chef

- `firmware/examples/cooking`, portrait. Shop, chop, crack, stir, fry: five
  steps of four actions, 5 points each.
- Simulated on PC with stubbed screen and touch: 100 when every action is
  right, 0 when idle or wrong (300 runs each). The first version (omelet rice
  only) was confirmed working on the board.
- Then grew to 20 dishes (`kDishList` table), 25 actions of 4 points each, with
  a memorized shopping list and rub, pour and plate games. Simulated: all 20
  reach 100/0 and none repeats within 20 games. On the board this version was
  only checked up to a successful upload.

### 21. driving_test example: driving license test

- `firmware/examples/driving_test`, portrait. Hill, signal, emergency stop,
  speed-up, reverse parking and road edges are marked; 70 or more passes. A
  vertical gear lever in the middle and guidance along the route.
- Fixed from use on the board: a dropped touch sample restarted the 3-second
  hill stop; a wall guarding the lever could freeze the car; the car now stops
  on release on the flat and rolls back only on the hill.
- A PC autopilot finished 200 runs with no faults. The final version has not
  been confirmed on the board.

### 22. driving_3d example: 3D driving school

- `firmware/examples/driving_3d`, portrait. A driver's-eye road, repainting only
  the spans of each row that changed color; 80 ms per frame on the board with
  obstacles.
- A resistive panel cannot read two points at once, so a pedal stays down after
  one tap and the finger is left for the wheel.
- "Right does not steer" on the board: touch read correctly (x up to 227); the
  outward pull of a bend outweighed a small wheel angle. There is now no pull
  while the wheel is turned into the bend.
- Six obstacles added. A PC autopilot finished 100 runs with no faults. The
  obstacle version was only checked up to a successful upload.
- Added the Akina night downhill race (chosen on the title screen): five
  hairpins in a row, against the clock.
- "The car goes backwards": race frames take 107 ms on average, so stripes could
  appear to run in reverse; their movement per frame is now limited. The crash
  bounce also felt like going back; the car now scrapes along the rail. The
  last change was only checked up to a successful upload.

### 23. SD card app launcher

- `firmware/launcher`: a 4 KB SD boot loader (2978 bytes) and an app menu. Power-on
  or reset writes `LAUNCHER.BIN` to flash; the chosen app is then written and run.
- Checked only on simavr with a virtual SD card (FAT32/SDHC, FAT16/SDSC, the 12
  apps, power cut while writing, missing card, USB upload). Burning the boot
  loader, the SD wiring and the real board are still untested.

### 24. Two apps combining cooking and the vacuum

- `chef_vacuum`: cook, then clean; 100/150/200/250/300 crumbs. On the board only
  checked up to a successful upload.
- `cook_clean`: either game from the title screen. On the board only checked up
  to a successful upload. In the emulator, run up to level 5 with 465 bytes of
  RAM to spare at the deepest point.
- With 300 crumbs about 600 bytes of RAM remain after static data.

### 25. kitchen app and themed bundles review

- `kitchen`: cook then clean, cooking, or cleaning (27,522 bytes). In the emulator,
  checked up to the first screen of each menu item; not uploaded.
- README now has estimated themed bundles for on-chip memory without SD.

### 26. driving and home_drive combined apps

- `driving`: license test + 3D driving; text moved to flash to fit the RAM
  (27,736 bytes). Emulator only, not uploaded.
- `home_drive`: cooking + vacuum + license test, cut from 37,030 to 31,956 bytes
  (compiler flags, drawings as tables, shared touch read, 16-bit random). 44
  drawings match the originals pixel for pixel. 211 bytes of RAM spare at vacuum
  level 5 in the emulator. On the board only checked up to a successful upload.
