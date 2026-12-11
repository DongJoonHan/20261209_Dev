# SW 상세 설계서: COMP-InputValidator

| 항목 | 내용 |
|------|------|
| 문서 ID | SWD-InputValidator |
| 버전 | 0.1 |
| 입력 | SWA-ECL 0.1, SRS-ECL 0.2 |
| 스프린트 | SPRINT-01 (SR-003 입력 검증·freshness. 이 컴포넌트는 전체 범위) |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |
| 상태 | 검토 완료 (리뷰어 리뷰는 DEC-024에 따라 생략, 자체 점검 완료) |

## 1. 모듈 구조
`diagrams/modules.puml`

| 모듈 ID | 파일 | 책임 (한 문장) | 안전 등급 | 인터페이스 필요 (기준 번호) | 헤더 | 추적 (SWR / IF) |
|---------|------|----------------|-----------|-----------------------------|------|-----------------|
| MOD-InputValidator | src/input_validator/input_validator.c | IF-InputValidator를 구현해 스냅샷·명령 검증 결과를 조립한다 | ASIL B | 예 (1, 2, 3, 4) | input_validator_if.h | SWR-022, SWR-023, SWR-024, SWR-034 / IF-InputValidator |
| MOD-FieldCheck | src/input_validator/field_check.c | 원시 필드 하나의 범위를 검사하고 내부 단위로 변환한다 | ASIL B | 예 (1, 3, 4) | field_check.h | SWR-022, SWR-023, SWR-032 |
| MOD-Freshness | src/input_validator/freshness.c | 마지막 유효 스냅샷 시각을 관리해 입력 유효성을 분류한다 | ASIL B | 예 (1, 2, 3, 4) | freshness.h | SWR-013, SWR-024, SWR-026, SWR-032, SWR-033 |

## 2. 모듈 상세: MOD-FieldCheck

### 2.1 데이터 설계

| 이름 | 종류 | 타입 | 범위 / 초기값 | 설명 | 추적 |
|------|------|------|---------------|------|------|
| FIELD_SPEED_MAX_MKPH | 상수 | int | 300000 | 300.0 km/h (0.001 km/h) | SWR-022 |
| FIELD_SPEED_MKPH_PER_X10 | 상수 | int | 100 | 0.001 → 0.1 km/h | DEC-021 |
| FIELD_TIME_MAX_US | 상수 | long long | 4,294,967,295,000 | 4,294,967.295 s | SWR-032 |
| FIELD_TIME_US_PER_MS | 상수 | long long | 1000 | µs → ms | DEC-021 |
| FIELD_BOOL_MAX | 상수 | int | 1 | 불리언 코드 최댓값 | SWR-022 |

상태 없음.

### 2.2 인터페이스 (`field_check.h`)

| 함수 | 매개변수 | 리턴값과 의미 | 사전 조건 | 사후 조건 | 오류 처리 |
|------|----------|---------------|-----------|-----------|-----------|
| FieldCheck_Bool | in field, out bool* | E_OK 유효 / E_NOT_OK 무효·NULL | – | 유효면 값 기록 | 무효면 출력 미변경 |
| FieldCheck_Code | in field, in max_code 0..255, out uint8_t* | 동일 | – | 동일 | 동일 |
| FieldCheck_Speed | in field(0.001 km/h), out uint16_t*(0.1 km/h) | 동일 | – | 동일 | 동일 |
| FieldCheck_Time | in RawTime_t*(µs), out uint32_t*(ms) | 동일 | – | 동일 | 동일 |

### 2.3 함수 설계

#### `Std_ReturnType FieldCheck_Bool(const RawField_t *field, bool *value)`
- 책임: 불리언 필드를 검사한다.
- 알고리즘:
```
result = E_NOT_OK
IF field != NULL AND value != NULL AND field->status == FIELD_PRESENT
   AND field->value >= 0 AND field->value <= FIELD_BOOL_MAX THEN
    *value = (field->value == 1)
    result = E_OK
END IF
RETURN result
```
- 예상 복잡도: 6 (조건 5개 + 1). 추적: SWR-022.

