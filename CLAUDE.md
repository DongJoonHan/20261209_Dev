# 20261209_Dev

전자식 차일드락 제어 SW를 **A-SPICE(4.0) SW 개발 프로세스**에 따라 개발하는 Claude Code 프로젝트입니다. 구현 언어는 **C (C11, Clang 18 이상)** 입니다.
상위 입력은 `OEM_Req/OEM-SWR-001_OEM SW 요구사항 사양서.docx` 입니다(외부 공개 제한 문서라 git에서 제외).

## 0. 문서 체계와 우선순위

작업 규칙은 세 층으로 나뉩니다. 각 층은 자기 역할의 내용만 담고, 다른 층의 내용은 다시 쓰지 않고 위치(절 번호, 파일)로 참조합니다.

| 층 | 역할 | 담는 것 | 담지 않는 것 |
|----|------|---------|--------------|
| **`CLAUDE.md`** (이 문서) | 프로젝트 규칙: **무엇을, 어떤 기준으로** | 개발 절차와 단계 순서, **단계 종료 조건과 리뷰 게이트**, 품질 기준 **수치**, 개발 환경과 실행 명령, Gitflow, ID·폴더, 작업 규칙 | 단계별 작업 방법, 템플릿, 체크리스트 항목 |
| **스킬** (`.claude/skills/`) | 단계별 작업 방법: **어떻게** | 작업 순서, 기법, 템플릿, 도구, 체크리스트, 심각도·리뷰 결론 기준, 산출물 내용에 대한 완료 기준 | 품질 수치의 정의(2장을 참조), 단계 종료·게이트 규칙(1.3을 참조), 브랜치·커밋 규칙 |
| **서브에이전트** (`.claude/agents/`) | 역할과 권한: **누가, 어디까지** | 역할, 받는 입력, 독립성, 쓸 수 있는 파일·도구, 호출한 쪽에 돌려주는 답변 형식 | 체크리스트와 판정 기준(`aspice-review` 스킬), 게이트 규칙(1.3), 품질 수치(2장) |

- **우선순위: `CLAUDE.md` > 스킬 > 서브에이전트.** 내용이 서로 다르면 위 층을 따라 작업하고, 아래 층 문서를 위 층에 맞게 고칩니다(고칠 수 없으면 사용자에게 알립니다).
- 도구(`tools/*.py`)와 Hook(`.claude/hooks/`)의 기본값은 이 문서의 기준을 구현한 것입니다. 기준을 바꾸면 도구 기본값도 함께 바꾸고, 둘이 다르면 이 문서가 기준입니다.
- 외부에서 가져온 스킬(`test-driven-development`, `swe6-test-case-generator`)은 원본을 고치지 않습니다. 이 프로젝트와 다른 부분은 이 문서가 정한 대로 적용합니다(1.2 표의 비고).

## 1. 개발 절차

### 1.1 원칙

- 개발은 A-SPICE의 SW 개발 프로세스(SWE.1~SWE.6)를 준수합니다.
- 생명주기는 **Agile**입니다. 분석 → 아키텍처 설계 → 상세 설계 → 구현 → 단위/통합/인수 테스트를 **하나의 스프린트**로 수행하고, 스프린트를 반복하며 기능을 늘립니다.
- 개발은 **메인 에이전트**가 수행하며, 단계마다 아래 표의 스킬을 **반드시** 사용합니다.
- 리뷰는 **Reviewer 서브에이전트**(`aspice-reviewer`)가 수행합니다(1.3).

### 1.2 스프린트 단계와 스킬

