# 20261209_Dev

전자식 차일드락 제어 SW를 A-SPICE(4.0) 기반 V-모델로 개발하는 Claude Code 프로젝트입니다. 구현 언어는 **C (C11)** 입니다.
상위 입력은 `OEM_Req/OEM-SWR-001_OEM SW 요구사항 사양서.docx` 입니다.

## 프로세스와 스킬

| 단계 | A-SPICE | 스킬 | 산출물 위치 |
|------|---------|------|-------------|
| 요구사항 분석 | SWE.1 | `aspice-requirements-analysis` | `docs/01_requirements/` |
| SW 아키텍처 설계 | SWE.2 | `aspice-sw-architecture` | `docs/02_architecture/` |
| SW 상세 설계 | SWE.3 (설계) | `aspice-sw-detailed-design` | `docs/03_detailed_design/` |
| SW 구현 | SWE.3 (구현) | `aspice-sw-implementation` (+ `test-driven-development`) | `src/` |
| SW 단위 테스트 | SWE.4 | `aspice-sw-unit-test` | `test/unit/`, `docs/04_unit_test/` |
| SW 통합 테스트 | SWE.5 | `aspice-sw-integration-test` | `test/integration/`, `docs/05_integration_test/` |
| SW 검증 시험 설계 | SWE.6 | `swe6-test-case-generator` | `docs/06_sw_verification/` |
| 리뷰 | SUP.1 / 각 SWE BP | `aspice-review` | `docs/reviews/` |

- 모든 산출물은 완성 후 **반드시** `aspice-review` 스킬로 리뷰합니다. 리뷰에서 나온 결함이 해결되기 전에는 다음 단계로 넘어가지 않습니다.

## 단계 종료 게이트 (리뷰어 서브에이전트)

요구사항 분석(SWE.1), 아키텍처 설계(SWE.2), 상세 설계(SWE.3), 구현(SWE.3) 단계는 다음 절차를 모두 거쳐야 **종료**됩니다.

1. 작성자가 단계 산출물과 해당 스킬의 완료 기준을 마칩니다.
2. **`aspice-reviewer` 서브에이전트**(`.claude/agents/aspice-reviewer.md`)를 호출해 리뷰합니다. 호출할 때 단계와 산출물 경로만 넘기고 작성 의도나 자체 점검 결과는 넘기지 않습니다. 리뷰어는 `aspice-review` 스킬과 체크리스트로 검토하고 `docs/reviews/REV-nnn_*.md`를 남깁니다.
3. 작성자가 열린 결함(Major, Minor)을 모두 조치합니다. 리뷰어는 산출물을 직접 고치지 않습니다.
4. 같은 리뷰 ID로 `aspice-reviewer`를 다시 호출해 조치를 확인받습니다. 열린 결함이 남으면 3~4를 반복합니다.
5. 리뷰어가 "단계 종료 가능: 예"(열린 Major·Minor 0)를 답하면 단계가 종료되고, 그 산출물을 다음 단계 입력으로 씁니다.

단계 종료 전에는 다음 단계 작업을 시작하지 않습니다. 사용자에게 단계 완료를 보고할 때 리뷰 ID와 최종 결론을 함께 알립니다.
- 추적성 매트릭스는 `docs/traceability.md` 하나로 관리하며, 산출물을 만들거나 바꿀 때마다 같이 갱신합니다.

## 식별자(ID) 규칙

| 대상 | 형식 | 예 |
|------|------|----|
| OEM 입력 요구 | OEM 문서의 ID 그대로 | `OEM-SR-001`, `OEM-FR-002` |
| SW 기능 요구사항 | `SWR-nnn` | `SWR-003` |
| 품질 요구사항 (ISO 25010) | `NFR-Q-nnn` | `NFR-Q-001` |
| 제한사항 | `NFR-L-nnn` | `NFR-L-001` |
| 제약사항 | `NFR-C-nnn` | `NFR-C-001` |
| Use Case | `UC-nnn` | `UC-001` |
| SW 컴포넌트 | `COMP-<이름>` | `COMP-ArbiterCore` |
| 인터페이스 | `IF-<이름>` | `IF-InputValidator` |
| SW 모듈(유닛) | `MOD-<이름>` | `MOD-SpeedLock` |
| 단위 테스트 케이스 | `UT-<모듈>-nnn` | `UT-SpeedLock-001` |
| 통합 테스트 케이스 | `IT-nnn` | `IT-004` |
| 리뷰 기록 / 결함 | `REV-nnn` / `REV-nnn-Fnn` | `REV-002-F03` |

