# SW 아키텍처 설계서 (SWA)

| 항목 | 내용 |
|------|------|
| 문서 ID | SWA-ECL |
| 버전 | 0.1 |
| 입력 | SRS-ECL 0.2, `docs/00_project/decisions.md` (DEC-001~024) |
| 스프린트 | SPRINT-01 (SWE.2 전체 범위 베이스라인) |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |
| 상태 | 검토 완료 (리뷰어 리뷰는 DEC-024에 따라 생략, 자체 점검 완료) |
| 베이스라인 목표 | BL-SWA-1.0 (OEM G2) |

## 1. 개요

- **목표**: ASIL B 출력 결정을 작고 검증 가능한 단위로 나누고, 외부(하네스, Web 래퍼)는 단일 인터페이스로만 SW를 쓰게 한다.
- **주요 설계 결정**
  1. 외부 진입점은 `IF-ChildLock` 하나다. 하네스와 Web 래퍼가 같은 API를 쓴다(NFR-C-007).
  2. 처리 흐름은 한 방향 파이프라인이다: 입력 검증 → 우선순위 중재 → 기록. 컴포넌트 사이 의존은 한 방향이고 순환이 없다.
  3. 원시 입력은 반올림이 필요 없는 단위(0.001 km/h, µs)로 받는다. 범위 검사와 버림 변환을 C의 ASIL B 컴포넌트에서 하기 위해서다(DEC-021). Web 래퍼는 문자열·JSON을 이 단위의 정수로 옮기기만 한다.
  4. 제어 로직은 시계를 읽지 않는다. 모든 시각은 `ChildLock_Step(now_ms, …)`의 인자와 스냅샷 시각으로 들어온다(NFR-C-006).
  5. 모든 상태는 해당 컴포넌트 안의 `static` 변수에 있고, 동적 메모리는 쓰지 않는다(NFR-C-004).
- **적용 원칙**: 강한 응집, 낮은 결합, 모듈화, 캡슐화, SOLID, 인터페이스 전용 통신(`*_if.h`).

## 2. 정적 구조

### 2.1 컴포넌트 다이어그램

`diagrams/component.puml`

공유 타입은 `src/common/`(컴포넌트 아님)에 둔다: `Std_Types.h`, `ChildLock_Types.h`(Lock_t, State_t, Reason_t, InputValidity_t, CmdResult_t, Raw 입력 타입, Decision_t).

### 2.2 컴포넌트 목록

| 컴포넌트 ID | 책임 (한 문장) | 안전 등급 | 할당 요구사항 | 제공 IF | 요구 IF | 디렉터리 |
|-------------|----------------|-----------|---------------|---------|---------|----------|
| COMP-ChildLock | 한 평가 주기의 처리 순서를 조율하고 상태·이력을 외부에 제공한다 | ASIL B | SWR-014, SWR-015, SWR-016, SWR-026(시작 순서), SWR-034(주기 단위 전달), NFR-Q-003, NFR-C-006, NFR-C-007 | IF-ChildLock | IF-InputValidator, IF-Arbiter, IF-DecisionLog | `src/childlock/` |
| COMP-InputValidator | 원시 입력을 필드별로 검증·변환하고 freshness를 판정한다 | ASIL B | SWR-013, SWR-022, SWR-023, SWR-024, SWR-032, NFR-C-005, NFR-Q-002 | IF-InputValidator | – | `src/input_validator/` |
| COMP-Arbiter | 검증된 입력과 명령으로 우선순위에 따라 도어 출력, 상태, 이유코드, 명령 결과를 정한다 | ASIL B | SWR-001~009, SWR-017, SWR-018, SWR-020, SWR-021, SWR-025, SWR-026(초기 출력), SWR-027, SWR-030, SWR-031, SWR-033, SWR-034(보관 안 함), NFR-Q-001, NFR-Q-006 | IF-Arbiter | IF-InputValidator(타입만) | `src/arbiter/` |
| COMP-DecisionLog | 최근 결정 100건을 메모리에만 보존한다 | QM | SWR-010, SWR-011, SWR-012, SWR-028, NFR-Q-004, NFR-Q-007, NFR-C-003 | IF-DecisionLog | – | `src/decision_log/` |
| (Web 래퍼, `sim/web/`) | HTTP 요청을 IF-ChildLock 호출로 바꾸고 응답을 직렬화한다 | QM | SWR-029, NFR-L-007, NFR-C-007 | HTTP API | IF-ChildLock | `sim/web/` (스프린트 3) |

