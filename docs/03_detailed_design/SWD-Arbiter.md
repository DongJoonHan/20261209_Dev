# SW 상세 설계서: COMP-Arbiter

| 항목 | 내용 |
|------|------|
| 문서 ID | SWD-Arbiter |
| 버전 | 0.1 |
| 입력 | SWA-ECL 0.1, SRS-ECL 0.2 (4.1 우선순위 표) |
| 스프린트 | SPRINT-01: 규칙 순위 4, 7, 10, 11, 12와 상태 INIT, DEGRADED, OFF, NORMAL. 순위 1~3, 5, 6, 8, 9와 FAULT 이외 상태 OVERRIDE, 충돌 래치, override 창은 SPRINT-02 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |
| 상태 | 검토 완료 (리뷰어 리뷰는 DEC-024에 따라 생략, 자체 점검 완료) |

## 1. 모듈 구조
`diagrams/modules.puml`

| 모듈 ID | 파일 | 책임 (한 문장) | 안전 등급 | 인터페이스 필요 (기준 번호) | 헤더 | 추적 (SWR / IF) |
|---------|------|----------------|-----------|-----------------------------|------|-----------------|
| MOD-Arbiter | src/arbiter/arbiter.c | 두 도어의 규칙 결정을 모아 출력, 이유코드, 상태, 명령 결과를 정한다 | ASIL B | 예 (1, 2, 3) | arbiter_if.h | SWR-004, SWR-025, SWR-026, SWR-030, SWR-033, SWR-034 / IF-Arbiter |
| MOD-ArbiterRules | src/arbiter/arbiter_rules.c | 우선순위 규칙 표로 도어 하나의 동작과 이유코드를 정한다 | ASIL B | 예 (1, 3) | arbiter_rules.h | SWR-001~003, SWR-013, SWR-020, SWR-022, SWR-025, SWR-030 |

## 2. 모듈 상세: MOD-ArbiterRules

### 2.1 데이터 설계

| 이름 | 종류 | 타입 | 범위 / 초기값 | 설명 | 추적 |
|------|------|------|---------------|------|------|
| DoorAction_t | 타입 | enum | HOLD, LOCK, RELEASE | 도어 출력에 대한 동작 | SWR-025 |
| DoorDecision_t | 타입 | struct | action, reason | 도어 결정 | SWR-025 |
| RuleContext_t | 타입 | struct | input, command | 규칙 입력 | – |
| Rule_t | 타입 | 함수 포인터 | `Std_ReturnType (*)(const RuleContext_t*, Door_t, DoorDecision_t*, bool*)` | 규칙 함수 원형 | – |
| s_rules | 상수 | `static const Rule_t[]` | 순위 순서: InputUnusable(4), IgnitionOff(7), AutoLockSpeed(10), DriverCommand(11), NoChange(12) | 규칙 표 | SWR-025 |
| ARBITER_AUTO_LOCK_SPEED_X10 | 상수 | unsigned | 30 | 3.0 km/h | SWR-003 |

`Reason_t`의 값 순서가 우선순위 순서다(작을수록 높음). 도어 간 비교와 규칙 표 순서가 이 순서를 따른다.

### 2.2 인터페이스 (`arbiter_rules.h`)

| 함수 | 매개변수 | 리턴값과 의미 | 사전 조건 | 사후 조건 | 오류 처리 |
|------|----------|---------------|-----------|-----------|-----------|
| ArbiterRules_DecideDoor | in ctx(input, command 비NULL), in door 0..1, out DoorDecision_t* | E_OK / E_NOT_OK | – | 첫 적용 규칙의 action, reason | NULL·door 범위 밖이면 out 미변경 |

### 2.3 함수 설계

#### `Std_ReturnType ArbiterRules_DecideDoor(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out)`
```
result = E_NOT_OK
IF ctx != NULL AND ctx->input != NULL AND ctx->command != NULL AND out != NULL AND door < DOOR_COUNT THEN
    applies = false ; i = 0
    WHILE i < RULE_COUNT AND NOT applies DO
        s_rules[i](ctx, door, &cand, &applies) ; i++
    END WHILE
    *out = cand            // 마지막 규칙 NoChange는 항상 적용되므로 cand는 늘 설정됨
    result = E_OK
END IF
RETURN result
```
- 시간 O(R) (R = 규칙 수, 상수 5 → 스프린트 2에 12). 예상 복잡도 8. 추적 SWR-025.

규칙 함수(모두 `static`, 원형 `Rule_t`, 결과는 `*applies`와 `*out`, 리턴 E_OK):

| 규칙 | 순위 | 적용 조건 | action | reason | 복잡도 | 추적 |
|------|:---:|-----------|--------|--------|:---:|------|
| Rule_InputUnusable | 4 | `input->validity != VALIDITY_VALID` | HOLD | `init_window` → INIT, validity INVALID → INPUT_INVALID, 그 밖(STALE, 시작 창 후 NONE) → INPUT_STALE | 4 | SWR-013, SWR-022, SWR-026 |
| Rule_IgnitionOff | 7 | `NOT input->ignition_on` | RELEASE | IGNITION_OFF | 2 | SWR-020 |
| Rule_AutoLockSpeed | 10 | `input->speed_x10 >= 30u` | LOCK | AUTO_LOCK_SPEED | 2 | SWR-003 |
| Rule_DriverCommand | 11 | `command->present AND command->valid AND command->door[door]` | action LOCK → LOCK, UNLOCK → RELEASE | DRIVER_COMMAND | 5 | SWR-001, SWR-002 |
| Rule_NoChange | 12 | 항상 | HOLD | NO_CHANGE | 1 | SWR-030 |

