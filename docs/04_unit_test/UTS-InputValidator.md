# 단위 테스트 명세: MOD-InputValidator

| 항목 | 내용 |
|------|------|
| 문서 ID | UTS-InputValidator |
| 버전 | 0.1 |
| 테스트 베이시스 | SWD-InputValidator 4장 (MOD-FieldCheck, MOD-Freshness는 계측하지 않고 실제 모듈로 링크) |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

테스트 코드: `test/unit/test_input_validator.cpp`

## 1. 동치 클래스·경계값 도출표

| 함수 | 입력 | 동치 클래스 (유효 / 무효) | 경계값 | 케이스 (UT-InputValidator-) |
|------|------|---------------------------|--------|------|
| InputValidator_CheckSnapshot | raw (필드별) | 전 필드 유효 / 필드마다 무효 클래스 1개씩(차속 상한·음수·형식, gear 미정·누락, 접근위험 L·R, 화재, 과온, 성인, ISOFIX L·R, ignition, 시각 누락·음수·과거·미래) | 차속 300.04, -0.04; 시각 19 (last−1), 41 (now+1) | 001, 002 (17개 매개변수 케이스) |
| InputValidator_CheckSnapshot | crash_status, sensor_fault | 유효 / 무효 (DEC-019 자체 유효성) | crash 3 | 003, 004 |
| InputValidator_CheckSnapshot | raw = NULL | 신선 / stale / 유효 스냅샷 없음 | now−last = 200, 201; 창 200, 201 | 005, 006, 007 |
| InputValidator_CheckSnapshot | 상태 전이 | INVALID → VALID, 재시작 | – | 008, 010 |
| InputValidator_CheckSnapshot | out | 유효 / NULL | – | 009 |
| InputValidator_CheckCommand | raw | NULL / side 0..2 × action 0..1 × source 0..3 / side 3, action 2, source 4, side 누락 | 각 코드 max, max+1 | 011, 012, 013 |
| InputValidator_CheckCommand | out | 유효 / NULL | – | 014 |

무효 클래스는 케이스(또는 매개변수 케이스) 하나에 하나씩 넣었다. 기대값은 SWD와 SRS에서 손으로 도출했다.

## 2. 케이스 목록

| ID | 목적 | 기법 | 추적 |
|----|------|------|------|
| UT-InputValidator-001 | a fully valid snapshot is converted field by field and reported VALID. | Equivalence partitioning (all fields valid, non-default values) | SWR-022, SWR-024, MOD-InputValidator |
| UT-InputValidator-002 | one invalid data field or time makes the snapshot INVALID; last valid values and time are kept. | Equivalence partitioning: one invalid class per case (missing, bad format, out of range per field) | SWR-022, SWR-032, MOD-InputValidator |
| UT-InputValidator-003 | an unknown crash_status makes the snapshot INVALID and crash unusable; sensor_fault stays usable. | EC invalid crash_status; field-level validity (DEC-019); MC/DC all_valid "crash_valid" condition | SWR-022, DEC-019, MOD-InputValidator |
| UT-InputValidator-004 | a missing sensor_fault makes the snapshot INVALID; a valid crash CONFIRMED stays usable. | EC missing sensor_fault; field-level validity (DEC-019); MC/DC all_valid "sensor_fault valid" condition | SWR-022, DEC-019, MOD-InputValidator |
| UT-InputValidator-005 | without a new snapshot, the last valid values (including crash and sensor_fault) are used while fresh. | State "fresh, no new snapshot"; boundary stale limit (220 - 20 = 200) | SWR-013, DEC-019, MOD-InputValidator |
| UT-InputValidator-006 | without a new snapshot after the stale limit, input is STALE and crash and sensor_fault are unusable. | Boundary stale limit + 1; decision table of IV_SelectSafetyFields (no snapshot, not VALID) | SWR-013, DEC-019, MOD-InputValidator |
| UT-InputValidator-007 | with no snapshot at all, validity is NONE and the start window ends after 200 ms. | Boundary value of the start window (SWR-026: DEGRADED after 220 ms without a snapshot) | SWR-026, SWR-033, MOD-InputValidator |
| UT-InputValidator-008 | a valid snapshot after an invalid one restores VALID in the same cycle. | State transition INVALID -> VALID (SWR-024) | SWR-024, MOD-InputValidator |
| UT-InputValidator-009 | a NULL output is rejected and the snapshot is not accepted. | EC NULL pointer | SWR-022, MOD-InputValidator |
| UT-InputValidator-010 | Init forgets the last valid snapshot. | State transition (restart) | SWR-026, MOD-InputValidator |
| UT-InputValidator-011 | no command gives present FALSE and no addressed door. | EC no command (SWR-034 command_result NONE) | SWR-034, MOD-InputValidator |
| UT-InputValidator-012 | side left, right and all address the right doors for every source and both actions. | Equivalence partitioning over all valid codes (SWR-001 12 combinations per action) | SWR-001, SWR-002, MOD-InputValidator |
| UT-InputValidator-013 | an unknown or missing command field makes the command invalid with no door addressed. | EC one invalid class per case (SWR-023 examples); MC/DC of the three field conditions | SWR-023, MOD-InputValidator |
| UT-InputValidator-014 | a NULL command output is rejected. | EC NULL pointer | SWR-023, MOD-InputValidator |