- SWR-012(재시작 시 빈 이력)는 COMP-ChildLock의 시작 순서와 COMP-DecisionLog의 `DecisionLog_Init()`이 함께 실현한다.
- 할당되지 않은 요구: 없음(6장, `docs/traceability.md`).

## 3. 인터페이스 명세

모든 함수는 `Std_ReturnType`을 리턴하고(CR-02), 출력은 포인터 인자로 돌려준다. 헤더에 같은 내용이 Doxygen으로 있다.

### IF-ChildLock
- 제공: COMP-ChildLock / 사용: PC/SIL 하네스, Web 래퍼
- 헤더: `src/childlock/childlock_if.h`

| 오퍼레이션 | 매개변수 (방향, 타입, 단위, 범위) | 리턴값과 의미 | 사전 조건 | 사후 조건 | 오류 처리 | 타이밍 | 추적 |
|------------|-----------------------------------|---------------|-----------|-----------|-----------|--------|------|
| `ChildLock_Init(now_ms)` | in `uint32_t` ms, 0..UINT32_MAX | E_OK 시작 / E_NOT_OK 하위 시작 실패 | – | 출력 RELEASE/RELEASE, INIT, reason INIT, NONE, NONE, 이력 0건 | 하위 실패 시 E_NOT_OK | O(1) | SWR-012, SWR-026 |
| `ChildLock_Step(now_ms, snapshot, command, decision)` | in `uint32_t` ms(이전 호출 이상); in `const RawSnapshot_t*` 또는 NULL(스냅샷 없음); in `const RawCommand_t*` 또는 NULL(명령 없음); out `Decision_t*` 필수 | E_OK 결정·기록 / E_NOT_OK decision NULL 또는 하위 오류 | Init 호출됨 | decision과 마지막 상태 갱신, 이력 1건 추가 | decision NULL이면 아무것도 바꾸지 않음 | O(1), 20 ms 주기 | SWR-010, SWR-016, SWR-025, SWR-033, SWR-034 |
| `ChildLock_GetStatus(status)` | out `Status_t*` | E_OK / E_NOT_OK NULL | – | 마지막 결정 + priority_reason | NULL이면 E_NOT_OK | O(1) | SWR-014, SWR-015 |
| `ChildLock_GetHistoryCount(count)` | out `uint8_t*` 0..100 | E_OK / E_NOT_OK NULL | – | – | NULL이면 E_NOT_OK | O(1) | SWR-028 |
| `ChildLock_GetHistoryEntry(index, entry)` | in `uint8_t` 0..count-1(0 = 가장 오래됨); out `LogEntry_t*` | E_OK / E_NOT_OK 범위 밖·NULL | – | entry에 복사 | entry 미변경 | O(1) | SWR-010, SWR-011, SWR-028 |
| `ChildLock_GetPriorityReason(reason, name)` | in `Reason_t` 0..15; out `const char**` | E_OK / E_NOT_OK 범위 밖·NULL | – | 3.4 표의 이름 | name 미변경 | O(1) 표 조회 | SWR-015 |

### IF-InputValidator
- 제공: COMP-InputValidator / 사용: COMP-ChildLock(함수), COMP-Arbiter(타입)
- 헤더: `src/input_validator/input_validator_if.h`

| 오퍼레이션 | 매개변수 | 리턴값과 의미 | 사전 조건 | 사후 조건 | 오류 처리 | 타이밍 | 추적 |
|------------|----------|---------------|-----------|-----------|-----------|--------|------|
| `InputValidator_Init(now_ms)` | in `uint32_t` 시작 시각 | E_OK | – | 유효 스냅샷 없음, 시작 시각 기록 | – | O(1) | SWR-026, DEC-017 |
| `InputValidator_CheckSnapshot(now_ms, raw, out)` | in `uint32_t` ms; in `const RawSnapshot_t*` 또는 NULL; out `ValidInput_t*` | E_OK / E_NOT_OK out NULL | Init 호출됨 | 유효 스냅샷이면 마지막 유효 시각 갱신. validity = NONE/VALID/INVALID/STALE | 필드별 무효는 validity INVALID, crash·sensor_fault는 자체 유효성 유지 | O(1) | SWR-013, SWR-022, SWR-024, SWR-032 |
| `InputValidator_CheckCommand(raw, out)` | in `const RawCommand_t*` 또는 NULL; out `ValidCommand_t*` | E_OK / E_NOT_OK out NULL | – | present, valid, door[2], action | 누락·미등록은 valid=false | O(1) | SWR-023, SWR-034 |

