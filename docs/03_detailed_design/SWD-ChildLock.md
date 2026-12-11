# SW 상세 설계서: COMP-ChildLock

| 항목 | 내용 |
|------|------|
| 문서 ID | SWD-ChildLock |
| 버전 | 0.1 |
| 입력 | SWA-ECL 0.1 |
| 스프린트 | SPRINT-01: `ChildLock_Init`, `ChildLock_Step`. 상태·이력 조회(`GetStatus`, `GetHistory*`, `GetPriorityReason`)와 DecisionLog 기록은 SPRINT-03 (FR-004, NFR-002) |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |
| 상태 | 검토 완료 (리뷰어 리뷰는 DEC-024에 따라 생략, 자체 점검 완료) |

## 1. 모듈 구조

| 모듈 ID | 파일 | 책임 (한 문장) | 안전 등급 | 인터페이스 필요 (기준 번호) | 헤더 | 추적 (SWR / IF) |
|---------|------|----------------|-----------|-----------------------------|------|-----------------|
| MOD-ChildLock | src/childlock/childlock.c | 평가 주기 한 번의 컴포넌트 호출 순서를 조율한다 | ASIL B | 예 (1, 3, 4) | childlock_if.h | SWR-016, SWR-025, SWR-026, SWR-034 / IF-ChildLock |

## 2. 모듈 상세: MOD-ChildLock

### 2.1 데이터 설계
상태 없음(스프린트 1). 스프린트 3에서 마지막 결정 `s_last`(Decision_t)를 추가한다.

### 2.2 인터페이스
`childlock_if.h`(SWA 3장 IF-ChildLock)와 같다.

### 2.3 함수 설계

#### `Std_ReturnType ChildLock_Init(uint32_t now_ms)`
```
r1 = InputValidator_Init(now_ms) ; r2 = Arbiter_Init()
RETURN (r1 == E_OK AND r2 == E_OK) ? E_OK : E_NOT_OK
```
- 예상 복잡도 3. 추적 SWR-026.

#### `Std_ReturnType ChildLock_Step(uint32_t now_ms, const RawSnapshot_t *snapshot, const RawCommand_t *command, Decision_t *decision)`
```
result = E_NOT_OK
IF decision != NULL THEN
    IF InputValidator_CheckSnapshot(now_ms, snapshot, &input) == E_OK
       AND InputValidator_CheckCommand(command, &cmd) == E_OK
       AND Arbiter_Evaluate(&input, &cmd, decision) == E_OK THEN
        decision->eval_time_ms = now_ms
        result = E_OK
    END IF
END IF
RETURN result
```
- 입력과 시각은 인자로만 받는다(결정론, SWR-016). 예상 복잡도 5. 추적 SWR-016, SWR-025, SWR-034.

## 3. 설계 점검

| 함수 | 예상 복잡도 | 예상 길이 | 매개변수 수 | 단일 책임 | 비고 |
|------|-------------|-----------|-------------|-----------|------|
| ChildLock_Init | 3 | < 15 | 1 | 예 | |
| ChildLock_Step | 5 | < 25 | 4 | 예 | |

## 4. 추적성

| 아키텍처 IF 오퍼레이션 | 모듈 | 함수 | SWR |
|------------------------|------|------|-----|
| ChildLock_Init | MOD-ChildLock | ChildLock_Init | SWR-026 |
| ChildLock_Step | MOD-ChildLock | ChildLock_Step | SWR-016, SWR-025, SWR-034 |
| ChildLock_GetStatus, GetHistoryCount, GetHistoryEntry, GetPriorityReason | (SPRINT-03) | – | SWR-010, SWR-011, SWR-014, SWR-015, SWR-028 |
