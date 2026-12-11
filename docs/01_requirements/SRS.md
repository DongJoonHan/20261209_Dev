# SW 요구사항 명세서 (SRS)

| 항목 | 내용 |
|------|------|
| 문서 ID | SRS-ECL |
| 버전 | 0.2 |
| 상위 입력 | `OEM-SWR-001` Rev 1.0 (BL-OEM-1.0), `docs/00_project/decisions.md` (DEC-001~024) |
| 스프린트 | SPRINT-01 (SWE.1 전체 범위 베이스라인) |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |
| 상태 | 검토 완료 (REV-001 결함 조치, 재확인 리뷰는 DEC-024에 따라 생략) |
| 베이스라인 목표 | BL-SWR-1.0 (OEM G1) |

## 변경 이력

| 버전 | 일자 | 내용 |
|------|------|------|
| 0.1 | 2026-12-11 | 최초 작성 |
| 0.2 | 2026-12-11 | REV-001 결함 F01~F13, CM2, CM3 조치. 이유코드와 명령 결과 분리(DEC-015), PENDING 순위(DEC-016), 시간 기준(DEC-017), 명령 수명(DEC-018), 필드 단위 유효성(DEC-019), 등급 상속(DEC-020), 변환 규칙(DEC-021), 필드 집합(DEC-022), 상태 결정(DEC-023). 복합 요구 분리로 SWR-027~031 추가, SWR-032~034 추가 |

## 1. 목적과 범위

가상 OEM-A 승용차 후석 좌·우 전자식 차일드락의 **논리 제어 SW**가 만족해야 할 요구사항을 정의한다. SW는 차량·운전자 입력을 주기적으로 평가해 좌·우 논리 출력(LOCK/RELEASE), 상태, 결정 이유를 만든다.

- 범위 안: OEM-SR-001~004(ASIL B), OEM-FR-001~007(QM), OEM-NFR-001~002(QM), OEM-IF-001~009의 SW 논리. 검증은 PC/SIL과 Web 시뮬레이터로 한다.
- 범위 밖: 5.2 제한사항(NFR-L-001~007).
- 안전 등급은 OEM이 할당한 값을 쓴다. ASIL B 요구의 출력 경로에 있는 파생 요구는 ASIL B를 상속한다(DEC-020). HARA와 ASIL 도출은 하지 않는다(NFR-L-005).
- 이 문서에서 "SW"는 C 제어 라이브러리와 입력 어댑터(하네스·Web 래퍼의 변환부)를 함께 가리킨다. Web 래퍼에만 할당되는 요구는 따로 표시한다.

## 2. 용어와 약어

| 용어 | 정의 |
|------|------|
| 평가 주기 | SW가 입력을 읽고 출력을 결정하는 고정 주기. 20 ms (DEC-006) |
| 평가 시각 `now_ms` | 평가를 호출할 때 넣는 고정 시계 값(ms, `uint32`). SW는 시스템 시계를 읽지 않는다(NFR-C-006) |
| 시작 시각 | 초기화 때 넣은 `now_ms` (DEC-017) |
| 차량 스냅샷 | 한 평가 주기에 들어오는 차량 입력 묶음(OEM-IF-001, 002, 003, 007, 008, 009). 시각은 `source_timestamp_s`를 ms로 바꾼 값 |
| 유효 스냅샷 | 시각 필드가 유효한(SWR-032) 스냅샷. 다른 필드의 유효성은 필드 단위로 따진다(DEC-019) |
| 운전자 명령 | OEM-IF-004의 `side`, `action`, `source`. 평가 1회당 0개 또는 1개(DEC-018) |
| 명령 시각 | 같은 평가 주기 스냅샷의 시각(OEM-IF-004) |
| 출력 | 좌·우 논리 출력 `lock_left`, `lock_right` ∈ {LOCK, RELEASE} (OEM-IF-005) |
| 직전 확정 출력 | 바로 앞 평가 주기에 SW가 낸 출력. 첫 평가 전에는 SWR-026의 초기 출력 |
| 유효 차속 | 형식·범위 검증을 통과한 차속. 0.1 km/h 단위 정수(⌊v × 10⌋, DEC-021) |
| stale | `now_ms` − 마지막 유효 스냅샷 시각 > 200 ms (DEC-017) |
| 첫 억제 | 접근위험 때문에 그 도어의 RELEASE 명령이 처음 반영되지 않은 일. 그 명령 시각부터 override 창 10,000 ms가 시작된다 |
| state | SW 상태: INIT, FAULT, DEGRADED, OFF, OVERRIDE, NORMAL (3.3) |
| reason_code / priority_reason | 그 평가 주기의 출력을 정한 가장 높은 순위 조건의 코드와 이름 (3.4) |
| command_result | 그 평가 주기 운전자 명령의 처리 결과 (3.5) |
| input_validity | 차량 입력의 유효성: NONE, VALID, INVALID, STALE (3.6) |
| 결정 이력 | 평가 주기마다 1건씩 남기는 결정 기록. 최신 100건만 메모리에 보존 |
| PC/SIL | PC에서 SW를 실행하는 SW-in-the-Loop 검증 환경 |

## 3. 시스템 맥락

Use Case 다이어그램: `usecases/UC-overview.puml`

### 3.1 외부 인터페이스

| 인터페이스 | 방향 | 데이터 | 단위 / 범위 (OEM) | SW 내부 표현 (DEC-007, 021) | 주기 / freshness | 오류 처리 |
|-----------|------|--------|-------------------|------------------------------|------------------|-----------|
| OEM-IF-001 | Vehicle→SW | `vehicle_speed_kph`, `gear`, `source_timestamp_s` | km/h 0.0~300.0; P/N/D/R; s | 차속 `uint16` 0~3000 (0.1 km/h, 버림), 시각 `uint32` ms (버림, 0~4,294,967,295) | 평가 주기마다 스냅샷 1개. stale 판정은 SWR-013 | 범위 검사는 변환 전 값으로. 누락·형식·범위 오류는 그 필드 무효(SWR-022), 시각 오류는 SWR-032 |
| OEM-IF-002 | Vehicle→SW | `crash_status` | NONE / PENDING / CONFIRMED | 열거형 | 스냅샷 단위 | 미정 값은 필드 무효. 유효하면 다른 필드와 무관하게 평가(DEC-019) |
| OEM-IF-003 | Vehicle→SW | `rear_left_approach_risk`, `rear_right_approach_risk` | boolean | bool | 스냅샷 단위 | 누락·형식 오류는 필드 무효 |
| OEM-IF-004 | Driver→SW | `side`, `action`, `source` | left/right/all; lock/unlock; physical_button/avn/voice/mobile_app | 열거형. 명령 시각은 스냅샷 시각 | 이벤트. 평가 1회당 0~1개, 받은 주기에만 적용(SWR-034) | 누락·미등록 값은 거절(SWR-023) |
| OEM-IF-005 | SW→Actuator model | `lock_left`, `lock_right` | LOCK / RELEASE | 열거형 | 평가 주기마다 | 논리 출력까지만. 구동 피드백은 범위 밖 (NFR-L-003) |
| OEM-IF-006 | SW→Display | `state`, `priority_reason`, `reason_code`, `input_validity` (+ `lock_left`, `lock_right`, `command_result`, DEC-022) | 3.3~3.6 | 열거형 | 평가 주기마다 갱신, 조회 시 응답 | `priority_reason`은 `reason_code`와 1:1(SWR-015). 직렬화 실패는 Web 래퍼가 HTTP 500(SWR-029) |
| OEM-IF-007 | Vehicle→SW | `fire_detected`, `overtemperature_detected`, `adult_present` | boolean | bool | 스냅샷 단위 | 누락·형식 오류는 필드 무효 |
| OEM-IF-008 | Vehicle→SW | `isofix_left`, `isofix_right` | boolean | bool | 스냅샷 단위 | 누락·형식 오류는 필드 무효 |
| OEM-IF-009 | Vehicle→SW | `ignition_on`, `sensor_fault` | boolean | bool | 스냅샷 단위 | 누락·형식 오류는 필드 무효. `sensor_fault`는 유효하면 다른 필드와 무관하게 평가(DEC-019) |

