# 단위 테스트 명세: MOD-ChildLock

| 항목 | 내용 |
|------|------|
| 문서 ID | UTS-ChildLock |
| 버전 | 0.1 |
| 테스트 베이시스 | SWD-ChildLock 2장 (COMP-InputValidator, COMP-Arbiter는 Google Mock fake) |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

테스트 코드: `test/unit/test_childlock.cpp`

## 1. 동치 클래스·경계값 도출표

| 함수 | 입력 | 동치 클래스 (유효 / 무효) | 경계값 | 케이스 (UT-ChildLock-) |
|------|------|---------------------------|--------|------|
| ChildLock_Init | 하위 결과 | 둘 다 E_OK / 하나씩 E_NOT_OK | – | 001, 002 |
| ChildLock_Step | 데이터 흐름 | 정상 (호출 순서·인자·eval_time) | – | 003 |
| ChildLock_Step | decision | 유효 / NULL | – | 004 |
| ChildLock_Step | 하위 결과 | CheckSnapshot, CheckCommand, Evaluate 각각 E_NOT_OK | – | 005 |

무효 클래스는 케이스(또는 매개변수 케이스) 하나에 하나씩 넣었다. 기대값은 SWD와 SRS에서 손으로 도출했다.

## 2. 케이스 목록

| ID | 목적 | 기법 | 추적 |
|----|------|------|------|
| UT-ChildLock-001 | Init starts both components with the start time. | EC all components start | SWR-026, MOD-ChildLock |
| UT-ChildLock-002 | Init reports failure if either component fails to start. | MC/DC of "iv == E_OK AND ar == E_OK" (pairs with UT-ChildLock-001) | SWR-026, MOD-ChildLock |
| UT-ChildLock-003 | Step validates snapshot and command, passes the results to the arbiter, and stamps the time. | Interface data flow (call order and arguments) | SWR-016, SWR-025, SWR-034, MOD-ChildLock |
| UT-ChildLock-004 | Step with a NULL decision is rejected without calling any component. | EC NULL pointer; MC/DC "decision != NULL" | SWR-025, MOD-ChildLock |
| UT-ChildLock-005 | a failing component stops the cycle; later components are not called and no time is stamped. | MC/DC of the four-condition guard (each component result FALSE, pair UT-ChildLock-003) | SWR-025, MOD-ChildLock |
