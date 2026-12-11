# 통합 테스트 명세 (ITS)

| 항목 | 내용 |
|------|------|
| 문서 ID | ITS-ECL |
| 버전 | 0.1 |
| 입력 | SWA-ECL 0.1 (3장 인터페이스, 4장 동적 동작, 5.3 타이밍), SWD 0.1 |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

## 1. 범위
SPRINT-01에 구현된 컴포넌트 COMP-InputValidator, COMP-Arbiter, COMP-ChildLock(Init, Step)의 인터페이스. COMP-DecisionLog와 IF-ChildLock 조회 오퍼레이션은 SPRINT-03에서 통합한다.

## 2. 통합 전략과 순서 (상향식)
`check_dependencies.py src` 결과: input_validator(fan-out 0) ← arbiter(타입만) ← childlock.

| 단계 | 통합 컴포넌트 | 새로 검증하는 인터페이스 | 남은 Fake | 테스트 파일 |
|------|---------------|--------------------------|-----------|-------------|
| 1 | COMP-InputValidator (FieldCheck, Freshness, InputValidator) | IF-InputValidator | 없음 (테스트가 호출자) | test_it_stage1_input_validator.cpp |
| 2 | + COMP-Arbiter | IF-Arbiter, 공유 타입 ValidInput_t·ValidCommand_t | 없음 (테스트가 COMP-ChildLock 역할) | test_it_stage2_arbiter.cpp |
| 3 | + COMP-ChildLock | IF-ChildLock (Init, Step) | 없음 | test_it_stage3_childlock.cpp |

시스템 경계(시계, 차량 신호)는 테스트가 `now_ms`와 원시 입력으로 직접 주입하므로 Fake가 필요 없다.

## 3. 인터페이스 매트릭스

| IF | 오퍼레이션 | 리턴값 / 오류 경로 | 입력 동치 클래스 / 경계 | 테스트 케이스 |
|----|------------|--------------------|-------------------------|---------------|
| IF-InputValidator | InputValidator_Init | E_OK (재시작) | 시작 창 200 / 201 ms | IT-005 |
| IF-InputValidator | InputValidator_CheckSnapshot | E_OK VALID | 차속 2.999 / 3.0 km/h, 시각 µs → ms 버림 | IT-001 |
| IF-InputValidator | InputValidator_CheckSnapshot | E_OK INVALID | 시각 last−1, now+1, 같은 시각 | IT-002 |
| IF-InputValidator | InputValidator_CheckSnapshot | E_OK STALE | 마지막 유효 + 200 / + 201 ms | IT-003 |
| IF-InputValidator | InputValidator_CheckSnapshot | E_NOT_OK (out NULL) | – | IT-004 |
| IF-InputValidator | InputValidator_CheckCommand | E_OK valid / invalid | side 2 / 3 | IT-004 |
| IF-InputValidator | InputValidator_CheckCommand | E_NOT_OK (out NULL) | – | IT-004 |
| IF-Arbiter | Arbiter_Init | E_OK | – | IT-006~010 (픽스처) |
| IF-Arbiter | Arbiter_Evaluate | E_OK (speed_x10 의미) | 29 / 30 | IT-006 |
| IF-Arbiter | Arbiter_Evaluate | E_OK (validity INVALID) | 무효 필드 | IT-007 |
| IF-Arbiter | Arbiter_Evaluate | E_OK (ValidCommand_t) | 유효 right lock / 무효 side | IT-008 |
| IF-Arbiter | Arbiter_Evaluate | E_OK (동시 조건 우선순위 7 > 10 > 11) | – | IT-009 |
| IF-Arbiter | Arbiter_Evaluate | E_NOT_OK (decision NULL) | – | IT-010 |
| IF-ChildLock | ChildLock_Init | E_OK | – | IT-011~015 (픽스처) |
| IF-ChildLock | ChildLock_Step | E_OK (시작 상태) | now 20 / 200 | IT-011 |
| IF-ChildLock | ChildLock_Step | E_OK (스냅샷 없음, 창 후) | now 220 | IT-012 |
| IF-ChildLock | ChildLock_Step | E_OK (주기 간 상태·명령 수명) | NORMAL → DEGRADED → NORMAL | IT-013 |
| IF-ChildLock | ChildLock_Step | E_OK (타이밍) | 마지막 유효 + 200 / + 220 ms | IT-014 |
| IF-ChildLock | ChildLock_Step | E_NOT_OK (decision NULL) | – | IT-015 |

- ChildLock_Init과 ChildLock_Step의 "하위 컴포넌트 실패" 경로(E_NOT_OK)는 통합 상태에서 하위 컴포넌트가 실패할 입력이 없어(하위 오류는 NULL 출력뿐이고 ChildLock은 지역 변수를 넘김) 단위 테스트 UT-ChildLock-002, 005에서 Fake로 검증했다.

## 4. 테스트 케이스