- `gear`는 형식 검증 대상이지만 출력 결정에 쓰는 OEM 요구가 없다(OI-04).
- 차량 스냅샷의 모든 필드를 필수 입력으로 본다(OI-05).

### 3.2 액터

| 액터 | 종류 | 인터페이스 |
|------|------|-----------|
| 운전자 | 사람 | OEM-IF-004 (물리 버튼, AVN, 음성, 모바일 앱 경로) |
| 차량 신호 | 외부 시스템 | OEM-IF-001, 002, 003, 007, 008, 009 |
| 구동기 모델 | 외부 시스템 | OEM-IF-005 |
| 표시 장치 (Web 시뮬레이터) | 외부 시스템 | OEM-IF-006 |
| 검증자 (PC/SIL 하네스) | 사람 / 도구 | 고정 시계, 입력 재생, 이력 조회 |
| 평가 주기 타이머 | 시간 | 20 ms 주기 |

### 3.3 상태 (state, SWR-033, DEC-023)

평가 주기마다 위에서부터 처음 성립하는 조건의 상태가 된다.

| 순서 | 상태 | 조건 |
|:---:|------|------|
| 1 | INIT | 시작 후 유효 스냅샷을 한 번도 받지 않았고 `now_ms` − 시작 시각 ≤ 200 ms |
| 2 | FAULT | 이번 주기 `sensor_fault` 필드가 유효하고 TRUE |
| 3 | DEGRADED | stale이거나, 이번 스냅샷에 무효 필드가 있거나, 시작 후 200 ms를 넘도록 유효 스냅샷이 없음 |
| 4 | OFF | `ignition_on`이 유효하고 FALSE |
| 5 | OVERRIDE | 이번 주기에 SWR-006의 override가 기록됨 |
| 6 | NORMAL | 위 조건이 모두 아님 |

state는 출력 결정(4.1)과 별개로 보고된다. 예: 충돌 CONFIRMED와 sensor_fault가 동시에 성립하면 출력은 RELEASE(순위 1), state는 FAULT.

### 3.4 이유코드 (reason_code)와 priority_reason

| reason_code | priority_reason | 우선순위 (4.1) | 관련 SWR |
|-------------|-----------------|:---:|----------|
| CRASH_RELEASE | crash_confirmed | 1 | SWR-007, SWR-031 |
| CRASH_PENDING | crash_pending | 2 | SWR-008 |
| SENSOR_FAULT | sensor_fault | 3 | SWR-021 |
| INIT | init | 4 | SWR-026 |
| INPUT_STALE | input_stale | 4 | SWR-013 |
| INPUT_INVALID | input_invalid | 4 | SWR-022 |
| APPROACH_OVERRIDE | approach_override | 5 | SWR-006 |
| APPROACH_RISK | approach_risk | 5 | SWR-005, SWR-027 |
| FIRE | fire_detected | 6 | SWR-017 |
| OVERTEMP | overtemperature_detected | 6 | SWR-017 |
| IGNITION_OFF | ignition_off | 7 | SWR-020 |
| ADULT_PRESENT | adult_present | 8 | SWR-017 |
| ISOFIX | isofix | 9 | SWR-018 |
| AUTO_LOCK_SPEED | auto_lock_speed | 10 | SWR-003 |
| DRIVER_COMMAND | driver_command | 11 | SWR-001, SWR-002 |
| NO_CHANGE | no_change | 12 | SWR-030 |

같은 순위에 두 코드가 해당하면 표에서 위에 있는 코드를 쓴다(예: 화재와 과온이 동시에 TRUE면 FIRE, 순위 4에서 INIT과 INPUT_STALE이 겹치면 INIT은 3.3 INIT 조건일 때만).

### 3.5 명령 결과 (command_result, DEC-015)

| 값 | 의미 | 관련 SWR |
|----|------|----------|
| NONE | 이번 주기에 운전자 명령 없음 | SWR-034 |
| APPLIED | 명령이 가리키는 모든 도어에 적용됨 | SWR-001, SWR-002 |
| PARTIAL | `side`=all 명령이 한쪽 도어에만 적용됨 | SWR-004 |
| REJECTED | 명령이 가리키는 어느 도어에도 적용되지 않음(더 높은 순위 조건) | SWR-004, SWR-027 |
| INVALID | 명령 필드 누락·미등록 값으로 거절 | SWR-023 |

### 3.6 입력 유효성 (input_validity)

| 값 | 조건 |
|----|------|
| NONE | 시작 후 유효 스냅샷을 아직 받지 않음 |
| STALE | stale (SWR-013) |
| INVALID | 이번 스냅샷에 무효 필드가 있음 (SWR-022, SWR-032) |
| VALID | 위 조건이 모두 아님 |

## 4. 기능 요구사항

검증 기준의 "1번째 평가 주기"는 해당 입력을 받은 평가 주기를 말한다. 검증 기준의 사전 조건이 따로 없으면 state NORMAL, 유효 차속 0, 순위 1~10 조건 없음이다.

