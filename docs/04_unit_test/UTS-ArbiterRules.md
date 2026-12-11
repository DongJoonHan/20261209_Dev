# 단위 테스트 명세: MOD-ArbiterRules

| 항목 | 내용 |
|------|------|
| 문서 ID | UTS-ArbiterRules |
| 버전 | 0.1 |
| 테스트 베이시스 | SWD-Arbiter 2장 (규칙 표, 결정 테이블) |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

테스트 코드: `test/unit/test_arbiter_rules.cpp`

## 1. 동치 클래스·경계값 도출표

| 함수 | 입력 | 동치 클래스 (유효 / 무효) | 경계값 | 케이스 (UT-ArbiterRules-) |
|------|------|---------------------------|--------|------|
| ArbiterRules_DecideDoor | 규칙 12 (조건 없음) | 해당 | – | 001 |
| ArbiterRules_DecideDoor | 규칙 4: validity | INVALID / STALE / NONE+창 / NONE 창 후 | – | 002, 003, 004, 005 |
| ArbiterRules_DecideDoor | 규칙 7: ignition | off / on | – | 006 |
| ArbiterRules_DecideDoor | 규칙 10: speed_x10 | <30 / ≥30 | 29, 30, 3000 | 007, 008 |
| ArbiterRules_DecideDoor | 규칙 11: 명령 | lock / unlock / 도어 미지정 / 무효 / 없음 | – | 009, 010 |
| ArbiterRules_DecideDoor | 인접 순위 쌍 | 4>7·10·11, 7>10·11, 10>11 | – | 002, 006, 008 |
| ArbiterRules_DecideDoor | 인자 | 유효 / ctx·input·command·out NULL, door = DOOR_COUNT | door 1, 2 | 011 |

무효 클래스는 케이스(또는 매개변수 케이스) 하나에 하나씩 넣었다. 기대값은 SWD와 SRS에서 손으로 도출했다.

## 2. 케이스 목록

| ID | 목적 | 기법 | 추적 |
|----|------|------|------|
| UT-ArbiterRules-001 | with no condition the door is held with NO_CHANGE (priority 12). | Decision table SRS 4.1 rule 12 | SWR-030, MOD-ArbiterRules |
| UT-ArbiterRules-002 | invalid input holds the door with INPUT_INVALID, above ignition off, speed and command. | Decision table rule 4 vs 7, 10, 11 (priority) | SWR-022, SWR-025, MOD-ArbiterRules |
| UT-ArbiterRules-003 | stale input holds the door with INPUT_STALE. | Decision table rule 4 (stale class) | SWR-013, MOD-ArbiterRules |
| UT-ArbiterRules-004 | in the start window the door is held with INIT. | Decision table rule 4 (start window class) | SWR-026, MOD-ArbiterRules |
| UT-ArbiterRules-005 | no valid snapshot after the start window is reported as INPUT_STALE (D-ARB-01). | Decision table rule 4 (no snapshot after window), design decision D-ARB-01 | SWR-026, SWR-033, MOD-ArbiterRules |
| UT-ArbiterRules-006 | ignition off releases the door, above auto-lock speed and driver lock. | Decision table rule 7 vs 10, 11 (priority) | SWR-020, SWR-025, MOD-ArbiterRules |
| UT-ArbiterRules-007 | the auto-lock threshold is 3.0 km/h inclusive. | Boundary value analysis (threshold - 1, threshold, max) | SWR-003, MOD-ArbiterRules |
| UT-ArbiterRules-008 | auto-lock speed overrides a driver release on the door. | Decision table rule 10 vs 11 (priority) | SWR-003, SWR-004, MOD-ArbiterRules |
| UT-ArbiterRules-009 | a valid driver command sets the addressed door (lock -> LOCK, unlock -> RELEASE). | Decision table rule 11, EC per action | SWR-001, SWR-002, MOD-ArbiterRules |
| UT-ArbiterRules-010 | a command that does not address the door, is invalid, or is absent does not decide it. | MC/DC of "present AND valid AND door": each condition FALSE with the others TRUE (pair: UT-ArbiterRules-009) | SWR-001, SWR-023, SWR-034, MOD-ArbiterRules |
| UT-ArbiterRules-011 | NULL arguments and an out-of-range door are rejected without writing the output. | EC NULL pointer per pointer, boundary door = DOOR_COUNT (max + 1); MC/DC of the guard | SWR-025, MOD-ArbiterRules |
