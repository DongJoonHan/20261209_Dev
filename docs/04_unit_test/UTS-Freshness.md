# 단위 테스트 명세: MOD-Freshness

| 항목 | 내용 |
|------|------|
| 문서 ID | UTS-Freshness |
| 버전 | 0.1 |
| 테스트 베이시스 | SWD-InputValidator 3장 |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

테스트 코드: `test/unit/test_freshness.cpp`

## 1. 동치 클래스·경계값 도출표

| 함수 | 입력 | 동치 클래스 (유효 / 무효) | 경계값 | 케이스 (UT-Freshness-) |
|------|------|---------------------------|--------|------|
| Freshness_Classify | 상태 s_has_valid | 유효 스냅샷 없음 / 있음 | – | 001, 002, 003~005 |
| Freshness_Classify | now − 시작 (창) | ≤200 / >200 | 200, 201 | 001 |
| Freshness_Classify | now − 마지막 유효 | ≤200 VALID / >200 STALE | 200, 201 | 003, 004 |
| Freshness_Classify | snapshot_invalid | FALSE / TRUE (결정 테이블 NONE > STALE > INVALID > VALID) | – | 002, 004 |
| Freshness_Classify | validity, init_window | 유효 / 각각 NULL | – | 006 |
| Freshness_IsTimeAcceptable | time vs now | ≤now / >now | now, now+1 | 007, 008 |
| Freshness_IsTimeAcceptable | time vs 마지막 유효 | ≥last / <last, 유효 없음 | last−1, last | 007, 008 |
| Freshness_IsTimeAcceptable | acceptable | 유효 / NULL | – | 009 |
| Freshness_Init, Freshness_Accept | 상태 전이 | 유효 → 재시작 | – | 003, 005, 010 |

무효 클래스는 케이스(또는 매개변수 케이스) 하나에 하나씩 넣었다. 기대값은 SWD와 SRS에서 손으로 도출했다.

## 2. 케이스 목록

| ID | 목적 | 기법 | 추적 |
|----|------|------|------|
| UT-Freshness-001 | before any valid snapshot validity is NONE and the start window lasts 200 ms. | Boundary value (window limit 200 ms and + 1), state "no valid snapshot" | SWR-026, SWR-033, MOD-Freshness |
| UT-Freshness-002 | an invalid snapshot before any valid one still gives NONE (NONE has precedence). | Decision table SRS 3.6 (NONE before INVALID) | SWR-022, MOD-Freshness |
| UT-Freshness-003 | input is VALID up to 200 ms after the last valid snapshot and STALE after. | Boundary value (stale limit, limit + 1) | SWR-013, MOD-Freshness |
| UT-Freshness-004 | an invalid snapshot gives INVALID while fresh, and STALE has precedence over INVALID. | Decision table SRS 3.6 (rules STALE and INVALID) | SWR-013, SWR-022, MOD-Freshness |
| UT-Freshness-005 | after a valid snapshot the start window is closed even within 200 ms of start. | MC/DC: init_window condition "no valid snapshot" independent pair with UT-Freshness-001 | SWR-033, MOD-Freshness |
| UT-Freshness-006 | NULL outputs are rejected and the other output is not written. | EC NULL pointer (each pointer separately) | SWR-013, MOD-Freshness |
| UT-Freshness-007 | before any valid snapshot a time is acceptable unless it is later than now. | Boundary value (now + 1); MC/DC "time <= now" pair | SWR-032, MOD-Freshness |
| UT-Freshness-008 | after a valid snapshot at 1000 ms, an earlier time is refused, the same time and now are accepted. | Boundary value (last valid - 1, last valid, now, now + 1); MC/DC "time >= last" pair | SWR-032, MOD-Freshness |
| UT-Freshness-009 | NULL output of the time check is rejected. | EC NULL pointer | SWR-032, MOD-Freshness |
| UT-Freshness-010 | Init forgets an accepted snapshot (restart gives NONE and a new window). | State transition (valid -> restart) | SWR-026, MOD-Freshness |