검증 규칙(원시 값 기준, DEC-021): 차속 0..300000(0.001 km/h) → ⌊/100⌋; 시각 0..4,294,967,295,000 µs → ⌊/1000⌋, 마지막 유효 시각 이상, now_ms 이하; gear 0..3; crash 0..2; 불리언 0..1; side 0..2, action 0..1, source 0..3.

### IF-Arbiter
- 제공: COMP-Arbiter / 사용: COMP-ChildLock
- 헤더: `src/arbiter/arbiter_if.h`

| 오퍼레이션 | 매개변수 | 리턴값과 의미 | 사전 조건 | 사후 조건 | 오류 처리 | 타이밍 | 추적 |
|------------|----------|---------------|-----------|-----------|-----------|--------|------|
| `Arbiter_Init()` | – | E_OK | – | 이전 출력 RELEASE/RELEASE, 충돌 래치 해제, override 창 없음 | – | O(1) | SWR-026, SWR-031 |
| `Arbiter_Evaluate(input, command, decision)` | in `const ValidInput_t*`; in `const ValidCommand_t*`; out `Decision_t*`(eval_time_ms는 호출자가 채움) | E_OK / E_NOT_OK NULL | Init 호출됨 | 결정 출력이 다음 주기의 직전 확정 출력이 됨 | NULL이면 상태 미변경 | O(1) | SWR-001~009, 017, 018, 020, 021, 025, 027, 030, 031, 033, 034 |

### IF-DecisionLog
- 제공: COMP-DecisionLog / 사용: COMP-ChildLock
- 헤더: `src/decision_log/decision_log_if.h`

| 오퍼레이션 | 매개변수 | 리턴값과 의미 | 사전 조건 | 사후 조건 | 오류 처리 | 타이밍 | 추적 |
|------------|----------|---------------|-----------|-----------|-----------|--------|------|
| `DecisionLog_Init()` | – | E_OK | – | 0건, 다음 이벤트 ID 1 | – | O(1) | SWR-012 |
| `DecisionLog_Append(decision)` | in `const Decision_t*` | E_OK / E_NOT_OK NULL | – | 다음 ID로 기록, 100건 초과 시 가장 오래된 항목 제거 | NULL이면 미변경 | O(1) | SWR-010, SWR-028 |
| `DecisionLog_GetCount(count)` | out `uint8_t*` | E_OK / E_NOT_OK NULL | – | – | – | O(1) | SWR-028 |
| `DecisionLog_GetEntry(index, entry)` | in `uint8_t`; out `LogEntry_t*` | E_OK / E_NOT_OK 범위 밖·NULL | – | 복사 | entry 미변경 | O(1) | SWR-010, SWR-011 |

공유 데이터 타입(`src/common/ChildLock_Types.h`, `input_validator_if.h`, `decision_log_if.h`, `childlock_if.h`):

| 타입 | 필드 | 타입 | 단위/범위 | 설명 |
|------|------|------|-----------|------|
| RawSnapshot_t | speed_mkph, gear, timestamp, crash_status, approach_risk[2], fire, overtemp, adult, isofix[2], ignition_on, sensor_fault | RawField_t / RawTime_t | 필드별 상태(MISSING, BAD_FORMAT, PRESENT) + 값 | 검증 전 차량 스냅샷 |
| RawCommand_t | side, action, source | RawField_t | 코드 값 | 검증 전 운전자 명령 |
| ValidInput_t | crash_valid, crash, sensor_fault, validity, init_window, timestamp_ms, speed_x10, approach_risk[2], fire, overtemp, adult, isofix[2], ignition_on | bool, enum, uint32, uint16 | ms, 0.1 km/h | 검증된 입력 |
| ValidCommand_t | present, valid, door[2], action | bool, enum | – | 검증된 명령 |
| Decision_t | eval_time_ms, lock[2], state, reason, input_validity, cmd_result | uint32, enum | ms | 한 주기 결정 |
| LogEntry_t | event_id, decision | uint32, Decision_t | ID 1.. | 이력 항목(허용 필드 8개, SWR-011) |
| Status_t | decision, priority_reason | Decision_t, `const char*` | – | 상태 응답(SWR-014) |

## 4. 동적 동작

### 4.1 실행 모델
- **주기**: 호출자가 20 ms마다 `ChildLock_Step()`을 한 번 부른다(DEC-006). 스냅샷은 주기마다 0~1개, 명령도 0~1개(DEC-018).
- **초기화 순서**: `ChildLock_Init()` → InputValidator → Arbiter → DecisionLog. 시작 상태는 SWR-026.
- **주기 내 호출 순서**: CheckSnapshot → CheckCommand → Arbiter_Evaluate → (eval_time_ms 기록, 마지막 상태 저장) → DecisionLog_Append. 기록은 결정이 끝난 뒤에만 하므로 기록 실패가 결정을 바꾸지 않는다.
- **동시성**: 단일 스레드. 호출자는 API를 동시에 부르지 않는다(PC/SIL, Web 래퍼가 직렬화).