| ID | 요구사항 | 근거(상위) | 안전 등급 | 검증 기준 | 검증 방법 | 우선순위 | 관련 UC | 상태 |
|----|----------|------------|-----------|-----------|-----------|----------|---------|------|
| SWR-001 | SW는 유효한 운전자 LOCK 명령을 받으면 명령의 `side`(left/right/all)가 가리키는 도어 중 순위 1~10 조건이 없는 도어의 출력을 LOCK으로 해야 한다. | OEM-FR-001 | QM | 네 `source` × 세 `side` 12조합 각각: 1번째 평가 주기에 선택 도어 출력만 LOCK, 다른 도어 출력 유지, reason_code DRIVER_COMMAND, command_result APPLIED | 단위, SWE.6 | 상 | UC-001 | 검토 완료 |
| SWR-002 | SW는 유효한 운전자 RELEASE 명령을 받으면 명령의 `side`가 가리키는 도어 중 순위 1~10 조건이 없는 도어의 출력을 RELEASE로 해야 한다. | OEM-FR-001, DEC-010 | QM | 사전 출력 두 LOCK, action=unlock 12조합: 1번째 평가 주기에 선택 도어 출력만 RELEASE, DRIVER_COMMAND, APPLIED | 단위, SWE.6 | 상 | UC-001 | 검토 완료 |
| SWR-003 | SW는 유효 차속이 3.0 km/h 이상이면 순위 1~9 조건이 없는 도어의 출력을 LOCK으로 해야 한다. | OEM-FR-002, DEC-011 | QM | 차속 2.9, 2.96(→29) km/h: 출력 변화 없음. 3.0, 300.0 km/h: 1번째 평가 주기에 두 출력 LOCK, AUTO_LOCK_SPEED. 3.0 → 2.9 km/h에서 RELEASE 명령이 적용됨(히스테리시스 없음) | 단위, SWE.6 | 상 | UC-002 | 검토 완료 |
| SWR-004 | SW는 운전자 명령이 가리키는 도어가 순위 1~10 조건으로 출력이 정해지면 그 도어에 명령을 반영하지 않고, 반영된 도어가 없으면 command_result를 REJECTED, `side`=all에서 한쪽만 반영되면 PARTIAL로 기록해야 한다. | OEM-FR-001, DEC-010, DEC-015 | QM | 차속 3.0 km/h에서 RELEASE(all): 출력 LOCK 유지, reason_code AUTO_LOCK_SPEED, REJECTED. 좌측 ISOFIX TRUE에서 RELEASE(all): 우측만 RELEASE, PARTIAL, reason_code ISOFIX | 단위, SWE.6 | 상 | UC-001, UC-002, UC-008 | 검토 완료 |
| SWR-005 | SW는 어느 도어의 후측방 접근위험이 TRUE이면 순위 1~4 조건이 없을 때 그 도어 출력을 LOCK으로 하고 reason_code APPROACH_RISK를 기록해야 한다. | OEM-SR-002 | ASIL B | 좌측 접근위험 TRUE, 사전 출력 두 RELEASE: 1번째 평가 주기에 `lock_left` LOCK, `lock_right` RELEASE, APPROACH_RISK가 결정 이력에 기록 | 단위, 통합, SWE.6 | 상 | UC-003 | 검토 완료 |
| SWR-006 | SW는 접근위험 도어의 첫 억제 명령 시각부터 10,000 ms 이하인 명령 시각에 같은 도어의 RELEASE 명령이 다시 들어오면 그 평가 주기의 state를 OVERRIDE, reason_code를 APPROACH_OVERRIDE로 기록해야 한다. | OEM-FR-003, OEM-SR-002, DEC-004, DEC-017 | ASIL B | 첫 억제 후 +20 ms, +10,000 ms 재입력: OVERRIDE, APPROACH_OVERRIDE, 출력 LOCK(SWR-027). +10,020 ms 재입력: OVERRIDE 아님, 그 시각이 새 첫 억제. 다른 도어 재입력: OVERRIDE 아님 | 단위, SWE.6 | 상 | UC-001, UC-003 | 검토 완료 |
| SWR-007 | SW는 유효한 `crash_status`가 CONFIRMED이면 다른 모든 조건보다 우선해 두 출력을 RELEASE로 하고 reason_code CRASH_RELEASE를 기록해야 한다. | OEM-SR-001, DEC-005, DEC-019 | ASIL B | 사전 출력 두 LOCK, CONFIRMED 입력: 1번째 평가 주기(≤ 20 ms)에 두 출력 RELEASE, CRASH_RELEASE. 같은 스냅샷의 `gear`가 무효, `sensor_fault` TRUE, 접근위험 TRUE여도 같은 결과 | 단위, 통합, SWE.6 | 상 | UC-004, UC-006 | 검토 완료 |
| SWR-008 | SW는 유효한 `crash_status`가 PENDING이면 순위 1 조건이 없을 때 두 출력을 직전 확정 출력으로 유지하고 reason_code CRASH_PENDING을 기록해야 한다. | OEM-SR-001 (OEM 9장 PENDING 처리), DEC-008, DEC-016 | ASIL B | 사전 출력 (LOCK, RELEASE), PENDING: 출력 그대로, CRASH_PENDING. PENDING과 접근위험(우측), 화재, 차속 50 km/h, 운전자 명령을 각각 동시 입력: 출력 그대로, CRASH_PENDING. 다음 주기 CONFIRMED: SWR-007 | 단위, SWE.6 | 상 | UC-004 | 검토 완료 |
| SWR-009 | SW는 좌·우 접근위험을 도어별로 처리해, 한쪽 접근위험이 다른 쪽 도어의 출력과 명령 처리에 영향을 주지 않아야 한다. | OEM-SR-002 | ASIL B | 좌측 접근위험 TRUE, 우측 FALSE, RELEASE(right): 우측 RELEASE, 좌측 LOCK 유지, command_result APPLIED | 단위, SWE.6 | 상 | UC-003 | 검토 완료 |
| SWR-010 | SW는 평가 주기마다 결정 1건을, 시작 후 1부터 1씩 증가하는 이벤트 ID와 함께 결정 이력에 기록해야 한다. | OEM-NFR-002 | QM | 시작 후 5 평가 주기: 이력 이벤트 ID 1, 2, 3, 4, 5 | 단위 | 중 | UC-001, UC-011, UC-013 | 검토 완료 |
| SWR-011 | SW는 결정 이력 항목에 허용 필드 8개(event_id, eval_time_ms, lock_left, lock_right, state, reason_code, input_validity, command_result)만 저장해야 한다. | OEM-NFR-002, NFR-C-003, DEC-022 | QM | 이력 항목의 필드 집합이 허용 필드 8개와 같음(단위 테스트로 항목 구조·조회 결과 확인, 리뷰). 영상·음성·개인 식별자 필드 없음 | 단위, 리뷰 | 중 | UC-011 | 검토 완료 |
| SWR-012 | SW는 결정 이력을 프로세스 메모리에만 두고, SW가 다시 시작되면 빈 이력에서 시작해야 한다. | OEM-NFR-002 | QM | 이력 10건 기록 후 재초기화: 조회 결과 0건. 파일·영구 저장소 쓰기 없음(리뷰) | 통합, 리뷰 | 중 | UC-011 | 검토 완료 |
| SWR-013 | SW는 stale이면 state를 DEGRADED, input_validity를 STALE로 하고 순위 1~3 조건이 없을 때 직전 확정 출력을 유지하며 reason_code INPUT_STALE을 기록해야 한다. | OEM-SR-003, DEC-009, DEC-017 | ASIL B | 마지막 유효 스냅샷 시각 t: `now_ms` = t+200에서 NORMAL, t+220(200 ms 초과 후 첫 주기, ≤ 100 ms)에서 DEGRADED, STALE, INPUT_STALE, 출력 유지 | 단위, SWE.6 | 상 | UC-001, UC-005, UC-013 | 검토 완료 |
| SWR-014 | SW는 상태 조회 요청에 `lock_left`, `lock_right`, state, input_validity, reason_code, priority_reason, command_result를 직전 평가 결과대로 담아 응답해야 한다. | OEM-FR-004, DEC-022 | QM | 6개 state 각각에서 조회: 응답 7개 필드가 직전 평가 결과와 일치 | 통합, SWE.6 | 중 | UC-010 | 검토 완료 |
| SWR-015 | SW는 응답의 `priority_reason`을 3.4 표에서 `reason_code`와 1:1로 대응하는 값으로 제공해야 한다. | OEM-FR-004, OEM-IF-006 | QM | 3.4 표의 16개 reason_code 각각: 응답 priority_reason이 표와 일치 | 단위, 통합 | 중 | UC-010 | 검토 완료 |
| SWR-016 | SW는 같은 초기 상태에서 같은 입력 순서(평가 시각 포함)를 받으면 같은 결정 이력을 만들어야 한다. | OEM-NFR-001 | QM | 고정 시계로 같은 입력 벡터를 1,000회 재생: 결정 이력 전체 해시 1,000개가 모두 같음 | 통합, SWE.6 | 중 | UC-012 | 검토 완료 |
| SWR-017 | SW는 `fire_detected`, `overtemperature_detected`, `adult_present` 중 하나가 유효한 TRUE이면 더 높은 순위 조건이 없는 도어의 출력을 RELEASE로 하고 입력별 reason_code를 기록해야 한다. | OEM-FR-005 | QM | 사전 출력 두 LOCK, 각 입력 단독 TRUE: 1번째 평가 주기에 두 출력 RELEASE, reason_code 각각 FIRE, OVERTEMP, ADULT_PRESENT | 단위, SWE.6 | 상 | UC-007 | 검토 완료 |
| SWR-018 | SW는 한쪽 ISOFIX 연결 입력이 TRUE이면 순위 1~8 조건이 없을 때 그 쪽 출력만 LOCK으로 하고 반대쪽 출력은 유지해야 한다. | OEM-FR-006 | QM | 사전 출력 두 RELEASE, `isofix_left`만 TRUE: 1번째 평가 주기에 `lock_left` LOCK, `lock_right` RELEASE, ISOFIX. 우측 대칭 | 단위, SWE.6 | 상 | UC-008 | 검토 완료 |
| SWR-019 | (결번: OEM 9장 추적성에 없는 번호, OI-08) | – | – | – | – | – | – | – |
| SWR-020 | SW는 유효한 `ignition_on`이 FALSE이면 순위 1~6 조건이 없는 도어의 출력을 RELEASE로 하고 reason_code IGNITION_OFF를 기록해야 한다(state OFF는 SWR-033). | OEM-FR-007 | QM | 사전 출력 두 LOCK, `ignition_on` FALSE: 1번째 평가 주기에 두 출력 RELEASE, state OFF, IGNITION_OFF | 단위, SWE.6 | 상 | UC-009 | 검토 완료 |
| SWR-021 | SW는 유효한 `sensor_fault`가 TRUE이면 순위 1~2 조건이 없을 때 직전 확정 출력을 유지하고 reason_code(경고코드) SENSOR_FAULT를 기록해야 한다. | OEM-SR-004, DEC-019 | ASIL B | 사전 출력 (LOCK, RELEASE), `sensor_fault` TRUE: 1번째 평가 주기에 출력 그대로, state FAULT, SENSOR_FAULT. 같은 주기 LOCK 명령·차속 3.0 km/h·`gear` 무효를 넣어도 출력 그대로 | 단위, SWE.6 | 상 | UC-006 | 검토 완료 |
| SWR-022 | SW는 `crash_status`, `sensor_fault` 외의 스냅샷 필드가 누락되었거나 형식·범위(3.1, 변환 전 값 기준)를 벗어나면 state를 DEGRADED, input_validity를 INVALID로 하고 순위 1~3 조건이 없을 때 직전 확정 출력을 유지하며 reason_code INPUT_INVALID를 기록해야 한다. | OEM-SR-003, OEM-IF-001~003, 007~009, DEC-009, DEC-019, DEC-021 | ASIL B | 차속 -0.04, 300.04 km/h, 숫자가 아닌 값, `gear`="X", 불리언이 아닌 접근위험, 필드 누락 각각: 1번째 평가 주기에 DEGRADED, INVALID, INPUT_INVALID, 출력 유지. 차속 0.0, 300.0 km/h는 유효. `crash_status` 미정 값: INVALID, DEGRADED(순위 1·2 평가 안 함) | 단위, SWE.6 | 상 | UC-001, UC-002, UC-003, UC-004, UC-005, UC-006, UC-007, UC-008, UC-009, UC-013 | 검토 완료 |
| SWR-023 | SW는 운전자 명령의 필드가 누락되었거나 등록되지 않은 값이면 명령을 출력에 반영하지 않고 command_result를 INVALID로 기록해야 한다. | OEM-IF-004, DEC-015 | QM | `side`="middle", `action`="toggle", `source`="sms", 필드 누락 각각: 출력 변화 없음, INVALID, state·input_validity 변화 없음 | 단위 | 중 | UC-001, UC-005 | 검토 완료 |
| SWR-024 | SW는 DEGRADED 상태에서 무효 필드가 없는 유효 스냅샷을 받으면 그 평가 주기부터 출력을 4.1에 따라 다시 결정해야 한다. | OEM-SR-003, DEC-009 | ASIL B | DEGRADED에서 유효 스냅샷(차속 0, 조건 없음) 수신: 같은 주기에 state NORMAL, VALID, reason_code NO_CHANGE. 차속 3.0 km/h 유효 스냅샷 수신: 같은 주기에 두 출력 LOCK | 단위, SWE.6 | 상 | UC-005 | 검토 완료 |
| SWR-025 | SW는 평가 주기마다 도어별로 성립한 조건 중 4.1 표의 순위가 가장 높은 조건으로 그 도어 출력을 정하고, 두 도어를 정한 조건 중 높은 순위 조건의 reason_code를 기록해야 한다. | OEM-SR-001, OEM-SR-002, OEM-SR-004, OEM-FR-005~007, DEC-003, DEC-016, DEC-020 | ASIL B | 4.1 표의 인접 순위 쌍(1-2, 2-3, …, 10-11) 각각 동시 주입: 높은 순위 조건의 출력과 reason_code. 좌측 접근위험(5) + 화재(6): 좌측 LOCK, 우측 RELEASE, APPROACH_RISK | 단위, 통합, SWE.6 | 상 | UC-001, UC-002, UC-003, UC-004, UC-006, UC-007, UC-008, UC-009, UC-013 | 검토 완료 |
| SWR-026 | SW는 시작(초기화)하면 두 출력을 RELEASE, state를 INIT, input_validity를 NONE, reason_code를 INIT로 해야 한다. | OEM-FR-007 ("초기 해제 상태"), DEC-020, DEC-023 | ASIL B | 초기화 직후 조회: 두 출력 RELEASE, INIT, NONE, INIT. 시작 후 220 ms까지 스냅샷이 없으면 DEGRADED(SWR-033) | 단위, SWE.6 | 상 | UC-010, UC-011, UC-013 | 검토 완료 |
| SWR-027 | SW는 접근위험이 TRUE인 도어에 대한 운전자 RELEASE 명령을 반영하지 않고 그 도어 출력을 LOCK으로 유지해야 한다. | OEM-SR-002, DEC-004 | ASIL B | 좌측 접근위험 TRUE에서 RELEASE(left)를 50 주기 연속 입력: 매 주기 `lock_left` LOCK, command_result REJECTED, reason_code APPROACH_RISK 또는 APPROACH_OVERRIDE | 단위, 통합, SWE.6 | 상 | UC-001, UC-003 | 검토 완료 |
| SWR-028 | SW는 결정 이력을 최신 100건까지만 보존하고, 101번째 기록 때 가장 오래된 항목을 지워야 한다. | OEM-NFR-002 | QM | 101 평가 주기 후 조회: 이벤트 ID 2~101의 100건이 ID 오름차순 | 단위, 통합 | 중 | UC-011 | 검토 완료 |
| SWR-029 | Web 래퍼는 상태·이력 응답의 직렬화에 실패하면 HTTP 상태 500을 돌려줘야 한다. (Web 래퍼에만 할당) | OEM-IF-006 | QM | 직렬화 실패를 주입: HTTP 500, 제어 라이브러리 상태 변화 없음 | SWE.6 | 하 | UC-010 | 검토 완료 |
| SWR-030 | SW는 어느 도어에도 순위 1~11 조건이 성립하지 않으면 두 출력을 직전 확정 출력으로 유지하고 reason_code NO_CHANGE를 기록해야 한다. | OEM-FR-007 (유지 동작), DEC-003 | ASIL B | 사전 출력 (LOCK, RELEASE), 조건 없는 유효 스냅샷: 출력 그대로, NO_CHANGE | 단위 | 상 | UC-013 | 검토 완료 |
| SWR-031 | SW는 충돌 CONFIRMED를 한 번 받으면 SW가 다시 시작될 때까지 순위 1 조건이 계속 성립한 것으로 처리해야 한다. | OEM-SR-001 ("이후 입력 주기에도 유지"), OI-06 | ASIL B | CONFIRMED 후 `crash_status` NONE, 차속 50 km/h, 접근위험 TRUE, sensor_fault TRUE, LOCK 명령을 100주기 입력: 매 주기 두 출력 RELEASE, CRASH_RELEASE. 재초기화 후 해제 | 단위, 통합, SWE.6 | 상 | UC-004 | 검토 완료 |
| SWR-032 | SW는 스냅샷 시각이 없거나, 변환 전 값이 0 미만이거나 4,294,967.295 s를 넘거나, 마지막 유효 스냅샷 시각보다 과거이거나, `now_ms`보다 미래이면 그 스냅샷 전체를 무효로 처리해야 한다(SWR-022와 같은 결과). | OEM-SR-003, OEM-IF-001, DEC-017 | ASIL B | 마지막 유효 시각 1,000 ms에서 999 ms 스냅샷, `now_ms` 2,000에서 2,001 ms 스냅샷, -0.001 s, 누락 각각: DEGRADED, INVALID, 출력 유지, 마지막 유효 시각 1,000 ms 그대로. 1,000 ms(같은 시각)는 유효 | 단위, SWE.6 | 상 | UC-005 | 검토 완료 |
| SWR-033 | SW는 평가 주기마다 3.3 표의 순서대로 처음 성립하는 조건으로 state를 정해야 한다. | OEM-SR-003, OEM-SR-004, OEM-FR-003, OEM-FR-007, DEC-023, DEC-020 | ASIL B | 3.3 표 6개 조건 각각 단독: 해당 state. 인접 쌍(INIT-FAULT … OVERRIDE-NORMAL) 동시: 위 순서의 state. FAULT·OFF·OVERRIDE 조건이 사라진 다음 주기: NORMAL | 단위, SWE.6 | 상 | UC-003, UC-006, UC-009, UC-013 | 검토 완료 |
| SWR-034 | SW는 운전자 명령을 받은 평가 주기에만 적용하고 이후 평가 주기로 보관하지 않아야 한다. 명령이 없는 주기의 command_result는 NONE이다. | OEM-IF-004, DEC-018, DEC-020 | ASIL B | DEGRADED 주기에 받은 RELEASE: REJECTED, 다음 주기 NORMAL 복귀 후에도 적용되지 않음, 그 주기 NONE | 단위 | 중 | UC-001 | 검토 완료 |