| 순서 | 단계 | A-SPICE | 스킬 | 산출물 위치 | 종료 조건 |
|:---:|------|---------|------|-------------|-----------|
| 1 | 요구사항 분석 | SWE.1 | `aspice-requirements-analysis` | `docs/01_requirements/` | Reviewer 승인 (1.3) |
| 2 | SW 아키텍처 설계 | SWE.2 | `aspice-sw-architecture` | `docs/02_architecture/` | Reviewer 승인 (1.3) |
| 3 | SW 상세 설계 | SWE.3 | `aspice-sw-detailed-design` | `docs/03_detailed_design/` | Reviewer 승인 (1.3) |
| 4 | SW 구현 (TDD) | SWE.3 | `aspice-sw-implementation` + `test-driven-development` | `src/`, `test/tdd/` | TDD 테스트 통과, 정적분석·메트릭·주석 기준 충족 (2장), 구현 완료 Hook 통과 |
| 5 | 단위 테스트 | SWE.4 | `aspice-sw-unit-test` | `test/unit/`, `docs/04_unit_test/` | 2.1 단위 목표 달성 |
| 6 | 통합 테스트 | SWE.5 | `aspice-sw-integration-test` | `test/integration/`, `docs/05_integration_test/` | 2.1 통합 목표 달성 |
| 7 | 인수(시스템) 테스트 | SWE.6 | `swe6-test-case-generator` | `test/system/`, `docs/06_sw_verification/` | 2.1 시스템 목표 달성 |
| 8 | 스프린트 확인 | – | – | `Confirm.md` | 사용자 확인 (1.4) |

- **종료 조건은 위 표의 마지막 열이 정합니다.** 스킬의 "완료 기준"은 산출물 내용에 대한 점검 목록이며, 종료 조건에 더해 만족해야 합니다.
- 1~3단계는 리뷰 게이트(1.3)로, 4~7단계는 도구 판정(품질 게이트, `run_tests.py` 종료 코드 0, 구현 완료 Hook)으로 종료됩니다. 4~7단계 산출물은 사용자가 요청하거나 메인 에이전트가 필요하다고 판단하면 `aspice-reviewer`로 리뷰하며, 이때 리뷰는 종료를 막지 않는 참고 리뷰입니다. 단, 열린 Major는 1.4 확인 요청 때 남은 이슈로 보고합니다.
- 7단계 비고: `swe6-test-case-generator`는 테스트 케이스 설계(Excel, `docs/06_sw_verification/`)에 씁니다. 설계한 케이스는 `test/system/`에 Google Test로 구현하고, 테스트마다 `@test ST-nnn`과 `@trace <요구사항 ID>`를 달아 `run_tests.py system`으로 요구사항 커버리지를 측정합니다.
- 스프린트별 범위와 OEM 게이트 대응은 `docs/00_project/SDP.md`, OEM 입력에 대한 프로젝트 결정과 질의는 `docs/00_project/decisions.md`(`DEC-nnn`), `oem_queries.md`(`OQ-nnn`)에 둡니다. 요구사항 분석은 결정 기록을 입력으로 씁니다.
- 스프린트 1은 SWE.1·SWE.2를 **전체 범위**로 베이스라인하고, 이후 스프린트는 변경분만 갱신하며 변경한 단계는 리뷰 게이트를 다시 거칩니다.
- 추적성 매트릭스는 `docs/traceability.md` 하나로 관리하며, 산출물을 만들거나 바꿀 때마다 함께 갱신합니다. 모든 요구사항은 이후 산출물까지 양방향으로 추적되어야 합니다.

### 1.3 설계 단계 리뷰 게이트 (분석, 아키텍처 설계, 상세 설계)

1. 메인 에이전트가 단계 산출물과 해당 스킬의 완료 기준을 마칩니다.
2. **`aspice-reviewer` 서브에이전트**(`.claude/agents/aspice-reviewer.md`)를 호출합니다. 단계와 산출물 경로만 넘기고 작성 의도나 자체 점검 결과는 넘기지 않습니다. 리뷰어는 `aspice-review` 스킬의 체크리스트로 검토하고 `docs/reviews/REV-nnn_*.md`를 남깁니다.
3. 메인 에이전트가 **모든 부적합 사항(Major, Minor)을 조치**합니다. 리뷰어는 산출물을 고치지 않습니다.
4. 같은 리뷰 ID로 리뷰어를 다시 호출해 조치를 확인받습니다. 열린 부적합이 남으면 3~4를 반복합니다.
5. 리뷰어가 "단계 종료 가능: 예"를 답해야 **다음 단계로 진행**할 수 있습니다. "예"의 조건은 **열린 Major와 Minor가 0건**인 것입니다(Comment는 종료를 막지 않음). 리뷰 결론이 "조건부 승인"이어도 Minor가 열려 있으면 단계는 종료되지 않으며, Minor도 리뷰어의 재확인으로만 닫힙니다.

### 1.4 스프린트 완료 확인 (`Confirm.md`)