설계 결정 D-ARB-01: 시작 창(200 ms)이 지났는데 유효 스냅샷이 한 번도 없으면(validity NONE) reason_code를 INPUT_STALE로 한다(“유효 입력이 200 ms 넘게 없음”과 같은 의미). SRS 3.4가 이 경우를 따로 정하지 않아 정했고, OI-15(사용자 확인)에 함께 보고한다. 사용자 승인: "스프린트 1 승인해. 결정 사항도 모두 승인" (2026-12-11).

순위 7 이하 규칙은 순위 4가 적용되지 않을 때(validity VALID)만 도달하므로, 사용하는 입력 값은 유효하다.

## 3. 모듈 상세: MOD-Arbiter

### 3.1 데이터 설계

| 이름 | 종류 | 타입 | 범위 / 초기값 | 설명 | 추적 |
|------|------|------|---------------|------|------|
| s_prev | 상태 | Lock_t[2] | RELEASE, RELEASE | 직전 확정 출력 | SWR-026, SWR-030 |

### 3.2 인터페이스
`arbiter_if.h`(SWA 3장 IF-Arbiter)와 같다.

### 3.3 함수 설계

#### `Std_ReturnType Arbiter_Init(void)`
- `s_prev[*] = LOCK_RELEASE`, E_OK. 복잡도 2(반복). 추적 SWR-026.

#### `Std_ReturnType Arbiter_Evaluate(const ValidInput_t *input, const ValidCommand_t *command, Decision_t *decision)`
```
result = E_NOT_OK
IF input != NULL AND command != NULL AND decision != NULL THEN
    ctx = {input, command} ; reason = REASON_COUNT
    FOR door IN LEFT, RIGHT
        ArbiterRules_DecideDoor(&ctx, door, &dd[door])
        Arbiter_ApplyAction(dd[door].action, &s_prev[door])
        decision->lock[door] = s_prev[door]
        reason = MIN(reason, dd[door].reason)                 // SWR-025
    END FOR
    decision->reason = reason
    decision->input_validity = input->validity
    Arbiter_DecideState(input, &decision->state)              // SWR-033
    Arbiter_DecideCmdResult(command, dd, &decision->cmd_result) // SWR-004, 023, 034
    result = E_OK
END IF
RETURN result
```
- 명령은 이 호출 안에서만 쓰이고 저장되지 않는다(SWR-034). 예상 복잡도 6. 추적 SWR-025, SWR-030, SWR-034.

#### `static Std_ReturnType Arbiter_ApplyAction(DoorAction_t action, Lock_t *lock)`
- LOCK → `LOCK_LOCK`, RELEASE → `LOCK_RELEASE`, HOLD → 그대로. 복잡도 3. 추적 SWR-030.

#### `static Std_ReturnType Arbiter_DecideState(const ValidInput_t *input, State_t *state)`
결정 테이블(SRS 3.3, 위에서부터 처음 성립):

| 조건 | state |
|------|-------|
| `input->init_window` | INIT |
| `sensor_fault.valid AND sensor_fault.value` | FAULT |
| `validity != VALID` | DEGRADED |
| `NOT ignition_on` | OFF |
| (OVERRIDE: 스프린트 2) | – |
| 그 밖 | NORMAL |

- 예상 복잡도 6. 추적 SWR-013, SWR-022, SWR-033.

#### `static Std_ReturnType Arbiter_DecideCmdResult(const ValidCommand_t *command, const DoorDecision_t dd[], CmdResult_t *result_out)`
```
IF NOT command->present THEN NONE
ELSE IF NOT command->valid THEN INVALID                     // SWR-023
ELSE
    addressed = 명령이 가리키는 도어 수 ; applied = 그중 dd[door].reason == DRIVER_COMMAND 인 수
    IF applied == 0 THEN REJECTED                           // SWR-004
    ELSE IF applied == addressed THEN APPLIED               // SWR-001, 002
    ELSE PARTIAL                                            // SWR-004
```
- 예상 복잡도 7. 개수 세기를 `Arbiter_CountApplied`로 나누면 5. 추적 SWR-001, SWR-002, SWR-004, SWR-023, SWR-034.

## 4. 모듈 간 동작
`diagrams/act_arbiter_evaluate.puml` (도어별 규칙 결정 → 출력 적용 → 이유코드 최솟값 → 상태 → 명령 결과)

## 5. 설계 점검

| 함수 | 예상 복잡도 | 예상 길이 | 매개변수 수 | 단일 책임 | 비고 |
|------|-------------|-----------|-------------|-----------|------|
| ArbiterRules_DecideDoor | 8 | < 25 | 3 | 예 | |
| Rule_* (5개) | 1~5 | < 20 | 4 | 예 | |
| Arbiter_Init | 2 | < 10 | 0 | 예 | |
| Arbiter_Evaluate | 6 | < 35 | 3 | 예 | |
| Arbiter_ApplyAction | 3 | < 15 | 2 | 예 | |
| Arbiter_DecideState | 6 | < 25 | 2 | 예 | 조회 |
| Arbiter_DecideCmdResult | 5~7 | < 30 | 3 | 예 | 조회 |

## 6. 추적성

| 아키텍처 IF 오퍼레이션 | 모듈 | 함수 | SWR |
|------------------------|------|------|-----|
| Arbiter_Init | MOD-Arbiter | Arbiter_Init | SWR-026 |
| Arbiter_Evaluate | MOD-Arbiter, MOD-ArbiterRules | Arbiter_Evaluate, Arbiter_ApplyAction, Arbiter_DecideState, Arbiter_DecideCmdResult, ArbiterRules_DecideDoor, Rule_* | SWR-001~004, SWR-013, SWR-020, SWR-022, SWR-025, SWR-030, SWR-033, SWR-034 |