### 4.1 우선순위 표 (SWR-025, DEC-003, DEC-016)

| 순위 | 조건 | 적용 범위 | 출력 | reason_code |
|:---:|------|-----------|------|-------------|
| 1 | 유효한 `crash_status` CONFIRMED, 또는 이전에 CONFIRMED를 받음(SWR-031) | 두 도어 | RELEASE | CRASH_RELEASE |
| 2 | 유효한 `crash_status` PENDING | 두 도어 | 직전 확정 출력 유지 | CRASH_PENDING |
| 3 | 유효한 `sensor_fault` TRUE | 두 도어 | 직전 확정 출력 유지 | SENSOR_FAULT |
| 4 | 유효 스냅샷 없음(INIT), stale, 무효 필드 | 두 도어 | 직전 확정 출력 유지 | INIT / INPUT_STALE / INPUT_INVALID |
| 5 | 후측방 접근위험 TRUE | 해당 도어 | LOCK, RELEASE 명령 미반영 | APPROACH_OVERRIDE / APPROACH_RISK |
| 6 | `fire_detected` 또는 `overtemperature_detected` TRUE | 두 도어 | RELEASE | FIRE / OVERTEMP |
| 7 | `ignition_on` FALSE | 두 도어 | RELEASE | IGNITION_OFF |
| 8 | `adult_present` TRUE | 두 도어 | RELEASE | ADULT_PRESENT |
| 9 | ISOFIX 연결 TRUE | 해당 도어 | LOCK | ISOFIX |
| 10 | 유효 차속 ≥ 3.0 km/h | 두 도어 | LOCK | AUTO_LOCK_SPEED |
| 11 | 유효한 운전자 명령 | 선택한 도어 | 명령대로 | DRIVER_COMMAND |
| 12 | 1~11 없음 | 두 도어 | 직전 확정 출력 유지 | NO_CHANGE |

