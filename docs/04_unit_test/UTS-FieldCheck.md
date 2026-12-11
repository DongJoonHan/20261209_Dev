# 단위 테스트 명세: MOD-FieldCheck

| 항목 | 내용 |
|------|------|
| 문서 ID | UTS-FieldCheck |
| 버전 | 0.1 |
| 테스트 베이시스 | SWD-InputValidator 2장 |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

테스트 코드: `test/unit/test_field_check.cpp`

## 1. 동치 클래스·경계값 도출표

| 함수 | 입력 | 동치 클래스 (유효 / 무효) | 경계값 | 케이스 (UT-FieldCheck-) |
|------|------|---------------------------|--------|------|
| FieldCheck_Bool | field | EC1 0, EC2 1 (유효) / EC3 ≥2, EC4 <0, EC5 MISSING, EC6 BAD_FORMAT, EC7 NULL | -1, 0, 1, 2 | 001~005, 006 |
| FieldCheck_Bool | value | 유효 포인터 / NULL | – | 006 |
| FieldCheck_Code | field, max_code | 0..max 유효 / max+1, -1, MISSING | -1, 0, max, max+1 (max=3) | 007, 008 |
| FieldCheck_Code | code | 유효 / NULL | – | 008 |
| FieldCheck_Speed | field (0.001 km/h) | 0..300000 유효 / >300000, <0, BAD_FORMAT | -40, -1, 0, 2960, 2999, 3000, 300000, 300001, 300040 | 009, 010, 011 |
| FieldCheck_Speed | speed_x10 | 유효 / NULL | – | 011 |
| FieldCheck_Time | field (µs) | 0..4,294,967,295,000 유효 / 초과, 음수, MISSING, NULL | -1000, 0, 999, 1000, max, max+1 | 012, 013, 014 |
| FieldCheck_Time | time_ms | 유효 / NULL | – | 014 |

무효 클래스는 케이스(또는 매개변수 케이스) 하나에 하나씩 넣었다. 기대값은 SWD와 SRS에서 손으로 도출했다.

## 2. 케이스 목록

| ID | 목적 | 기법 | 추적 |
|----|------|------|------|
| UT-FieldCheck-001 | boolean codes 0 and 1 are valid and map to FALSE and TRUE. | Equivalence partitioning (EC1 valid 0, EC2 valid 1), boundary 0 and max | SWR-022, MOD-FieldCheck |
| UT-FieldCheck-002 | a boolean code above 1 is invalid and the output is not written. | Boundary value (max + 1), EC3 invalid above range | SWR-022, MOD-FieldCheck |
| UT-FieldCheck-003 | a negative boolean code is invalid. | Boundary value (min - 1), EC4 invalid below range | SWR-022, MOD-FieldCheck |
| UT-FieldCheck-004 | a missing boolean field is invalid. | EC5 missing field | SWR-022, MOD-FieldCheck |
| UT-FieldCheck-005 | a boolean field of the wrong type is invalid. | EC6 bad format | SWR-022, MOD-FieldCheck |
| UT-FieldCheck-006 | NULL field or NULL output is rejected. | EC7 NULL pointer (each pointer separately) | SWR-022, MOD-FieldCheck |
| UT-FieldCheck-007 | codes 0 and max_code are valid; max_code + 1 and -1 are not. | Boundary value analysis (min, max, max + 1, min - 1) | SWR-022, SWR-023, MOD-FieldCheck |
| UT-FieldCheck-008 | missing code field and NULL output are rejected. | EC missing field, EC NULL output | SWR-023, MOD-FieldCheck |
| UT-FieldCheck-009 | speed is floored to 0.1 km/h inside 0.0..300.0 km/h. | Boundary value (min, max, 3.0 km/h threshold - 0.001, threshold), floor conversion (DEC-021) | SWR-003, SWR-022, MOD-FieldCheck |
| UT-FieldCheck-010 | speed above 300.0 km/h or below 0 is invalid, before conversion. | Boundary value (max + 1, min - 1), SRS SWR-022 examples | SWR-022, DEC-021, MOD-FieldCheck |
| UT-FieldCheck-011 | non-numeric speed and NULL output are rejected. | EC bad format, EC NULL output | SWR-022, MOD-FieldCheck |
| UT-FieldCheck-012 | time is floored to ms inside 0..4,294,967.295 s. | Boundary value (min, sub-ms floor, max) | SWR-032, DEC-021, MOD-FieldCheck |
| UT-FieldCheck-013 | time above the maximum or negative is invalid. | Boundary value (max + 1), EC negative (SWR-032 example -0.001 s) | SWR-032, MOD-FieldCheck |
| UT-FieldCheck-014 | missing time, NULL field and NULL output are rejected. | EC missing (SWR-032 example), EC NULL pointers (MC/DC: each pointer condition) | SWR-032, MOD-FieldCheck |