### 4.2 시퀀스 다이어그램
- 평가 주기(UC-013, UC-005, UC-011 포함): `diagrams/seq_step.puml`
- 시작, 상태·이력 조회(SWR-026, UC-010, UC-011): `diagrams/seq_init_status.puml`
- UC-001~009의 조건별 동작은 모두 `Arbiter_Evaluate()` 안에서 일어나므로 같은 시퀀스를 따른다. 컴포넌트 사이 호출 순서는 UC와 무관하게 같다.

### 4.3 상태 다이어그램
- SW 상태(SRS 3.3, SWR-033): `diagrams/state.puml`. 상태는 매 주기 조건으로 다시 계산되며, 저장된 상태에 따라 전이하는 상태 기계가 아니다. 저장되는 상태는 다음뿐이다: 직전 확정 출력, 충돌 래치(Arbiter), 도어별 첫 억제 시각(Arbiter), 마지막 유효 스냅샷 시각과 유효 스냅샷 수신 여부(InputValidator).

## 5. 아키텍처 분석

### 5.1 설계 대안과 선택 근거

| 대안 | 장점 | 단점 | 결정 |
|------|------|------|------|
| A. 단일 컴포넌트(입력·판단·기록 한곳) | 호출 오버헤드 없음, 단순 | 책임 혼재, ASIL B/QM 분리 불가, 단위 테스트 어려움 | 기각 |
| B. 검증 → 중재 → 기록 파이프라인 + 퍼사드(선택) | 책임별 분리, 한 방향 의존, QM 기록을 ASIL B 결정 뒤에 둠, 단위별 MC/DC 측정 쉬움 | 컴포넌트 간 데이터 복사(수십 바이트) | **선택** |
| C. 조건별 컴포넌트(충돌, 접근위험, ISOFIX …)를 각각 두고 중재기가 결과를 모음 | 조건 추가 시 컴포넌트만 추가 | 컴포넌트 12개, 공유 상태(직전 출력) 분산, fan-out 과다 | 기각. 대신 Arbiter 내부를 규칙 표(규칙 함수 배열)로 설계해 같은 확장성을 얻는다(SWE.3) |
| D. 원시 입력을 km/h·s 실수로 받고 Web 래퍼가 변환 | API가 OEM 단위와 같음 | 변환·범위 검사가 Python(QM)에 있어 ASIL B 요구(SWR-022)를 C에서 검증할 수 없음, 부동소수점 | 기각(DEC-021, NFR-C-005) |

### 5.2 결합도 / 응집도 지표 (`check_dependencies.py` 결과)

SWE.2 시점(헤더만 있음)의 결과는 위반 0이다. 구현 후 예상되는 의존(설계값)은 다음과 같다.

| 컴포넌트 | fan-out | fan-in | 공개 함수 수 | 비고 |
|----------|---------|--------|--------------|------|
| childlock | 3 (input_validator, arbiter, decision_log) | 0 (외부만) | 6 | 목표 fan-out ≤ 3, 함수 ≤ 7 충족 |
| input_validator | 0 | 2 (childlock, arbiter-타입) | 3 | |
| arbiter | 1 (input_validator 타입) | 1 | 2 | |
| decision_log | 0 | 1 | 4 | |

순환 없음(ARCH-02), 교차 include는 `*_if.h`만(ARCH-01), 모든 컴포넌트에 `_if.h` 있음(ARCH-03). 구현 단계마다 품질 게이트와 함께 다시 확인한다.

### 5.3 타이밍·자원 예산
- **타이밍**: 평가 1회는 고정 개수 필드 검사(16개)와 12개 우선순위 조건 평가, 상수 크기 복사뿐이라 O(1)이다(NFR-Q-003). PC에서 수 µs 수준으로 20 ms 주기의 0.1% 미만이다(스프린트 3 SWE.6에서 측정). 출력은 입력을 받은 주기에 정해지므로 최악 지연 1주기(20 ms) ≤ 300 ms(NFR-Q-001), stale 진입은 200 ms 초과 후 첫 주기 ≤ 20 ms ≤ 100 ms(NFR-Q-002).
- **메모리(정적)**: DecisionLog 100 × LogEntry_t(약 32 B) ≈ 3.2 KB, 나머지 상태 수십 B. 동적 메모리 0.
- **시각 범위**: `uint32_t` ms(약 49.7일). 그 이상 실행은 범위 밖(SWR-032가 역전 시각을 무효로 처리).

