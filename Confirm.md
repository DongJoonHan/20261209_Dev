# 스프린트 확인 증빙 (Confirm.md)

`CLAUDE.md` 1.4에 따라, 스프린트가 끝날 때마다 사용자 확인을 받고 그 증빙을 이 파일에 남깁니다.

- 사용자의 명시적인 답변 없이 기록을 추가하지 않습니다.
- "확인 내용"에는 사용자 답변을 **원문 그대로** 적습니다.
- 함수 주석의 `@par Review`를 `완료`로 바꾼 경우, 대상 함수와 검토자를 "사용자 코드 리뷰" 표에 함께 적습니다.
- 기존 기록은 고치지 않고, 정정이 필요하면 새 항목으로 추가합니다.

## 기록 형식

```markdown
## SPRINT-nn 확인
| 항목 | 내용 |
|------|------|
| 스프린트 | SPRINT-nn (범위: SWR-xxx ~ SWR-yyy) |
| 대상 커밋 / 브랜치 | <커밋 해시> / feature/sprint-nn-<주제> |
| 확인 요청 일시 | YYYY-MM-DD HH:MM |
| 확인 일시 | YYYY-MM-DD HH:MM |
| 확인자 | <사용자 이름> |
| 결정 | 승인 / 조건부 승인 / 반려 |
| 확인 내용 (사용자 답변 원문) | "<원문 그대로>" |
| 근거 자료 | 리뷰 기록, 테스트·커버리지 리포트 경로 |
| 후속 조치 | <조건부 승인·반려 시 조치 항목> |

### 결과 요약
| 항목 | 결과 |
|------|------|
| 설계 리뷰 (REV) | REV-nnn 승인, ... |
| TDD 테스트 | 성공률, 커버리지 (build/tdd/report/summary.md) |
| 단위 테스트 | 성공률, MC/DC (build/unit/report/summary.md) |
| 통합 테스트 | 성공률, 함수 커버리지 (build/integration/report/summary.md) |
| 시스템 테스트 | 성공률, 요구사항 커버리지 (build/system/report/summary.md) |
| 품질 게이트 | Cppcheck / Lizard / CLOC / 코딩 규칙 (build/quality/summary.md) |

### 사용자 코드 리뷰
| 함수 (파일) | 검토자 | 리뷰 일자 | 비고 |
|-------------|--------|-----------|------|
```

## 확인 기록

## SPRINT-01 확인
| 항목 | 내용 |
|------|------|
| 스프린트 | SPRINT-01 (범위: SWR-001, 002, 003, 004, 013, 020, 022, 023, 024, 025, 026, 030, 032, 033, 034, NFR-Q-002, NFR-Q-006 — `docs/06_sw_verification/scope_SPRINT-01.txt`) |
| 대상 커밋 / 브랜치 | 3e8fb39 / feature/sprint-01-basic-control |
| 확인 요청 일시 | 2026-12-11 15:14 |
| 확인 일시 | 2026-12-11 15:37 |
| 확인자 | DongJoonHan (저장소 소유자) |
| 결정 | 승인 |
| 확인 내용 (사용자 답변 원문) | "스프린트 1 승인해. 결정 사항도 모두 승인" |
| 근거 자료 | `docs/reviews/REV-001_SWE1_requirements.md`, `build/<tdd\|unit\|integration\|system>/report/summary.md`, `build/quality/summary.md`, `docs/06_sw_verification/SVR-SPRINT-01.md`, 대시보드 `build/dashboard/SPRINT-01/index.html` |
| 후속 조치 | 없음. 함께 승인된 결정: DEC-015~023, DEC-025, D-ARB-01 (DEC-015~019는 OEM 답변 전까지 잠정). 부분 검증 요구사항(SWR-004, 025, 026, 033, NFR-Q-006)의 나머지는 SPRINT-02/03에서 검증 |

### 결과 요약
| 항목 | 결과 |
|------|------|
| 설계 리뷰 (REV) | REV-001(SWE.1) 결함 13건 조치. 재확인 리뷰와 SWE.2·SWE.3 리뷰는 사용자 지시로 생략(DEC-024) |
| TDD 테스트 | 15/15 통과 (build/tdd/report/summary.md) |
| 단위 테스트 | 82/82 통과, MC/DC 100% (51/51) (build/unit/report/summary.md) |
| 통합 테스트 | 15/15 통과, 함수 커버리지 100% (30/30) (build/integration/report/summary.md) |
| 시스템 테스트 | 44/44 통과, 요구사항 커버리지 100% (17/17, 스프린트 범위, DEC-025) (build/system/report/summary.md) |
| 품질 게이트 | Cppcheck 0건 / Lizard 위반 0건 / CLOC 전체 55.8%, 파일별 최저 24.1% / 코딩 규칙 위반 0건 (build/quality/summary.md) |

### 사용자 코드 리뷰
| 함수 (파일) | 검토자 | 리뷰 일자 | 비고 |
|-------------|--------|-----------|------|
| – | – | – | 이번 확인에는 함수 단위 코드 리뷰 완료 표시가 없음. 함수 주석의 `@par Review`는 `미완료` 유지 |
