# SW 개발 계획서 (SDP)

| 항목 | 내용 |
|------|------|
| 제품 | 전자식 차일드락 제어 SW (후석 좌·우) |
| 상위 입력 | `OEM-SWR-001` Rev 1.0 (BL-OEM-1.0), git 제외 |
| 안전 등급 | OEM 할당 ASIL B(SR-001~004), 나머지 QM. HARA·ASIL 도출은 하지 않음 |
| 프로세스 | A-SPICE 4.0 SWE.1~SWE.6, Agile 스프린트 (`CLAUDE.md` 1장) |
| 승인 | 사용자 "모두 추천대로 진행해" (2026-12-11) |

## 1. 범위

- **범위 안**: OEM-SR-001~004, OEM-FR-001~007, OEM-NFR-001~002, OEM-IF-001~009의 SW 논리. PC/SIL 검증, Web 시뮬레이터(Python 래퍼), G2 정적분석 계획, G3 SBOM.
- **범위 밖**: `decisions.md` DEC-013.
- 미정의·상충 사항은 `decisions.md`의 결정으로 개발하고 `oem_queries.md`로 OEM에 확인한다.

## 2. 스프린트 계획

각 스프린트는 `CLAUDE.md` 1.2의 8단계를 따른다. 1~3단계는 리뷰어 게이트를 통과해야 하고, 마지막에 사용자 확인을 받아 `Confirm.md`에 기록한다.

| 스프린트 | 범위 (OEM ID) | 주요 산출물 | OEM 게이트 |
|---------|---------------|-------------|-----------|
| SPRINT-00 준비 | 결정·질의 정리, `develop` 브랜치, Doxyfile, 공통 타입 | `docs/00_project/`, `CLAUDE.md` 갱신 | – |
| SPRINT-01 기본 제어 | **SWE.1·SWE.2는 전체 범위**로 베이스라인. SWE.3~6은 SR-003(입력 검증·freshness), FR-007(ignition), FR-001(운전자 명령), FR-002(자동 잠금) | SRS, Use Case, SWA, SWD·코드·테스트 1차 | G1 (BL-SWR-1.0) |
| SPRINT-02 안전 우선순위 | SR-001(충돌), SR-002·FR-003(접근위험·override), SR-004(sensor fault), FR-005·FR-006(강제 해제·잠금), 우선순위 중재 | SWD 완성, 단위·통합 테스트, 정적분석 계획 | G2 (BL-SWA-1.0, BL-SWD-1.0) |
| SPRINT-03 상태·이력·검증 | FR-004(상태 조회), NFR-002(결정 이력 100건), NFR-001(결정론 재생), Web 래퍼, SWE.6 전체 | 통합·시스템 테스트, SBOM, SW 검증 보고서 | G3 (BL-CODE-UT-1.0, BL-INT-1.0), G4 (BL-VER-1.0) |

- 스프린트 1에서 요구사항과 아키텍처를 전체 범위로 만드는 이유: G1이 SW 요구사항 전체를 요구하고, 우선순위 중재 구조를 처음부터 정해야 이후 스프린트에서 구조를 바꾸지 않는다. 이후 스프린트는 변경분만 갱신하고, 변경 시 해당 단계의 리뷰 게이트를 다시 거친다.
- 컴포넌트 후보(확정은 SWE.2): 입력 검증, 우선순위 중재, 운전자 명령 처리, 결정 이력, 상태 제공.

## 3. OEM 게이트와 증거

| OEM 게이트 | 프로젝트 증거 |
|-----------|---------------|
| G1 요구사항 | `docs/01_requirements/` SRS·Use Case, 리뷰 기록 `docs/reviews/`, `docs/traceability.md` |
| G2 설계 | `docs/02_architecture/`, `docs/03_detailed_design/`, 정적분석 계획(`docs/00_project/static_analysis_plan.md`, 스프린트 2) |
| G3 구현·통합 | `src/`, SBOM(스프린트 3), `build/unit/`, `build/integration/` 리포트, 결함 연결 |
| G4 SW 검증 | `docs/06_sw_verification/`, `build/system/` 리포트, 미검증 범위, 잔여 문제 |

OEM 게이트의 수용 주체는 가상 OEM 역할이므로, 이 프로젝트에서는 각 게이트 증거를 스프린트 확인(`Confirm.md`) 때 사용자에게 보고한다.

## 4. 위험

| 위험 | 대응 |
|------|------|
| OEM 질의 답변이 잠정 결정과 다름 | 결정마다 영향 SWR을 추적하고, 답변 시 변경 요청으로 처리 |
| 실행 환경 차이(C vs Python)를 OEM이 수용하지 않음 | 제어 로직을 C 라이브러리로 분리해 두어 래퍼 교체로 대응 (OQ-001) |
| 시간 요구(300 ms, 100 ms)의 PC/SIL 검증 | 고정 시계 기반 평가 주기(DEC-006)로 주기 수를 세어 검증 |
| 공개 저장소에 OEM 파생 정보 노출 | 사용자가 공개 유지를 결정함(DEC-002). OEM 원본은 git 제외, push 시점은 사용자가 결정 |