### 5.4 안전 분석 (ASIL/QM 분리, 간섭 방지 근거)
- ASIL B: COMP-ChildLock, COMP-InputValidator, COMP-Arbiter. QM: COMP-DecisionLog, Web 래퍼.
- **간섭 방지(QM → ASIL B)**
  - 데이터 흐름: DecisionLog는 결정이 끝난 뒤 `const Decision_t*`를 받아 자기 버퍼에 복사만 한다. 결정 로직은 DecisionLog의 결과를 읽지 않는다. 리턴값은 확인하되(CR-02), 실패해도 출력은 바뀌지 않는다.
  - 메모리: DecisionLog의 쓰기는 고정 크기 배열 안의 인덱스(0..99, 나머지 연산)로만 하며, 이를 단위 테스트(MC/DC 100%)와 Cppcheck로 확인한다. 동적 메모리, 포인터 보관이 없다.
  - Web 래퍼: IF-ChildLock 함수만 호출하고 제어 상태에 직접 접근할 수 없다(제어 로직 없음, NFR-C-007).
  - 같은 프로세스라 HW 메모리 보호는 없다. 이는 PC/SIL 범위의 한계로 기록한다(NFR-L-001). QM 컴포넌트에도 CLAUDE.md 2장 기준(MC/DC 100%, 정적분석)을 똑같이 적용해 위험을 줄인다.
- **안전 상태**: 이상 입력에서는 직전 확정 출력을 유지하고(순위 2~4), 충돌 확정에서는 RELEASE를 유지한다(순위 1, 래치).

### 5.5 SOLID 적용 점검

| 원칙 | 적용 내용 | 근거 위치 |
|------|-----------|-----------|
| S 단일 책임 | 컴포넌트마다 책임 한 문장(2.2). 검증, 판단, 기록, 조율이 분리됨 | 2.2 |
| O 개방-폐쇄 | 새 우선순위 조건은 Arbiter 내부 규칙 표에 규칙 함수를 추가해 확장(SWE.3에서 설계). 외부 인터페이스는 바뀌지 않음 | 5.1 대안 C, SWE.3 |
| L 리스코프 치환 | 함수 포인터 다형성을 쓰지 않는다. SWE.3의 규칙 함수는 같은 원형·사전/사후 조건을 지킨다 | SWE.3 |
| I 인터페이스 분리 | 외부용 IF-ChildLock과 내부용 IF들을 분리. Arbiter는 InputValidator의 타입만 쓰고 함수는 쓰지 않음 | 3장 |
| D 의존 역전 | 시계는 인자로 주입(now_ms), 입력은 Raw 타입으로 주입. 상위 정책(Arbiter)은 검증된 입력 타입(인터페이스)에만 의존 | 1장 결정 4, 3장 |

## 6. 추적성

요구사항 → 컴포넌트 / 인터페이스 할당 요약(`docs/traceability.md` 참조)

| 요구사항 | 컴포넌트 | 인터페이스 |
|----------|----------|------------|
| SWR-001~009, 017, 018, 020, 021, 025, 027, 030, 031, 033 | COMP-Arbiter | IF-Arbiter |
| SWR-013, 022, 023, 024, 032 | COMP-InputValidator | IF-InputValidator |
| SWR-010, 011, 012, 028 | COMP-DecisionLog | IF-DecisionLog |
| SWR-014, 015, 016 | COMP-ChildLock | IF-ChildLock |
| SWR-026 | COMP-ChildLock, COMP-Arbiter, COMP-InputValidator, COMP-DecisionLog | IF-ChildLock(Init) |
| SWR-034 | COMP-ChildLock, COMP-Arbiter, COMP-InputValidator | IF-ChildLock(Step), IF-Arbiter |
| SWR-029 | Web 래퍼 | HTTP API |
| NFR-Q-001, 006 | COMP-Arbiter | IF-Arbiter |
| NFR-Q-002, NFR-C-005 | COMP-InputValidator | IF-InputValidator |
| NFR-Q-003, NFR-Q-009, NFR-C-001, 002, 004 | 전 컴포넌트 | – |
| NFR-Q-004, 007, NFR-C-003 | COMP-DecisionLog | IF-DecisionLog |
| NFR-Q-005, NFR-C-006 | COMP-ChildLock (시각 주입), 전 컴포넌트 | IF-ChildLock |
| NFR-Q-008, NFR-C-007 | COMP-ChildLock, Web 래퍼 | IF-ChildLock |
| NFR-L-001~007 | (범위 경계, 할당 대상 없음) | – |