- 순위 5~11은 순위 4가 성립하지 않을 때만(무효 필드가 없는 fresh 스냅샷일 때만) 평가한다. 순위 1~3은 해당 필드가 유효하면 순위 4와 무관하게 평가한다(DEC-019).
- 도어별 조건(5, 9, 11)은 그 도어에서만 낮은 순위 조건을 덮는다. 예: 좌측 접근위험(5) + 화재(6): 좌측 LOCK, 우측 RELEASE.
- 두 도어를 정한 조건이 다르면 reason_code는 높은 순위 조건의 코드다(위 예: APPROACH_RISK).
- 운전자 명령 결과는 reason_code가 아니라 command_result로 기록한다(3.5, DEC-015).

## 5. 비기능 요구사항

### 5.1 품질 요구사항 (ISO/IEC 25010:2023)

| ID | 특성 | 부특성 | 요구사항 | 측정 지표 | 목표 값 | 측정 방법 | 근거(상위) |
|----|------|--------|----------|-----------|---------|-----------|------------|
| NFR-Q-001 | 성능 효율성 | 시간 반응성 | 충돌 CONFIRMED 입력부터 두 출력 RELEASE까지의 지연 | 스냅샷 시각과 출력이 바뀐 평가 시각의 차 | ≤ 300 ms (설계 목표: 1 평가 주기) | PC/SIL 고정 시계로 시각 차 측정 | OEM-SR-001 |
| NFR-Q-002 | 성능 효율성 | 시간 반응성 | stale 성립(200 ms 초과)부터 DEGRADED 진입까지의 지연 | 200 ms를 넘은 시각과 DEGRADED가 된 평가 시각의 차 | ≤ 100 ms (설계 목표: ≤ 20 ms) | PC/SIL 고정 시계 | OEM-SR-003 |
| NFR-Q-003 | 성능 효율성 | 자원 활용성 | 평가 1회의 계산량과 메모리가 입력·이력 크기에 무관해야 한다 | 평가 함수의 시간 복잡도, 동적 할당 수 | O(1), 동적 할당 0 | 코드 리뷰(`@par Complexity`), 품질 게이트 | 프로젝트 결정: 20 ms 주기 보장(DEC-006), CLAUDE.md 1.5 |
| NFR-Q-004 | 성능 효율성 | 용량 | 결정 이력 보존 건수 | 조회 가능한 최대 건수 | 정확히 100 | 단위 테스트(SWR-028) | OEM-NFR-002 |
| NFR-Q-005 | 신뢰성 | 무결함성 | 같은 입력 순서의 재생 결과 동일성(결정론) | 1,000회 재생 결과 해시의 서로 다른 값 개수 | 1 | PC/SIL 재생 테스트(SWR-016) | OEM-NFR-001 |
| NFR-Q-006 | 안전성 | 페일 세이프 | 입력 이상(stale, 무효, sensor fault, PENDING) 시 출력이 새 값으로 바뀌지 않아야 한다 | 이상 주입 시 출력 변경 횟수 | 0 (충돌 CONFIRMED 해제 제외) | SWE.6 이상 주입 테스트(SWR-008, 013, 021, 022, 032) | OEM-SR-003, OEM-SR-004 |
| NFR-Q-007 | 보안성 | 기밀성 | 결정 이력과 상태 응답에 영상·음성·개인 식별 정보가 없어야 한다 | 허용 필드 외 필드 수 | 0 | 리뷰 + 조회 결과 점검(SWR-011, 014) | OEM-NFR-002, OEM 2장 프로젝트 제약 |
| NFR-Q-008 | 호환성 | 상호운용성 | 외부 인터페이스 계약(OEM-IF-001~009)의 필드명·값 집합·범위를 그대로 따른다(DEC-022 추가 필드 제외) | 계약과 다른 필드·값 수 | 0 | 통합 테스트, Web 시뮬레이터 응답 점검 | OEM-IF-001~009 |
| NFR-Q-009 | 유지보수성 | 시험성, 분석성 | 소스 코드가 `CLAUDE.md` 2장 품질 기준을 만족한다 | 단위 MC/DC, 통합 함수 커버리지, Cppcheck·Lizard·주석률 위반 | `CLAUDE.md` 2.1~2.4 목표 | `run_tests.py`, `quality_gate.py` | 프로젝트 결정: CLAUDE.md 2장, ASIL B 검증 수준 |

