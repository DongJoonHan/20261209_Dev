# 추적성 매트릭스

| 항목 | 내용 |
|------|------|
| 문서 ID | TRACE-ECL |
| 버전 | 0.4 (SPRINT-01 SWE.3 모듈 열) |
| 입력 | `OEM-SWR-001` Rev 1.0, SRS-ECL 0.2, SWA-ECL 0.1, `docs/00_project/decisions.md` |
| 상태 | 검토 완료 (REV-001 조치, DEC-024) |

모든 단계가 이 파일 하나를 함께 갱신한다. 각 단계는 자기 열만 채우고, 다른 열은 지우지 않는다.

## 1. 정방향 (상위 요구 → 하위 산출물)

| 상위 요구 | SW 요구 | UC | 컴포넌트 / 인터페이스 | 모듈 | 함수 (파일) | 단위 테스트 | 통합 테스트 | SWE.6 |
|-----------|---------|----|------------------------|------|-------------|-------------|-------------|-------|
| OEM-SR-001 | SWR-007, SWR-008, SWR-025, SWR-031, NFR-Q-001 | UC-001, UC-002, UC-003, UC-004, UC-006, UC-007, UC-008, UC-009, UC-013 | COMP-Arbiter / IF-Arbiter | MOD-ArbiterRules, MOD-Arbiter, MOD-ChildLock | | |
| OEM-SR-002 | SWR-005, SWR-006, SWR-009, SWR-025, SWR-027 | UC-001, UC-002, UC-003, UC-004, UC-006, UC-007, UC-008, UC-009, UC-013 | COMP-Arbiter / IF-Arbiter | MOD-ArbiterRules, MOD-Arbiter, MOD-ChildLock | | |
| OEM-SR-003 | SWR-013, SWR-022, SWR-024, SWR-032, SWR-033, NFR-Q-002, NFR-Q-006 | UC-001, UC-002, UC-003, UC-004, UC-005, UC-006, UC-007, UC-008, UC-009, UC-013 | COMP-InputValidator / IF-InputValidator<br>COMP-Arbiter / IF-Arbiter | MOD-Freshness, MOD-ArbiterRules, MOD-Arbiter, MOD-FieldCheck, MOD-InputValidator | | |
| OEM-SR-004 | SWR-021, SWR-025, SWR-033, NFR-Q-006 | UC-001, UC-002, UC-003, UC-004, UC-006, UC-007, UC-008, UC-009, UC-013 | COMP-Arbiter / IF-Arbiter | MOD-ArbiterRules, MOD-Arbiter, MOD-ChildLock, MOD-Freshness | | |
| OEM-FR-001 | SWR-001, SWR-002, SWR-004 | UC-001, UC-002, UC-008 | COMP-Arbiter / IF-Arbiter | MOD-ArbiterRules, MOD-Arbiter | | |
| OEM-FR-002 | SWR-003 | UC-002 | COMP-Arbiter / IF-Arbiter | MOD-ArbiterRules | | |
| OEM-FR-003 | SWR-006, SWR-033 | UC-001, UC-003, UC-006, UC-009, UC-013 | COMP-Arbiter / IF-Arbiter | MOD-Freshness, MOD-Arbiter | | |
| OEM-FR-004 | SWR-014, SWR-015 | UC-010 | COMP-ChildLock / IF-ChildLock |  | | |
| OEM-FR-005 | SWR-017, SWR-025 | UC-001, UC-002, UC-003, UC-004, UC-006, UC-007, UC-008, UC-009, UC-013 | COMP-Arbiter / IF-Arbiter | MOD-ArbiterRules, MOD-Arbiter, MOD-ChildLock | | |
| OEM-FR-006 | SWR-018, SWR-025 | UC-001, UC-002, UC-003, UC-004, UC-006, UC-007, UC-008, UC-009, UC-013 | COMP-Arbiter / IF-Arbiter | MOD-ArbiterRules, MOD-Arbiter, MOD-ChildLock | | |
| OEM-FR-007 | SWR-020, SWR-025, SWR-026, SWR-030, SWR-033 | UC-001, UC-002, UC-003, UC-004, UC-006, UC-007, UC-008, UC-009, UC-010, UC-011, UC-013 | COMP-Arbiter / IF-Arbiter<br>COMP-ChildLock / IF-ChildLock<br>COMP-InputValidator / IF-InputValidator<br>COMP-DecisionLog / IF-DecisionLog | MOD-ArbiterRules, MOD-Arbiter, MOD-ChildLock, MOD-Freshness | | |
| OEM-NFR-001 | SWR-016, NFR-Q-005, NFR-C-006 | UC-012 | COMP-ChildLock / IF-ChildLock | MOD-ChildLock | | |
| OEM-NFR-002 | SWR-010, SWR-011, SWR-012, SWR-028, NFR-Q-004, NFR-Q-007, NFR-C-003 | UC-001, UC-011, UC-013 | COMP-DecisionLog / IF-DecisionLog<br>COMP-ChildLock / IF-ChildLock |  | | |
| OEM-IF-001~009 | SWR-015, SWR-022, SWR-023, SWR-029, SWR-032, SWR-034, NFR-Q-008 | UC-001, UC-002, UC-003, UC-004, UC-005, UC-006, UC-007, UC-008, UC-009, UC-010, UC-013 | COMP-ChildLock / IF-ChildLock<br>COMP-InputValidator / IF-InputValidator<br>Web 래퍼 / HTTP API<br>COMP-Arbiter / IF-Arbiter | MOD-FieldCheck, MOD-InputValidator, MOD-ArbiterRules, MOD-Arbiter, MOD-Freshness, MOD-ChildLock | | |
| OEM 1~3장, 7장 (범위·경계·법규) | NFR-L-001~007, NFR-C-002, NFR-C-003 | – | (범위 경계, 할당 없음) |  | | |
| 프로젝트 결정 (CLAUDE.md, DEC) | NFR-Q-003, NFR-Q-009, NFR-C-001, NFR-C-004, NFR-C-005, NFR-C-007 | – | 전 컴포넌트<br>COMP-InputValidator / IF-InputValidator<br>COMP-ChildLock / IF-ChildLock |  | | |

