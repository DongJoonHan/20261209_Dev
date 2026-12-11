# 단위 테스트 결과: MOD-InputValidator

| 항목 | 내용 |
|------|------|
| 문서 ID | UTR-InputValidator |
| 버전 | 0.1 |
| 테스트 베이시스 | UTS-InputValidator 0.1 |
| 스프린트 | SPRINT-01 |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

## 1. 결과 요약

| 항목 | 결과 | 목표 (CLAUDE.md 2.1) | 판정 |
|------|------|----------------------|------|
| 테스트 케이스 | 14개 (`TEST`/`TEST_F`/`TEST_P` 기준, 매개변수 케이스 17개 포함 실행 수는 더 많음) | – | – |
| 성공률 | 100% | 100% | 달성 |
| MC/DC (`input_validator/input_validator.c`) | 100% (8/8 조건) | 100% | 달성 |
| Line / Branch / Function | 100% / 100% / 100% | 참고 | – |

- 실행: `docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py unit` (2026-12-11), 전체 82 실행 중 실패 0, 종료 코드 0
- 리포트: `build/unit/report/summary.md`, `coverage_summary.txt`, `coverage_gaps.txt` (미달 0)

## 2. MC/DC 미달 처리
없음. 첫 실행에서 100%를 달성했으므로 CBMC 입력 생성은 쓰지 않았다.

## 3. 도구 버전 (`docker/run.ps1 versions`)
Clang/LLVM 23.1.8, CMake 3.28.3, Ninja 1.11.1, GoogleTest 1.14.0, Cppcheck 2.13.0, Lizard 1.26.1, CLOC 1.98, CBMC 5.95.1