특성별 검토 결과:

| 특성 | 해당 여부 | 관련 ID / 사유 |
|------|-----------|----------------|
| 기능 적합성 | 해당 | 4장 SWR 전체가 완전성·정확성을 정의한다. 별도 NFR-Q는 두지 않는다 |
| 성능 효율성 | 해당 | NFR-Q-001~004 |
| 호환성 | 해당 | NFR-Q-008 (공존성은 단일 프로세스 SW라 해당 없음) |
| 상호작용 능력 | 일부 해당 | 표시 정보 제공은 SWR-014, 015. 양산 HMI 사용성은 범위 밖(NFR-L-007) |
| 신뢰성 | 해당 | NFR-Q-005. 가용성·복구성은 PC/SIL 범위에서 SWR-024(DEGRADED 복귀)로 다룬다 |
| 보안성 | 해당 | NFR-Q-007. 인증성·부인 방지는 운전자 명령 경로의 인증이 OEM 입력에 없고 PC/SIL 범위 밖이라 해당 없음(OI-09) |
| 유지보수성 | 해당 | NFR-Q-009 |
| 유연성 | 해당 없음 | 대상 플랫폼이 PC/SIL 하나로 정해져 있다. Web 래퍼 교체 가능성은 제약(NFR-C-007)으로 다룬다 |
| 안전성 | 해당 | NFR-Q-006, ASIL B 요구(SWR-005~009, 013, 021, 022, 024~027, 030~034) |

### 5.2 제한사항