#### `Std_ReturnType FieldCheck_Code(const RawField_t *field, uint8_t max_code, uint8_t *code)`
- 알고리즘: Bool과 같고 상한이 `max_code`, 출력은 `(uint8_t)field->value`.
- 예상 복잡도: 6. 추적: SWR-022(gear, crash_status), SWR-023(side, action, source).

#### `Std_ReturnType FieldCheck_Speed(const RawField_t *field, uint16_t *speed_x10)`
- 알고리즘: 상한 `FIELD_SPEED_MAX_MKPH`. 유효하면 `*speed_x10 = (uint16_t)(field->value / FIELD_SPEED_MKPH_PER_X10)` (0 이상의 정수 나눗셈 = 버림). 경계: 2960 → 29, 300000 → 3000, 300001 무효, -1 무효.
- 예상 복잡도: 6. 추적: SWR-022, DEC-021.

#### `Std_ReturnType FieldCheck_Time(const RawTime_t *field, uint32_t *time_ms)`
- 알고리즘: 상한 `FIELD_TIME_MAX_US`. 유효하면 `*time_ms = (uint32_t)(field->value_us / FIELD_TIME_US_PER_MS)`. 경계: 999 µs → 0 ms, 4,294,967,295,000 → 4,294,967,295, 그 +1 무효, -1 무효.
- 예상 복잡도: 6. 추적: SWR-032.

## 3. 모듈 상세: MOD-Freshness

### 3.1 데이터 설계

| 이름 | 종류 | 타입 | 범위 / 초기값 | 설명 | 추적 |
|------|------|------|---------------|------|------|
| FRESHNESS_LIMIT_MS | 상수 | unsigned | 200 | 시작 창과 stale 한계(포함) | SWR-013, SRS 3.3 |
| s_start_ms | 상태 | uint32_t | 0 / Init에서 now_ms | 시작 시각 | SWR-026 |
| s_has_valid | 상태 | bool | false | 유효 스냅샷을 한 번이라도 받았는지 | SRS 3.6 NONE |
| s_last_valid_ms | 상태 | uint32_t | 0 | 마지막 유효 스냅샷 시각 | SWR-013, SWR-032 |

### 3.2 인터페이스 (`freshness.h`)

| 함수 | 매개변수 | 리턴값과 의미 | 사전 조건 | 사후 조건 | 오류 처리 |
|------|----------|---------------|-----------|-----------|-----------|
| Freshness_Init | in now_ms | E_OK | – | s_has_valid=false, s_start_ms=now_ms, s_last_valid_ms=0 | – |
| Freshness_IsTimeAcceptable | in time_ms, now_ms; out bool* | E_OK / E_NOT_OK NULL | – | 상태 미변경(조회) | NULL이면 E_NOT_OK |
| Freshness_Accept | in time_ms | E_OK | IsTimeAcceptable이 TRUE | s_has_valid=true, s_last_valid_ms=time_ms | – |
| Freshness_Classify | in now_ms, snapshot_invalid; out validity, init_window | E_OK / E_NOT_OK NULL | now_ms ≥ s_start_ms | 상태 미변경(조회) | NULL이면 출력 미변경 |

### 3.3 함수 설계

#### `Freshness_IsTimeAcceptable`
```
result = E_NOT_OK
IF acceptable != NULL THEN
    *acceptable = (time_ms <= now_ms) AND ((NOT s_has_valid) OR (time_ms >= s_last_valid_ms))   // SWR-032
    result = E_OK
END IF
RETURN result
```
- 경계: 마지막 1,000 ms에서 999 거부, 1,000 허용. now 2,000에서 2,001 거부, 2,000 허용. 예상 복잡도 5. 추적 SWR-032.

#### `Freshness_Classify`
결정 테이블(위에서부터 처음 성립, SRS 3.6):