- 스프린트의 7단계가 모두 끝나면 **반드시 사용자에게 확인을 요청**합니다. 확인받기 전에는 다음 스프린트를 시작하지 않고, 스프린트 브랜치를 `develop`에 병합하지 않습니다.
- 확인 요청 시 보고 내용: 스프린트 범위(요구사항 ID), 산출물 목록, 리뷰 ID와 결론, 테스트 결과와 커버리지(TDD/단위/통합/시스템 각각), 정적분석·메트릭·주석률 결과, 남은 이슈.
- **품질 대시보드**: 확인을 요청하기 전에 `python tools/dashboard/dashboard.py --refresh --open`으로 모든 테스트와 품질 게이트를 다시 실행하고 대시보드(`build/dashboard/SPRINT-nn/index.html`)를 열어 사용자에게 보여 줍니다. 보고의 수치는 이 실행 결과를 씁니다. 사용자 확인을 `Confirm.md`에 기록하면 Hook(`.claude/hooks/sprint_dashboard.py`)이 그 스프린트의 최종 대시보드를 다시 만들어 엽니다.
- 사용자가 확인하면 `Confirm.md`에 아래 형식으로 **증빙**을 추가합니다. 사용자의 명시적인 답변 없이 확인 기록을 만들지 않습니다.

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
```

### 1.5 구현 원칙

- **TDD**: 구현은 `test-driven-development` 스킬에 따라 TDD(실패 테스트 → 최소 구현 → 리팩터링)로 진행합니다.
- **TDD 테스트는 단위 테스트와 분리**합니다. TDD 중에 만든 테스트는 `test/tdd/`에 두고, 결과와 커버리지를 `build/tdd/`에 **별도로** 산출합니다. SWE.4 단위 테스트(`test/unit/`, `build/unit/`)는 상세 설계를 테스트 베이시스로 따로 설계합니다. 두 결과를 합산하지 않습니다.
- **시간 복잡도 최적화**: 요구사항을 만족하는 범위에서 시간 복잡도가 가장 낮은 알고리즘을 씁니다. 함수마다 시간·공간 복잡도를 Doxygen `@par Complexity`에 적고, 더 낮출 수 없는 이유가 있으면 함께 적습니다.
- 모든 함수는 리턴값을 가지며(`void` 리턴 금지), `return`은 함수 마지막에 한 번만 씁니다. 마땅한 리턴값이 없으면 정상 실행 여부를 `Std_ReturnType`(`E_OK`/`E_NOT_OK`)으로 리턴합니다.
- 컴포넌트는 인터페이스 헤더(`*_if.h`)로만 통신하며, 강한 응집·낮은 결합·SOLID·클린코드·단일 책임 원칙을 지킵니다(세부는 각 설계 스킬).

## 2. 소스코드 품질 기준

`src/`의 모든 C 코드는 아래 기준을 **반드시** 만족합니다. 예외는 없습니다. (Web 시뮬레이터 래퍼 `sim/web/`의 Python 코드는 4장 예외에 따르며 이 장의 대상이 아닙니다.)

### 2.1 테스트 커버리지

| 수준 | 측정 도구 | 목표 |
|------|-----------|------|
| 시스템(인수) 테스트 (SWE.6) | 추적성 매트릭스 | **요구사항 커버리지 100%** (모든 SWR/NFR에 통과한 시스템 테스트 케이스) |
| 통합 테스트 (SWE.5) | LLVM `llvm-cov` | **함수 커버리지 100%**, **테스트 성공률 100%** |
| 단위 테스트 (SWE.4) | LLVM `llvm-cov` (`-fcoverage-mcdc`) | **MC/DC 커버리지 100%**, **테스트 성공률 100%** |
| TDD 테스트 | LLVM `llvm-cov` | 별도 측정·보고 (목표 없음, 단위 결과와 합산 금지) |

- MC/DC 미달 조건의 테스트 입력은 **CBMC + SAT Solver**로 생성합니다(`cbmc_mcdc.py`, 내부적으로 `cbmc --cover mcdc --show-test-suite`). 생성된 입력은 상세 설계에서 기대값을 도출해 의미 있는 테스트로 만든 뒤에만 추가합니다. 커버리지를 채우기 위한 무의미한 테스트는 금지합니다.

### 2.2 정적분석

- **Cppcheck 기본 룰 100% 만족**, 룰 예외 처리 없음.
- 실행: `cppcheck --enable=warning,style,performance,portability --inconclusive --std=c11 --error-exitcode=1 -I src src`
- `--suppress`, 억제 파일, 인라인 억제(`// cppcheck-suppress`)는 사용하지 않습니다. 경고는 코드를 고쳐서 없앱니다.