- 단계: SWE.1 → 상위 요구, SW 요구, UC / SWE.2 → 컴포넌트·인터페이스 / SWE.3 → 모듈, 함수 / SWE.4 → 단위 테스트 / SWE.5 → 통합 테스트 / SWE.6 → 시스템 테스트
- 칸이 비면 아직 그 단계를 하지 않았거나 누락이다.

## 2. 역방향 (하위 → 상위) 점검

| 하위 항목 | 상위 항목 | 근거 |
|-----------|-----------|------|
| SWR-001 | OEM-FR-001 | derive |
| SWR-002 | OEM-FR-001, DEC-010 | derive |
| SWR-003 | OEM-FR-002, DEC-011 | derive |
| SWR-004 | OEM-FR-001, DEC-010, DEC-015 | derive |
| SWR-005 | OEM-SR-002 | derive |
| SWR-006 | OEM-FR-003, OEM-SR-002, DEC-004, DEC-017 | derive |
| SWR-007 | OEM-SR-001, DEC-005, DEC-019 | derive |
| SWR-008 | OEM-SR-001 (OEM 9장 PENDING 처리), DEC-008, DEC-016 | derive |
| SWR-009 | OEM-SR-002 | derive |
| SWR-010 | OEM-NFR-002 | derive |
| SWR-011 | OEM-NFR-002, NFR-C-003, DEC-022 | derive |
| SWR-012 | OEM-NFR-002 | derive |
| SWR-013 | OEM-SR-003, DEC-009, DEC-017 | derive |
| SWR-014 | OEM-FR-004, DEC-022 | derive |
| SWR-015 | OEM-FR-004, OEM-IF-006 | derive |
| SWR-016 | OEM-NFR-001 | derive |
| SWR-017 | OEM-FR-005 | derive |
| SWR-018 | OEM-FR-006 | derive |
| SWR-019 | – | 결번 (OEM 9장 추적성에 없음, OI-08) |
| SWR-020 | OEM-FR-007 | derive |
| SWR-021 | OEM-SR-004, DEC-019 | derive |
| SWR-022 | OEM-SR-003, OEM-IF-001~003, 007~009, DEC-009, DEC-019, DEC-021 | derive |
| SWR-023 | OEM-IF-004, DEC-015 | derive |
| SWR-024 | OEM-SR-003, DEC-009 | derive |
| SWR-025 | OEM-SR-001, OEM-SR-002, OEM-SR-004, OEM-FR-005~007, DEC-003, DEC-016, DEC-020 | derive |
| SWR-026 | OEM-FR-007 ("초기 해제 상태"), DEC-020, DEC-023 | derive |
| SWR-027 | OEM-SR-002, DEC-004 | derive |
| SWR-028 | OEM-NFR-002 | derive |
| SWR-029 | OEM-IF-006 | derive |
| SWR-030 | OEM-FR-007 (유지 동작), DEC-003 | derive |
| SWR-031 | OEM-SR-001 ("이후 입력 주기에도 유지"), OI-06 | derive |
| SWR-032 | OEM-SR-003, OEM-IF-001, DEC-017 | derive |
| SWR-033 | OEM-SR-003, OEM-SR-004, OEM-FR-003, OEM-FR-007, DEC-023, DEC-020 | derive |
| SWR-034 | OEM-IF-004, DEC-018, DEC-020 | derive |
| NFR-Q-001 | OEM-SR-001 | derive |
| NFR-Q-002 | OEM-SR-003 | derive |
| NFR-Q-003 | 프로젝트 결정: 20 ms 주기 보장(DEC-006), CLAUDE.md 1.5 | derive |
| NFR-Q-004 | OEM-NFR-002 | derive |
| NFR-Q-005 | OEM-NFR-001 | derive |
| NFR-Q-006 | OEM-SR-003, OEM-SR-004 | derive |
| NFR-Q-007 | OEM-NFR-002, OEM 2장 프로젝트 제약 | derive |
| NFR-Q-008 | OEM-IF-001~009 | derive |
| NFR-Q-009 | 프로젝트 결정: CLAUDE.md 2장, ASIL B 검증 수준 | derive |
| NFR-L-001 | OEM 1.3, 3장 | derive |
| NFR-L-002 | OEM 3장 | derive |
| NFR-L-003 | OEM-IF-005 | derive |
| NFR-L-004 | OEM 2장, 3장 | derive |
| NFR-L-005 | OEM 1.2, 2장 | derive |
| NFR-L-006 | OEM 7장 | derive |
| NFR-L-007 | OEM 3장 | derive |
| NFR-C-001 | 프로젝트 결정: CLAUDE.md 4장, DEC-001 | derive |
| NFR-C-002 | OEM 1.3, 2장 | derive |
| NFR-C-003 | OEM 2장 프로젝트 제약, OEM-NFR-002, OEM 7장 | derive |
| NFR-C-004 | 프로젝트 결정: CLAUDE.md 2.5 | derive |
| NFR-C-005 | DEC-007, DEC-021 | derive |
| NFR-C-006 | OEM-NFR-001, DEC-006, DEC-017 | derive |
| NFR-C-007 | DEC-001, OEM 3장 | derive |

