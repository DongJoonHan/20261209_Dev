# SW 검증 결과 보고서 (SVR) — SPRINT-01

| 항목 | 내용 |
|------|------|
| 문서 ID | SVR-ECL-SPRINT-01 |
| 버전 | 0.1 |
| 테스트 베이시스 | SRS-ECL 0.2 |
| 범위 | `scope_SPRINT-01.txt` (SWR 15개 + NFR-Q-002, NFR-Q-006) — DEC-025(제안) |
| 테스트 명세 | `ECL_SWE6_SPRINT-01.xlsx` (생성: `make_swe6_spec.py` → `swe6_spec_SPRINT-01.json` → swe6 스킬 `build_testcase_xlsx.py`) |
| 테스트 코드 | `test/system/test_system_sprint01.cpp` (TC ID = `@test` ID) |
| 작성 | Claude Opus 5.5 (claude-opus-5-5), 2026-12-11 |

## 1. 결과

| 지표 | 결과 | 목표 (CLAUDE.md 2.1) | 판정 |
|------|------|----------------------|------|
| 성공률 | 100% (44/44) | 100% | 달성 |
| 요구사항 커버리지 (스프린트 범위) | 100% (17/17) | 100% | 달성 |
| 요구사항 커버리지 (SRS 전체, 참고) | 29.8% (17/57) | SPRINT-03에서 100% | – |

- 실행: `docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py system --scope docs/06_sw_verification/scope_SPRINT-01.txt` (2026-12-11), 종료 코드 0
- 설계: 기능 TC 42건(긍정·부정 모두 있음), 비기능 TC 2건(성능 측정 1, 스트레스 1), 엣지 6건, 페어와이즈 미사용(명령 조합 24개를 전수 실행)

## 2. 측정값
| TC | 측정 | 결과 | 기준 |
|----|------|------|------|
| ST-043 | stale → DEGRADED 최대 지연 (위상 20가지) | 20 ms | ≤ 100 ms (요구), ≤ 20 ms (설계 목표) |
| ST-044 | 이상 입력 10,000 주기 동안 출력 변경 | 0회 | 0회 |

## 3. 부분 검증 (나머지는 다음 스프린트)
| 요구사항 | SPRINT-01에서 검증한 부분 | 남은 부분 |
|----------|---------------------------|-----------|
| SWR-004 | REJECTED | PARTIAL (ISOFIX 등 도어별 조건, SPRINT-02) |
| SWR-025 | 순위 4, 7, 10, 11, 12 인접 쌍 | 순위 1~3, 5, 6, 8, 9 (SPRINT-02) |
| SWR-026 | 첫 평가 주기의 시작 상태 | 초기화 직후 상태 조회 API (SPRINT-03) |
| SWR-033 | INIT, DEGRADED, OFF, NORMAL | FAULT, OVERRIDE (SPRINT-02) |
| NFR-Q-006 | stale, 무효, 시각 오류 | sensor fault, PENDING (SPRINT-02) |

## 4. 발견 결함
없음.