### 2.3 소스코드 메트릭 (Lizard)

- 함수 길이 **50라인 이하**, 순환 복잡도 **10 이하**.
- 실행: `lizard -l c -L 50 -C 10 -w src` (위반이 있으면 종료 코드가 0이 아님)
- **구현 완료 Hook**: 구현 단계가 끝나면 Claude Code Hook(`.claude/settings.json`)이 Lizard 검사를 자동으로 실행합니다. Hook이 실패하면 구현 단계는 종료되지 않습니다.

### 2.4 주석

- 주석은 **Doxygen 형식**으로 작성합니다(`@file`, `@brief`, `@param[in|out]`, `@return`, `@trace` 등).
- **주석률 20% 이상** (CLOC 기준, 파일별): 주석률 = 주석 줄 ÷ (코드 줄 + 주석 줄). 실행: `cloc --by-file --include-lang=C,"C/C++ Header" src`
- **함수 단위로** 다음 정보를 반드시 포함합니다.
  - 작성한 AI 모델과 작성 일자: `@author <모델 이름> (<모델 ID>)`, `@date YYYY-MM-DD`
  - 사용자 리뷰 상태: `@par Review` 에 `미완료` 또는 `완료 — <검토자 이름>, YYYY-MM-DD`
- 리뷰 상태는 **사용자가 리뷰 완료를 명시했을 때만** `완료`로 바꾸며, 그때 `Confirm.md`에도 기록합니다. AI가 스스로 `완료`로 표시하지 않습니다.

```c
/**
 * @brief 차속으로 자동 잠금 필요 여부를 판정한다.
 * @param[in]  speed_x10 검증된 차속 (0.1 km/h, 0..3000)
 * @param[out] lock_req  잠금 필요 시 true. NULL 금지.
 * @return E_OK 판정 완료 / E_NOT_OK 인자 오류 (출력 미변경)
 * @par Complexity
 *   시간 O(1), 공간 O(1)
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-003, MOD-SpeedLock
 */
```

### 2.5 코딩 규칙

| ID | 규칙 |
|----|------|
| CR-01 | `-std=c11 -Wall -Wextra -Wpedantic -Werror`로 경고 0건 빌드 |
| CR-02 | 모든 함수는 리턴값을 가지고(`void` 금지), `return`은 함수 끝에 한 번 |
| CR-03 | 블록 중첩 4 이하, 매개변수 5개 이하, 매개변수가 없으면 `(void)` |
| CR-04 | 동적 메모리(`malloc` 등), `goto`, 재귀 금지 |
| CR-05 | 고정 폭 정수형(`<stdint.h>`)과 `<stdbool.h>` 사용, 매직 넘버 대신 이름 있는 상수 |
| CR-06 | 전역 상태는 파일 범위 `static`만. 다른 컴포넌트는 `*_if.h` 함수로만 접근 |

검사 방법: CR-01은 테스트 빌드(`add_sw_test`)에서, CR-02~CR-04와 2.4의 함수 주석 항목(DOC-01)은 품질 게이트(`quality_gate.py`)에서 자동으로 검사합니다. CR-05, CR-06은 도구로 다 잡을 수 없어 리뷰 체크리스트(`aspice-review/checklists/swe3_code.md`)로 확인합니다.

## 3. Git 브랜치 전략: Gitflow

| 브랜치 | 용도 | 분기 원본 | 병합 대상 |
|--------|------|-----------|-----------|
| `main` | 릴리스된 코드만. 릴리스마다 태그 `vX.Y.Z` | – | – |
| `develop` | 다음 릴리스를 위한 통합 브랜치 | `main` | – |
| `feature/sprint-nn-<주제>` | 스프린트 개발 | `develop` | `develop` (스프린트 확인 후) |
| `release/X.Y.Z` | 릴리스 준비 (버그 수정, 문서) | `develop` | `main`, `develop` |
| `hotfix/X.Y.Z` | 릴리스 후 긴급 수정 | `main` | `main`, `develop` |