근거가 없는 하위 항목은 결함이다(gold plating이거나 상위 요구 누락). "프로젝트 결정" 근거는 사유 또는 DEC 번호를 함께 적는다.

## 3. 커버리지 요약

| 관계 | 상위 수 | 추적된 수 | 누락 |
|------|---------|-----------|------|
| 상위 요구(OEM-SR/FR/NFR) → SW 요구 | 13 | 13 | 0 |
| SW 요구(SWR) → UC | 33 | 33 | 0 |
| SW 요구 → 컴포넌트 | 33 | 33 | 0 |
| 컴포넌트 인터페이스 → 모듈 | 스프린트 1 범위 SWR 16개 | 16 | 0 (나머지는 SPRINT-02, 03) |
| 모듈 → 단위 테스트 | – | – | SWE.4에서 채움 |
| 인터페이스 → 통합 테스트 | – | – | SWE.5에서 채움 |

## 4. SWR → 모듈 (SPRINT-01)

| SWR | 모듈 |
|-----|------|
| SWR-001 | MOD-ArbiterRules, MOD-Arbiter |
| SWR-002 | MOD-ArbiterRules, MOD-Arbiter |
| SWR-003 | MOD-ArbiterRules |
| SWR-004 | MOD-Arbiter |
| SWR-013 | MOD-Freshness, MOD-ArbiterRules, MOD-Arbiter |
| SWR-016 | MOD-ChildLock |
| SWR-020 | MOD-ArbiterRules, MOD-Arbiter |
| SWR-022 | MOD-FieldCheck, MOD-InputValidator, MOD-ArbiterRules |
| SWR-023 | MOD-FieldCheck, MOD-InputValidator, MOD-Arbiter |
| SWR-024 | MOD-InputValidator, MOD-Freshness |
| SWR-025 | MOD-ArbiterRules, MOD-Arbiter, MOD-ChildLock |
| SWR-026 | MOD-Freshness, MOD-Arbiter, MOD-ChildLock |
| SWR-030 | MOD-ArbiterRules, MOD-Arbiter |
| SWR-032 | MOD-FieldCheck, MOD-Freshness |
| SWR-033 | MOD-Freshness, MOD-Arbiter |
| SWR-034 | MOD-InputValidator, MOD-Arbiter, MOD-ChildLock |
