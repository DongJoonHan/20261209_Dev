# 통합 테스트 결과 (ITR)

| 항목 | 내용 |
|------|------|
| 문서 ID | ITR-ECL |
| 버전 | 0.1 |
| 입력 | SWA-ECL 0.1 (3장 인터페이스, 4장 동적 동작, 5.3 타이밍), SWD 0.1 |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

## 1. 결과 요약

| 단계 | 테스트 | 성공률 |
|------|--------|--------|
| 1 COMP-InputValidator | IT-001~005 (5) | 100% |
| 2 + COMP-Arbiter | IT-006~010 (5) | 100% |
| 3 + COMP-ChildLock | IT-011~015 (5) | 100% |

| 지표 | 결과 | 목표 (CLAUDE.md 2.1) | 판정 |
|------|------|----------------------|------|
| 성공률 | 100% (15/15) | 100% | 달성 |
| 함수 커버리지 | 100% (30/30) | 100% | 달성 |
| Line / Branch / MC/DC | 98.6% / 79.8% / 39.2% | 참고 | – |

- 실행: `docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py integration` (2026-12-11), 종료 코드 0
- 리포트: `build/integration/report/summary.md`

## 2. 미달 처리
없음. 남은 Line/Branch는 NULL 인자 방어 경로 등 단위 테스트에서 MC/DC 100%로 검증한 내부 경로다(통합 목표 아님).

## 3. 남은 Fake
없음. 모든 단계가 실제 컴포넌트만 쓴다.

## 4. 발견 결함
없음.