- `main`과 `develop`에 직접 커밋하지 않습니다. 병합은 Pull Request로 합니다.
- 스프린트 브랜치는 사용자 확인(1.4)과 `Confirm.md` 기록이 끝난 뒤에만 `develop`에 병합합니다.
- 커밋과 push는 사용자가 요청할 때만 합니다.

## 4. 개발 환경

| 항목 | 도구 |
|------|------|
| 언어 / 컴파일러 | C11, **Clang 18 이상** (테스트 코드는 C++17, clang++) |
| Web 시뮬레이터 래퍼 (예외) | Python 3.12, `sim/web/` (DEC-001) |
| 빌드 도구 | **CMake (3.28 이상) + Ninja**, 테스트 실행은 CTest |
| 정적분석 | Cppcheck |
| 테스트 프레임워크 | Google Test / Google Mock |
| 커버리지 | LLVM `llvm-profdata` / `llvm-cov` (Line, Branch, Function, **MC/DC**) |
| 순환 복잡도 / 함수 길이 | Lizard |
| 주석률 | CLOC |
| MC/DC 테스트 케이스 생성 | CBMC + SAT Solver (MiniSat) |
| API 문서 | Doxygen (`Doxyfile`) |
| 빌드 환경 | Docker 이미지 **`claudecodeclang`** |

- **Python 예외 (DEC-001)**: OEM이 PC/SIL·Web 환경을 Python 3.12로 지정했기 때문에, Web 시뮬레이터만 C 라이브러리를 호출하는 얇은 Python 래퍼(`sim/web/`)로 만듭니다. 래퍼에는 제어 로직을 두지 않고 입출력 변환과 HTTP 처리만 둡니다. 그 밖의 SW는 모두 C입니다.
- **빌드 도구로 CMake + Ninja를 쓰는 이유**: Google Test/Mock과 CTest를 기본 지원하고, Clang 커버리지 옵션을 타깃별로(소스만 계측, 테스트 제외) 줄 수 있습니다. `compile_commands.json`을 만들어 Cppcheck, Lizard, clang-tidy가 같은 빌드 설정을 쓰게 할 수 있고, Ninja는 증분 빌드가 빠릅니다.
- **Docker**: 모든 빌드, 테스트, 분석은 Docker 이미지 안에서 실행합니다. Docker 이미지 이름은 소문자만 허용되므로, 요청된 이름 `ClaudeCodeCLANG`은 `claudecodeclang`으로 씁니다.
  - 이미지 빌드: `docker build -t claudecodeclang docker/`
  - 실행: `docker run --rm -v "${PWD}:/work" -w /work claudecodeclang <명령>`
  - 도구 버전은 `docker/Dockerfile`에 고정하고, 버전을 바꿀 때는 이 문서와 함께 갱신합니다.
- 이미지에 고정된 버전 (`docker/run.ps1 versions`로 확인): Clang/LLVM 23.1.8, CMake 3.28.3, Ninja 1.11.1, Cppcheck 2.13.0, Lizard 1.26.1, CLOC 1.98, CBMC 5.95.1 (MiniSat 2.2.1), GoogleTest 1.14.0, Doxygen 1.9.8, Python 3.12.

### 4.1 실행 명령 (모두 Docker 안에서, Bash에서는 `docker/run.sh`)

| 목적 | 명령 |
|------|------|
| 테스트 + 커버리지 | `docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py <tdd\|unit\|integration\|system>` → `build/<kind>/report/summary.md` |
| 품질 게이트 (Cppcheck, Lizard, CLOC, 코딩 규칙·주석 항목) | `docker/run.ps1 python3 .claude/skills/aspice-sw-implementation/tools/quality_gate.py` → `build/quality/summary.md` |
| MC/DC 입력 생성 (CBMC) | `docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/cbmc_mcdc.py --function <함수> <소스.c> -I <dir>` → `build/cbmc/<함수>.txt` |
| API 문서 | `docker/run.ps1 doxygen` → `build/doxygen/html/index.html` |
| 품질 대시보드 (호스트 Python, 표준 라이브러리만) | `python tools/dashboard/dashboard.py [--refresh] [--open]` → `build/dashboard/SPRINT-nn/index.html` (`--refresh`는 위 테스트 4종과 품질 게이트를 Docker에서 다시 실행) |
| CI (Jenkins, 10분마다) | 저장소의 `Jenkinsfile`: 위 테스트 4종, 품질 게이트, 대시보드를 실행하고 JUnit, Warnings NG, HTML Publisher로 게시 (README 9장) |
| 컴포넌트 의존성 | `docker/run.ps1 python3 .claude/skills/aspice-sw-architecture/tools/check_dependencies.py src` |
| 테스트 등록 | `test/<kind>/CMakeLists.txt`에 `add_sw_test(NAME … SOURCES … TESTS … [FAKES …])` (`cmake/SwTest.cmake`) |