| 조건 | validity |
|------|----------|
| NOT s_has_valid | NONE |
| now_ms − s_last_valid_ms > 200 | STALE |
| snapshot_invalid | INVALID |
| 그 밖 | VALID |

`init_window = (NOT s_has_valid) AND (now_ms − s_start_ms <= 200)`. 뺄셈은 `uint32_t`이며 사전 조건(now_ms가 시작·마지막 유효 시각 이상)으로 음수가 되지 않는다. 경계: 마지막 유효 t에서 now = t+200은 VALID, t+201부터 STALE(20 ms 주기에서는 t+220). 예상 복잡도 6. 추적 SWR-013, SWR-022, SWR-026, SWR-033.

`Freshness_Init`, `Freshness_Accept`: 대입만 하고 E_OK. 복잡도 1.

## 4. 모듈 상세: MOD-InputValidator

### 4.1 데이터 설계

| 이름 | 종류 | 타입 | 범위 / 초기값 | 설명 | 추적 |
|------|------|------|---------------|------|------|
| s_last | 상태 | ValidInput_t | 전부 0/false | 마지막 유효 스냅샷의 변환 값 | SWR-013, SWR-024 |
| IV_GEAR_MAX, IV_CRASH_MAX | 상수 | uint8_t | 3, 2 | 코드 최댓값 | SWR-022 |
| IV_SIDE_MAX, IV_ACTION_MAX, IV_SOURCE_MAX | 상수 | uint8_t | 2, 1, 3 | 명령 코드 최댓값 | SWR-023 |
| IV_SIDE_ALL | 상수 | uint8_t | 2 | side=all | SWR-001 |

### 4.2 인터페이스
`input_validator_if.h`(SWA 3장 IF-InputValidator)와 같다.

### 4.3 함수 설계

#### `Std_ReturnType InputValidator_Init(uint32_t now_ms)`
- `s_last`를 0으로, `Freshness_Init(now_ms)`. 리턴은 Freshness_Init의 결과. 복잡도 1. 추적 SWR-026.

#### `Std_ReturnType InputValidator_CheckSnapshot(uint32_t now_ms, const RawSnapshot_t *raw, ValidInput_t *out)`
```
result = E_NOT_OK
IF out != NULL THEN
    snapshot_invalid = false
    IF raw != NULL THEN
        IV_CheckRaw(now_ms, raw, &cand, &all_valid)      // 모든 필드 + 시각
        IF all_valid THEN  s_last = cand ; Freshness_Accept(cand.timestamp_ms)
        ELSE snapshot_invalid = true
    END IF
    Freshness_Classify(now_ms, snapshot_invalid, &validity, &init_window)
    *out = s_last ; out->validity = validity ; out->init_window = init_window
    IV_SelectSafetyFields(raw, &cand, out)               // DEC-019
    result = E_OK
END IF
RETURN result
```
- 스냅샷 전체가 유효할 때만(모든 필드와 시각) 마지막 유효 값과 시각을 바꾼다. 무효 스냅샷은 출력에 쓰이지 않는다(직전 확정 출력 유지는 Arbiter 순위 4).
- 예상 복잡도 4. 추적 SWR-013, SWR-022, SWR-024, SWR-032.

#### `static Std_ReturnType IV_CheckRaw(uint32_t now_ms, const RawSnapshot_t *raw, ValidInput_t *cand, bool *all_valid)`
- 차속(FieldCheck_Speed), gear(FieldCheck_Code 3), crash(FieldCheck_Code 2), 불리언 9개(표 `{원시 필드, 출력 bool*}`를 반복, sensor_fault 포함), 시각(FieldCheck_Time과 Freshness_IsTimeAcceptable)을 검사한다. 각 결과가 E_OK가 아니면 무효 개수를 하나 늘리고, `*all_valid = (무효 개수 == 0)`. `cand->crash_valid`, `cand->sensor_fault.valid`에는 각 필드의 자체 유효성을 적는다.
- 반복과 개수 세기로 필드 수와 무관하게 복잡도를 낮춘다(예상 6). 길이가 50줄을 넘을 것 같으면 불리언 표 검사를 `IV_CheckBools`로 나눈다.
- 추적 SWR-022, SWR-032.