| ID | 목적 | 인터페이스 | 기법 | 추적 |
|----|------|-----------|------|------|
| IT-001 | raw speed and time are delivered through the component converted to the internal units. | IF-InputValidator::InputValidator_CheckSnapshot (MOD-FieldCheck -> MOD-InputValidator -> caller) | Interface test + boundary value (auto-lock threshold - 0.001, threshold), floor conversion | IF-InputValidator, SWR-003, SWR-022, DEC-021 |
| IT-002 | an out-of-order snapshot time is refused by MOD-Freshness and reported as INVALID without moving the last valid time. | IF-InputValidator::InputValidator_CheckSnapshot (MOD-Freshness -> MOD-InputValidator) | Interface test + boundary value (last valid - 1, now + 1, same time), state interplay | IF-InputValidator, SWR-032, SWR-013 |
| IT-003 | freshness kept in MOD-Freshness is reflected in the component output: VALID up to 200 ms, STALE after. | IF-InputValidator::InputValidator_CheckSnapshot (state of MOD-Freshness -> caller) | Interface test + boundary value (stale limit, + 1), state interplay | IF-InputValidator, SWR-013 |
| IT-004 | command codes are checked by MOD-FieldCheck through the component; error returns reach the caller. | IF-InputValidator::InputValidator_CheckCommand, InputValidator_CheckSnapshot (E_NOT_OK paths) | Interface test + boundary value (side max, max + 1), error propagation | IF-InputValidator, SWR-001, SWR-023 |
| IT-005 | Init restarts the component (MOD-Freshness state included). | IF-InputValidator::InputValidator_Init (call order: Init before checks) | Interface test + state transition (restart), boundary value of the start window | IF-InputValidator, SWR-026, SWR-033 |
| IT-006 | the converted speed crosses IF-Arbiter with its meaning: 2.999 km/h holds, 3.0 km/h locks. | IF-InputValidator -> IF-Arbiter::Arbiter_Evaluate (ValidInput_t.speed_x10) | Interface test + boundary value (threshold - 0.001 km/h, threshold) | IF-Arbiter, SWR-003 |
| IT-007 | INVALID from the validator makes the arbiter hold the outputs and report DEGRADED, INPUT_INVALID. | IF-InputValidator -> IF-Arbiter (ValidInput_t.validity) | Interface test + equivalence partitioning (invalid input class), state interplay | IF-Arbiter, SWR-022 |
| IT-008 | the validated command (doors, action, validity) is applied by the arbiter as specified. | IF-InputValidator::InputValidator_CheckCommand -> IF-Arbiter (ValidCommand_t) | Interface test + equivalence partitioning (valid command, invalid side) | IF-Arbiter, SWR-001, SWR-023 |
| IT-009 | simultaneous conditions from one snapshot are merged by priority: ignition off over speed and a driver lock. | IF-InputValidator -> IF-Arbiter (several ValidInput_t fields at once) | Interface test + decision table (priorities 7, 10, 11) | IF-Arbiter, SWR-020, SWR-025, SWR-004 |
| IT-010 | E_NOT_OK of IF-Arbiter reaches the caller and leaves the arbiter state unchanged. | IF-Arbiter::Arbiter_Evaluate (E_NOT_OK path) | Interface test + error propagation | IF-Arbiter, SWR-030 |
| IT-011 | after Init the first cycles without a snapshot report the start state (INIT) with outputs RELEASE. | IF-ChildLock::ChildLock_Init, ChildLock_Step (start sequence, SWA 4.2 seq_init_status) | Interface test + boundary value (start window end 200 ms) | IF-ChildLock, SWR-026, SWR-033 |
| IT-012 | without any snapshot the SW is DEGRADED from the first cycle after 200 ms (220 ms at 20 ms cycles). | IF-ChildLock::ChildLock_Step (state across components) | Interface test + boundary value (first cycle after the window) | IF-ChildLock, SWR-026, SWR-033, SWR-034 |
| IT-013 | a command applies only in its cycle; outputs are kept in later cycles; recovery after DEGRADED. | IF-ChildLock::ChildLock_Step (state carried between cycles in COMP-Arbiter and COMP-InputValidator) | Interface test + state transition (NORMAL -> DEGRADED -> NORMAL) | IF-ChildLock, SWR-001, SWR-002, SWR-024, SWR-030, SWR-034 |
| IT-014 | stale detection meets the timing budget: DEGRADED in the first 20 ms cycle after 200 ms without a valid snapshot. | IF-ChildLock::ChildLock_Step (PC/SIL logical time, SWA 5.3) | Interface test + timing (boundary of the stale limit) | IF-ChildLock, SWR-013, NFR-Q-002 |
| IT-015 | ChildLock_Step rejects a NULL decision and the cycle has no effect. | IF-ChildLock::ChildLock_Step (E_NOT_OK path) | Interface test + error propagation | IF-ChildLock, SWR-025 |