- Google Test는 C++ 프레임워크이므로 테스트 코드(`*.cpp`)에서 C 헤더를 `extern "C"`로 포함합니다. C 함수 의존성은 링크 단계에서 대체하는 fake 함수가 Google Mock 객체로 호출을 넘기는 방식으로 모킹합니다.

## 5. 식별자(ID) 규칙

| 대상 | 형식 | 예 |
|------|------|----|
| OEM 입력 요구 | OEM 문서의 ID 그대로 | `OEM-SR-001`, `OEM-FR-002` |
| SW 기능 요구사항 | `SWR-nnn` (OEM 문서 9장이 예고한 번호를 그대로 사용, DEC-012) | `SWR-003` |
| 품질 요구사항 (ISO 25010) | `NFR-Q-nnn` | `NFR-Q-001` |
| 제한사항 | `NFR-L-nnn` | `NFR-L-001` |
| 제약사항 | `NFR-C-nnn` | `NFR-C-001` |
| Use Case | `UC-nnn` | `UC-001` |
| SW 컴포넌트 | `COMP-<이름>` | `COMP-ArbiterCore` |
| 인터페이스 | `IF-<이름>` | `IF-InputValidator` |
| SW 모듈(유닛) | `MOD-<이름>` | `MOD-SpeedLock` |
| TDD 테스트 | `TDD-<모듈>-nnn` | `TDD-SpeedLock-001` |
| 단위 테스트 케이스 | `UT-<모듈>-nnn` | `UT-SpeedLock-001` |
| 통합 테스트 케이스 | `IT-nnn` | `IT-004` |
| 시스템 테스트 케이스 | `ST-nnn` | `ST-010` |
| 스프린트 | `SPRINT-nn` | `SPRINT-01` |
| 리뷰 기록 / 부적합 | `REV-nnn` / `REV-nnn-Fnn` | `REV-002-F03` |
| 프로젝트 결정 | `DEC-nnn` | `DEC-003` |
| OEM 질의 | `OQ-nnn` | `OQ-002` |

소스와 테스트 코드는 Doxygen 주석의 `@trace` 태그로 상위 ID를 가리킵니다(예: `@trace SWR-003, MOD-SpeedLock`). Doxyfile에 `ALIASES += "trace=@par Trace:^^"`를 넣습니다.

## 6. 폴더 구조

```
docs/00_project/            # SDP.md, decisions.md, oem_queries.md
docs/01_requirements ~ 06_sw_verification, docs/reviews, docs/traceability.md
src/<component>/            # 컴포넌트별 C 소스, 공개 인터페이스 *_if.h
src/common/Std_Types.h
test/tdd/  test/unit/  test/integration/  test/system/  test/fakes/
build/tdd/  build/unit/  build/integration/  build/system/  build/quality/  build/dashboard/   # 결과·커버리지·대시보드 (git 제외)
sim/web/                    # Web 시뮬레이터 Python 래퍼 (스프린트 3)
tools/dashboard/             # 테스트·정적 분석 품질 대시보드 (Python, 테스트: test_dashboard.py)
tools/ci/  Jenkinsfile       # Jenkins CI 파이프라인과 보고서 변환 (JUnit, Warnings NG)
docker/Dockerfile  Doxyfile
Confirm.md  PROMPT.md
```

## 7. 작업 규칙

- 사용자 프롬프트마다 `PROMPT.md`의 "## 기록" 아래에 `### <날짜> · <주제>` 항목을 추가하고, **프롬프트:**(원문)와 **답변 요약:**(한국어)을 적습니다.
- 사용자에게는 한국어로 말합니다.