| ID | 제한 내용 | 출처 | 영향 |
|----|-----------|------|------|
| NFR-L-001 | SW는 PC/SIL과 Web 시뮬레이터에서만 실행·검증한다. HIL, 실차, 타깃 ECU, RTOS는 다루지 않는다 | OEM 1.3, 3장 | SWE.6 검증 환경 |
| NFR-L-002 | 도어 래치, 구동기 HW, CAN/LIN 드라이버, 전기 출력은 다루지 않는다. SW 출력은 논리 명령이다 | OEM 3장 | 아키텍처 경계 |
| NFR-L-003 | 출력이 실제로 적용되었는지(구동 피드백)는 검증하지 않는다 | OEM-IF-005 | SWE.5, SWE.6 |
| NFR-L-004 | 센서 성능과 진단 설계는 다루지 않는다. 성인 존재는 불리언 시험 신호로만 받는다 | OEM 2장, 3장 | 입력 정의 |
| NFR-L-005 | HARA, ASIL 도출, ISO 26262 Part 3, 인증·적합성 평가는 하지 않는다. 안전 등급은 OEM 할당과 DEC-020 상속 규칙을 따른다 | OEM 1.2, 2장 | 안전 등급 표시 |
| NFR-L-006 | 대한민국 법규(자동차규칙 제29조, 제102조, 제104조, 별표 14, 14의2) 적용성은 차종 확정 전이라 판단하지 않는다. PC/SIL 결과는 물리 시험을 대체하지 않는다 | OEM 7장 | 검증 결과 해석 |
| NFR-L-007 | Web 시뮬레이터는 시험 입력과 결과의 가시화 도구이며, 양산 HMI와 사용성 인증 대상이 아니다 | OEM 3장 | Web 래퍼 범위 |

### 5.3 제약사항

| ID | 제약 내용 | 출처 | 적용 단계 |
|----|-----------|------|-----------|
| NFR-C-001 | 제어 SW의 구현 언어는 C11(Clang 18 이상)이다 | 프로젝트 결정: CLAUDE.md 4장, DEC-001 | 아키텍처, 구현 |
| NFR-C-002 | ISO 26262-6:2018 중 프로젝트가 선정한 SW 활동을 ASIL B 수준으로 적용한다. 준수·인증은 주장하지 않는다 | OEM 1.3, 2장 | 전 단계 |
| NFR-C-003 | 영상·음성 원본과 개인 식별 정보를 입력받거나 저장하지 않는다 | OEM 2장 프로젝트 제약, OEM-NFR-002, OEM 7장 | 아키텍처, 구현 |
| NFR-C-004 | 동적 메모리, `goto`, 재귀를 쓰지 않고 `CLAUDE.md` 2.5 코딩 규칙(CR-01~06)을 따른다 | 프로젝트 결정: CLAUDE.md 2.5 | 구현 |
| NFR-C-005 | 제어 로직은 부동소수점을 쓰지 않는다. 차속은 0.1 km/h 단위 정수, 시각은 ms 단위 정수로 다루며, 변환은 입력 어댑터에서 버림으로 한다 | DEC-007, DEC-021 | 아키텍처, 구현 |
| NFR-C-006 | 제어 로직은 시스템 시계를 직접 읽지 않고, 평가 시각을 입력으로 받는다(고정 시계 재생 가능) | OEM-NFR-001, DEC-006, DEC-017 | 아키텍처, 구현 |
| NFR-C-007 | Web 시뮬레이터는 Python 3.12 래퍼로 만들며 제어 로직을 두지 않고 C 라이브러리 API만 호출한다 | DEC-001, OEM 3장 | 아키텍처, 스프린트 3 |

## 6. 요구사항 분석

### 6.1 요구사항 간 의존성과 우선순위

- 출력 결정은 SWR-025의 우선순위 표(4.1) 하나로 정한다. 각 조건 요구(SWR-003, 005, 007, 008, 013, 017, 018, 020~022, 030)는 "그 조건이 가장 높은 순위일 때의 출력"을 정의하고, 동시 성립 시의 결과는 SWR-025가 정의한다. state는 출력과 별개로 SWR-033이 정한다.
- 상충 해소:
  - OEM-SR-002(해제 억제)와 OEM-FR-003(override): FR-003 수용기준은 상태·이유코드 생성만 요구하므로 override를 기록하되 LOCK을 유지한다(SWR-006, 027, DEC-004). QM 요구가 ASIL B 요구를 무력화하지 않는다. OEM 확인: OQ-002.
  - OEM-SR-001(충돌 해제 우선)과 OEM-SR-004(sensor fault 출력 유지): 충돌 해제를 우선한다(SWR-007, DEC-005). OEM 확인: OQ-003.
  - OEM-FR-002(주행 중 자동 잠금)와 OEM-FR-005(성인 탑승 강제 해제): 성인 탑승을 위에 둔다(순위 8 > 10). OEM 확인: OQ-010(OI-11).
  - 이유코드 하나에 명령 결과까지 담으면 순위 규칙과 모순되므로, 명령 결과를 command_result로 분리했다(DEC-015).
- 의존: 순위 5~11은 무효 필드가 없는 fresh 스냅샷에서만 평가된다(SWR-013, 022, 032). SWR-010, 014, 015, 028은 SWR-025·033의 결과를 그대로 기록·보고한다.
- 안전 등급 상속(DEC-020): SWR-025, 030(중재), SWR-026(초기 출력), SWR-031(충돌 유지), SWR-032(시각 검증), SWR-033(상태), SWR-034(명령 수명)는 ASIL B 요구(SWR-005~009, 013, 021, 022, 027)의 출력 경로에 있다. 등급을 나누면 QM 부분이 ASIL B 출력을 바꾸지 못한다는 간섭 배제 근거가 필요하므로, ASIL B로 개발한다. 특히 SWR-026은 첫 평가 전 출력(RELEASE)이 순위 2~4의 "직전 확정 출력"으로 그대로 이어지므로 ASIL B 출력에 직접 영향을 준다.

### 6.2 운영 환경(인터페이스, 실행 환경, 타이밍) 영향