#### `static Std_ReturnType IV_SelectSafetyFields(const RawSnapshot_t *raw, const ValidInput_t *cand, ValidInput_t *out)`
- 이번 주기 스냅샷이 있으면 crash, sensor_fault를 **이번 스냅샷의 필드 유효성과 값**으로 쓴다(다른 필드가 무효여도 평가, DEC-019).
- 스냅샷이 없으면: validity가 VALID이면 마지막 유효 스냅샷 값(s_last 복사 그대로), 아니면 두 필드 모두 무효로 한다(오래된 값으로 충돌·고장을 판단하지 않음).
- 예상 복잡도 3. 추적 SWR-007, SWR-021(스프린트 2에서 사용), DEC-019.

#### `Std_ReturnType InputValidator_CheckCommand(const RawCommand_t *raw, ValidCommand_t *out)`
```
result = E_NOT_OK
IF out != NULL THEN
    *out = {present=false, valid=false, door={false,false}, action=LOCK}
    IF raw != NULL THEN
        out->present = true
        IF FieldCheck_Code(side,2)==E_OK AND FieldCheck_Code(action,1)==E_OK AND FieldCheck_Code(source,3)==E_OK THEN
            out->valid = true
            out->door[LEFT]  = (side != RIGHT)   // left 또는 all
            out->door[RIGHT] = (side != LEFT)    // right 또는 all
            out->action = action
        END IF
    END IF
    result = E_OK
END IF
RETURN result
```
- `source`는 검증만 하고 결과에 영향을 주지 않는다(네 경로 동일 처리, SWR-001). 예상 복잡도 6. 추적 SWR-023, SWR-034.

## 5. 모듈 간 동작
`diagrams/seq_check_snapshot.puml`: CheckSnapshot → FieldCheck_* (필드별) → Freshness_IsTimeAcceptable → (유효하면) Freshness_Accept → Freshness_Classify.

## 6. 설계 점검

| 함수 | 예상 복잡도 | 예상 길이 | 매개변수 수 | 단일 책임 | 비고 |
|------|-------------|-----------|-------------|-----------|------|
| FieldCheck_Bool/Code/Speed/Time | 6 | < 15 | 2~3 | 예 | |
| Freshness_Init/Accept | 1 | < 8 | 1 | 예 | |
| Freshness_IsTimeAcceptable | 5 | < 12 | 3 | 예 | 조회 |
| Freshness_Classify | 6 | < 30 | 4 | 예 | 조회 |
| InputValidator_Init | 1 | < 8 | 1 | 예 | |
| InputValidator_CheckSnapshot | 4 | < 30 | 3 | 예 | |
| IV_CheckRaw | 6 | < 50 | 4 | 예 | 초과 시 분리 |
| IV_SelectSafetyFields | 3 | < 20 | 3 | 예 | |
| InputValidator_CheckCommand | 6 | < 30 | 2 | 예 | |

모든 함수는 단일 리턴, 매개변수 5개 이하, 중첩 4 이하, 동적 메모리 없음.

## 7. 추적성

| 아키텍처 IF 오퍼레이션 | 모듈 | 함수 | SWR |
|------------------------|------|------|-----|
| InputValidator_Init | MOD-InputValidator, MOD-Freshness | InputValidator_Init, Freshness_Init | SWR-026 |
| InputValidator_CheckSnapshot | MOD-InputValidator, MOD-FieldCheck, MOD-Freshness | InputValidator_CheckSnapshot, IV_CheckRaw, IV_SelectSafetyFields, FieldCheck_*, Freshness_IsTimeAcceptable, Freshness_Accept, Freshness_Classify | SWR-013, SWR-022, SWR-024, SWR-032, SWR-033(INIT 창) |
| InputValidator_CheckCommand | MOD-InputValidator, MOD-FieldCheck | InputValidator_CheckCommand, FieldCheck_Code | SWR-023, SWR-034 |
