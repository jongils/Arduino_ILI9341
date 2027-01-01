# 오목 AI 난이도 조정 기록 / Gomoku AI difficulty history

코드: `firmware/examples/gomoku/ai.cpp`. 게임에서 고르는 레벨은 없고, 항상
마지막 단계(4단계)가 적용됩니다. 아래 단계 번호는 조정 순서입니다.

## 한국어

### 변경한 파라미터

| 항목 | 1단계 (최초) | 2단계 | 3단계 (초보자용) | 4단계 (현재) |
|---|---|---|---|---|
| 커밋 제목 | Add one-player mode… | Make … easier | … easier for beginners | Halve … alertness |
| 상대 공격을 살피는 차례 | 매번 | 4번 중 3번 | 2번 중 1번 | 4번 중 1번 |
| 난수 상수 | 없음 | `kCarelessOneIn = 4` | `kCarelessOneIn = 2` | `kAlertOneIn = 4` |
| 점수 계산 | `attack + attack/4 + defense` | `attack + defense/2` | `attack + defense/4` | `attack + defense/4` |
| 무작위 가산 | 동점일 때만 무작위 선택 | `rand() % (score/2 + 1)` (+50%) | `rand() % (score + 1)` (+100%) | `rand() % (2*score + 1)` (+200%) |
| 복합 위협(4-3, 쌍삼, 쌍사) | 인식 | 미인식 | 미인식 | 미인식 |

2단계부터는 어느 단계든 이길 수 있으면 두고, 상대의 4는 항상 막습니다
(1단계는 점수 우선순위로 같은 동작).

### PC 시험 결과

| 항목 | 1단계 | 2단계 | 3단계 | 4단계 |
|---|---|---|---|---|
| 열린 3 막기 | 통과 (1개 국면) | 724/1000 | 492/1000 | 280/1000 |
| 직전 단계 상대, 흑 | - | 25/200승 | 88/200승 | 504/1000승 |
| 직전 단계 상대, 백 | - | 6/200승 | 34/200승 | 175/1000승 |

승수는 새 단계가 직전 단계를 상대로 거둔 것입니다. 금수가 없어 흑이 크게
유리합니다. 사람을 상대로 한 난이도를 측정한 값은 아닙니다.

## English

There is no in-game level setting; the last step (4) is what runs. Step
numbers are the order of adjustment.

### Parameters changed

| Item | Step 1 (first) | Step 2 | Step 3 (beginner) | Step 4 (current) |
|---|---|---|---|---|
| Commit subject | Add one-player mode… | Make … easier | … easier for beginners | Halve … alertness |
| Turns that look at your threats | every turn | 3 in 4 | 1 in 2 | 1 in 4 |
| Random constant | none | `kCarelessOneIn = 4` | `kCarelessOneIn = 2` | `kAlertOneIn = 4` |
| Score | `attack + attack/4 + defense` | `attack + defense/2` | `attack + defense/4` | `attack + defense/4` |
| Random noise | only breaks ties | `rand() % (score/2 + 1)` (+50%) | `rand() % (score + 1)` (+100%) | `rand() % (2*score + 1)` (+200%) |
| Combined threats (four-three, double three/four) | recognized | not recognized | not recognized | not recognized |

From step 2 on, every step takes a win and always blocks a four (step 1 does
the same through its score priorities).

### PC test results

| Item | Step 1 | Step 2 | Step 3 | Step 4 |
|---|---|---|---|---|
| Open three blocked | passed (1 position) | 724/1000 | 492/1000 | 280/1000 |
| vs. previous step, as black | - | 25/200 wins | 88/200 wins | 504/1000 wins |
| vs. previous step, as white | - | 6/200 wins | 34/200 wins | 175/1000 wins |

Wins are the new step's wins against the step before it. With no forbidden
moves, black has a large advantage. None of this measures difficulty against a
person.
