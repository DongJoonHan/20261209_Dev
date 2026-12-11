# 단위 테스트 명세: MOD-Arbiter

| 항목 | 내용 |
|------|------|
| 문서 ID | UTS-Arbiter |
| 버전 | 0.1 |
| 테스트 베이시스 | SWD-Arbiter 3장 (MOD-ArbiterRules는 Google Mock fake: 스프린트 1 규칙으로 만들 수 없는 도어 조합(ISOFIX 등)을 주기 위해) |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

테스트 코드: `test/unit/test_arbiter.cpp`

## 1. 동치 클래스·경계값 도출표

| 함수 | 입력 | 동치 클래스 (유효 / 무효) | 경계값 | 케이스 (UT-Arbiter-) |
|------|------|---------------------------|--------|------|
| Arbiter_Evaluate | 도어 action | HOLD / LOCK / RELEASE | – | 001, 002, 003 |
| Arbiter_Evaluate | 이유코드 최솟값 | 왼쪽 우선 / 오른쪽 우선 | – | 003, 004 |
| Arbiter_Evaluate | command_result | NONE / INVALID / REJECTED / APPLIED(두 도어, 한 도어) / PARTIAL | applied 0, 1, 2 | 001, 005~009 |
| Arbiter_Evaluate | state (SRS 3.3) | INIT / FAULT / DEGRADED / OFF / NORMAL, 인접 쌍 | – | 010 |
| Arbiter_Evaluate | 인자 | 유효 / input·command·decision NULL | – | 011 |
| Arbiter_Init | 상태 전이 | LOCK → 재시작 → RELEASE | – | 012 |

무효 클래스는 케이스(또는 매개변수 케이스) 하나에 하나씩 넣었다. 기대값은 SWD와 SRS에서 손으로 도출했다.

## 2. 케이스 목록

| ID | 목적 | 기법 | 추적 |
|----|------|------|------|
| UT-Arbiter-001 | after Init, HOLD on both doors keeps RELEASE with NO_CHANGE, NORMAL, NONE. | State "start" (SWR-026), decision HOLD (SWR-030) | SWR-026, SWR-030, MOD-Arbiter |
| UT-Arbiter-002 | LOCK is applied and then held over the next cycle (previous output kept). | State transition RELEASE -> LOCK -> held; action classes LOCK and HOLD | SWR-003, SWR-030, MOD-Arbiter |
| UT-Arbiter-003 | RELEASE on one door changes only that door; the reason is the higher-priority one. | Action class RELEASE; reason minimum where the second door wins (MC/DC "reason <" TRUE on RIGHT) | SWR-020, SWR-025, MOD-Arbiter |
| UT-Arbiter-004 | the reason is the left door's when it has the higher priority. | Reason minimum where the first door wins (MC/DC "reason <" FALSE on RIGHT) | SWR-025, MOD-Arbiter |
| UT-Arbiter-005 | a valid command applied to every addressed door gives APPLIED. | Decision table command result (applied == addressed) | SWR-001, MOD-Arbiter |
| UT-Arbiter-006 | a one-door command applied to its door gives APPLIED; the other door's decision is not counted. | Decision table command result (one addressed door); unaddressed door branch | SWR-002, MOD-Arbiter |
| UT-Arbiter-007 | a valid command applied to no door gives REJECTED. | Decision table command result (applied == 0) | SWR-004, MOD-Arbiter |
| UT-Arbiter-008 | side=all applied to one door only gives PARTIAL with the higher-priority reason. | Decision table command result (0 < applied < addressed) | SWR-004, MOD-Arbiter |
| UT-Arbiter-009 | an invalid command gives INVALID regardless of the door decisions. | Decision table command result (present, not valid) | SWR-023, MOD-Arbiter |
| UT-Arbiter-010 | state follows SRS 3.3 order: INIT before FAULT before DEGRADED before OFF before NORMAL. | Decision table SRS 3.3 adjacent pairs; MC/DC of "sensor_fault.valid AND value" | SWR-013, SWR-022, SWR-033, MOD-Arbiter |
| UT-Arbiter-011 | NULL arguments are rejected and the previous outputs are not changed. | EC NULL pointer per argument; MC/DC of the guard | SWR-025, MOD-Arbiter |
| UT-Arbiter-012 | Init resets previous outputs to RELEASE. | State transition (restart, SWR-026) | SWR-026, MOD-Arbiter |