소스와 테스트 코드는 Doxygen 주석의 `@trace` 태그로 상위 ID를 가리킵니다(예: `@trace SWR-003, MOD-SpeedLock`). Doxyfile에 `ALIASES += "trace=@par Trace:^^"`를 넣습니다.

## 소스코드 품질 기준

`src/`의 모든 C 코드는 아래 기준을 **반드시** 지킵니다. ✔ 표시는 `aspice-sw-implementation/tools/quality_check.py`가 자동으로 검사하고, 나머지는 리뷰에서 확인합니다.

| ID | 기준 | 자동 |
|----|------|:----:|
| QC-01 | MISRA C:2012 Mandatory/Required 규칙을 따른다. 이탈은 근거를 남긴 deviation으로만 허용한다. | |
| QC-02 | `-std=c11 -Wall -Wextra -Wpedantic -Werror`로 경고 0건 빌드 | ✔ |
| QC-03 | 함수 순환 복잡도(Cyclomatic) **10 이하** | ✔ |
| QC-04 | 함수 본문 코드 줄 **50줄 이하** (빈 줄·주석 줄 제외) | ✔ |
| QC-05 | 블록 중첩 깊이 **4 이하** | ✔ |
| QC-06 | 함수 매개변수 **5개 이하**, 매개변수가 없으면 `(void)` | ✔ |
| QC-07 | 모든 함수는 리턴값을 가진다(`void` 리턴 금지). 리턴값이 마땅치 않으면 `Std_ReturnType`(`E_OK`/`E_NOT_OK`)을 리턴한다. | ✔ |
| QC-08 | `return`은 함수 마지막에 **한 번만** 쓴다(Single exit). | ✔ |
| QC-09 | 파일별 주석 비율 **30% 이상** (= 주석이 있는 줄 ÷ 빈 줄이 아닌 전체 줄) | ✔ |
| QC-10 | 동적 메모리(`malloc`/`calloc`/`realloc`/`free`), `goto`, 재귀 호출 금지 | ✔ |
| QC-11 | 고정 폭 정수형(`<stdint.h>`)과 `<stdbool.h>`만 사용. 매직 넘버 대신 이름 있는 상수 | |
| QC-12 | 전역 상태는 파일 범위 `static`으로만 둔다. 다른 컴포넌트의 데이터에 직접 접근하지 않고 인터페이스 함수만 호출한다. | |
| QC-13 | 공개 함수·타입·매크로와 모든 파일에 Doxygen 주석(`@file`, `@brief`, `@param`, `@return`, `@trace`) | |
| QC-14 | 클린코드: 의도가 드러나는 이름, 함수 하나는 한 가지 일, 중복 제거, 부작용 숨기지 않기 | |

예외: Unity 테스트 함수(`void test_xxx(void)`)와 테스트 러너의 `main`은 QC-07/QC-08 검사 대상이 아닙니다(`quality_check.py`는 `src/`만 검사합니다).

## 테스트 목표

| 수준 | 대상 | 목표 |
|------|------|------|
| 단위 (SWE.4) | ASIL B 모듈 | 문장(Line) 100%, 분기(Branch) 100%, **MC/DC 100%** |
| 단위 (SWE.4) | QM 모듈 | 문장 100%, 분기 100% |
| 통합 (SWE.5) | 컴포넌트 인터페이스 | 인터페이스 커버리지 100%: 모든 인터페이스 함수 호출 + 명세된 리턴값/오류 경로를 각각 최소 1회 |

커버리지는 `aspice-sw-unit-test/tools/run_coverage.py`(LLVM `llvm-cov`)로 측정합니다. 툴체인이 없으면 먼저 `aspice-sw-unit-test/tools/setup_toolchain.ps1`을 실행합니다.

## 작업 규칙

- 사용자 프롬프트마다 `PROMPT.md`의 "## 기록" 아래에 `### <날짜> · <주제>` 항목을 추가하고, **프롬프트:**(원문)와 **답변 요약:**(한국어)을 적습니다.
- 구현은 `test-driven-development` 스킬을 따릅니다: 실패하는 테스트 → 최소 구현 → 리팩터링.
- 커밋과 push는 사용자가 요청할 때만 합니다.