- **실행 환경**: PC/SIL에서 C 라이브러리로 실행하며, 테스트 하네스와 Web 래퍼가 같은 API를 쓴다(NFR-C-007). 평가 시각은 호출자가 넣는 고정 시계 값이다(NFR-C-006).
- **시간 기준(DEC-017)**: freshness는 `now_ms`와 스냅샷 시각의 차로 잰다. 시작 직후는 시작 시각을 기준으로 200 ms를 잰다. override 창은 명령 시각(= 스냅샷 시각) 기준이다. 모든 시각은 ms 정수이며 `uint32` 범위(약 49.7일) 안에서 단조 증가한다고 가정하고, 역전·미래 시각은 무효로 처리한다(SWR-032).
- **타이밍**: 평가 주기 20 ms(DEC-006)에서 입력 변화는 그 입력을 받은 평가에 반영된다. 최악 지연은 1주기(20 ms)로 NFR-Q-001(300 ms), NFR-Q-002(100 ms)를 만족한다.
- **수치 변환(DEC-021)**: 범위 검사는 변환 전 값으로 하고, 변환은 버림이다. 따라서 정수 비교(차속 ≥ 30)가 원래 값 비교(v ≥ 3.0)와 같고, 300.0 km/h 초과 값이 3000으로 접혀 유효해지지 않는다.
- **자원**: 결정 이력 100건 고정 크기, 동적 메모리 없음(NFR-Q-003, NFR-C-004).
- **기술적 실현 가능성**: 모든 조건이 상수 개 입력의 비교라 평가 1회는 상수 시간이며 20 ms 안에 충분히 끝난다. 결정론(SWR-016)은 부동소수점·시스템 시계 미사용(NFR-C-005, 006)으로 보장한다.

### 6.3 Open Issues

OEM 질의는 `docs/00_project/oem_queries.md`에서 관리하며, 답변 전에는 연결된 결정을 적용한다.

| No | 질의 내용 | 관련 ID | 담당 | 상태 |
|----|-----------|---------|------|------|
| OI-01 | 실행 환경 C 구현 수용 여부 | OQ-001, DEC-001, NFR-C-001, NFR-C-007 | OEM-A SW Requirements Owner | 열림 (잠정 적용) |
| OI-02 | override 시 실제 해제 여부 | OQ-002, DEC-004, SWR-006, SWR-027 | OEM-A SW Requirements Owner | 열림 (잠정 적용) |
| OI-03 | 입력 간 우선순위 전체 | OQ-003, DEC-003, SWR-025 | OEM-A SW Requirements Owner | 열림 (잠정 적용) |
| OI-04 | `gear`를 출력 결정에 쓰는 요구가 없음. 운전자 해제 조건에 기어를 포함해야 하는지 | OQ-007, SWR-002 | OEM-A SW Requirements Owner | 열림 (기어 미사용으로 적용) |
| OI-05 | 필수 입력의 범위. 차량 스냅샷 전체를 필수로 보았음 | OQ-014, SWR-013, SWR-022 | OEM-A SW Requirements Owner | 열림 (전체 필수로 적용) |
| OI-06 | 충돌 해제 유지 기간. SW 재시작까지 유지로 가정 | OQ-011, SWR-031 | OEM-A SW Requirements Owner | 열림 (재시작까지 유지로 적용) |
| OI-07 | "제어결정"의 단위. 평가 주기마다 1건(20 ms 주기에서 100건 = 2 s 분량) | OQ-012, SWR-010 | OEM-A SW Requirements Owner | 열림 (주기당 1건으로 적용) |
| OI-08 | SWR-019 결번의 의도 | OQ-008, DEC-012 | OEM-A SW Requirements Owner | 열림 |
| OI-09 | 음성·모바일 앱 명령 경로의 인증 요구 유무 | OQ-013, SWR-001, SWR-002 | OEM-A SW Requirements Owner | 열림 (인증 없음으로 적용) |
| OI-10 | crash PENDING, DEGRADED 출력, 평가 주기, 히스테리시스의 잠정값 | OQ-004~007, DEC-006~011, DEC-016 | OEM-A SW Requirements Owner | 열림 (잠정 적용) |
| OI-11 | 성인 탑승 입력만으로 주행 중에도 강제 해제하는 것이 의도인지 | OQ-010, SWR-017, SWR-025 | OEM-A SW Requirements Owner | 열림 (요구대로 해제) |
| OI-12 | 필드 단위 유효성 판정 수용 여부 | OQ-015, DEC-019, SWR-007, SWR-022 | OEM-A SW Requirements Owner | 열림 (필드 단위로 적용) |
| OI-13 | 운전자 명령의 수명과 결과 보고 방식 | OQ-016, DEC-015, DEC-018, SWR-004, SWR-034 | OEM-A SW Requirements Owner | 열림 (이벤트, command_result로 적용) |
| OI-14 | 스냅샷 시각의 범위·역전·미래 값 처리와 시작 기준 시각 | OQ-017, DEC-017, SWR-032 | OEM-A SW Requirements Owner | 열림 (무효 처리로 적용) |
| OI-15 | 리뷰 결함 조치로 추가한 "제안" 결정 DEC-015~023의 사용자 확인 | DEC-015~023 | 사용자 | 닫힘 (2026-12-11 사용자 승인, DEC-015~019 잠정) |

## 7. 추적성

`docs/traceability.md` 참조. 상위 요구 → SW 요구 커버리지 요약:

| 상위 요구 | SW 요구 | 비고 |
|-----------|---------|------|
| OEM-SR-001 | SWR-007, SWR-008, SWR-025, SWR-031, NFR-Q-001 | OEM 9장 계획(SWR-007, 008) + 중재, 유지, 시간 |
| OEM-SR-002 | SWR-005, SWR-006, SWR-009, SWR-025, SWR-027 | OEM 9장 계획 + 해제 억제 분리 |
| OEM-SR-003 | SWR-013, SWR-022, SWR-024, SWR-032, SWR-033, NFR-Q-002, NFR-Q-006 | OEM 9장 계획(SWR-013) + 형식·범위·시각 검증, 복귀, 상태 |
| OEM-SR-004 | SWR-021, SWR-025, SWR-033, NFR-Q-006 | OEM 9장 계획 |
| OEM-FR-001 | SWR-001, SWR-002, SWR-004 | OEM 9장 계획 |
| OEM-FR-002 | SWR-003 | OEM 9장 계획 |
| OEM-FR-003 | SWR-006, SWR-033 | OEM 9장 계획 |
| OEM-FR-004 | SWR-014, SWR-015 | OEM 9장 계획 |
| OEM-FR-005 | SWR-017, SWR-025 | OEM 9장 계획 |
| OEM-FR-006 | SWR-018 | OEM 9장 계획 |
| OEM-FR-007 | SWR-020, SWR-025, SWR-026, SWR-030, SWR-033 | OEM 9장 계획(SWR-020) + 초기 상태, 유지 |
| OEM-NFR-001 | SWR-016, NFR-Q-005, NFR-C-006 | OEM 9장 계획 |
| OEM-NFR-002 | SWR-010, SWR-011, SWR-012, SWR-028, NFR-Q-004, NFR-Q-007, NFR-C-003 | OEM 9장 계획 + 보존 건수 분리 |
| OEM-IF-001~009 | SWR-022, SWR-023, SWR-015, SWR-029, SWR-032, SWR-034, NFR-Q-008 | 인터페이스 계약 |
