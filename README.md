# 전자식 차일드락 제어 SW

> [!IMPORTANT]
> **상업적 이용을 금지합니다.** 개인 학습이나 연구 등 비상업적 이용에도 한동준의 사전 서면 허락이 필요합니다.
> [이용 조건과 예외](LICENSE)를 확인한 뒤 [GitHub 프로필](https://github.com/DongJoonHan)에 기재된 이메일로 허락을 신청하세요.
>
> **Commercial use is prohibited.** Noncommercial use requires prior written permission from DongJoon Han.
> See the [terms and exceptions](LICENSE) and email the address on [his GitHub profile](https://github.com/DongJoonHan) to request permission.

차량 뒷좌석 도어의 전자식 차일드락을 제어하는 SW입니다. **A-SPICE 4.0 SW 개발 프로세스(SWE.1~SWE.6)**에 따라 **Agile 스프린트**로 개발하며, 안전 관련 컴포넌트는 **ISO 26262 ASIL B**를 기준으로 합니다. 구현 언어는 **C11**입니다.

> 상위 입력인 OEM 요구사항 사양서(`OEM_Req/`)는 외부 공개가 제한된 문서라 저장소에 포함하지 않습니다.
> 프로젝트 규칙(절차, 품질 기준, 브랜치 전략, ID 규칙)의 기준 문서는 [`CLAUDE.md`](CLAUDE.md)입니다.

## 구성도
<img width="433" height="978" alt="image" src="https://github.com/user-attachments/assets/d394a24d-807d-4cfb-aecc-6b328808e530" />


## 목차

1. [SW 개요](#1-sw-개요)
2. [개발 프로세스와 산출물](#2-개발-프로세스와-산출물)
3. [폴더 구조](#3-폴더-구조)
4. [개발 환경 준비](#4-개발-환경-준비)
5. [빌드·테스트·분석 실행](#5-빌드테스트분석-실행)
6. [품질 대시보드](#6-품질-대시보드)
7. [품질 기준](#7-품질-기준)
8. [브랜치 전략과 진행 상황](#8-브랜치-전략과-진행-상황)
9. [Jenkins CI](#9-jenkins-ci)

---

## 1. SW 개요

평가 주기(20 ms)마다 차량 입력 스냅샷과 운전자 명령을 받아 좌·우 도어의 잠금 상태(`LOCK`/`RELEASE`)를 결정합니다. 결정에는 이유 코드, SW 상태, 입력 유효성, 명령 처리 결과가 함께 나옵니다.

| 컴포넌트 | 역할 | 안전 등급 |
|----------|------|-----------|
| `COMP-ChildLock` (`src/childlock/`) | 외부 인터페이스(파사드): 초기화, 평가 주기 실행 | ASIL B |
| `COMP-InputValidator` (`src/input_validator/`) | 필드 형식·범위 검사, 스냅샷 시각과 신선도(200 ms) 판정 | ASIL B |
| `COMP-Arbiter` (`src/arbiter/`) | 우선순위 규칙 표로 도어별 결정, 상태 결정 | ASIL B |
| `COMP-DecisionLog` (`src/decision_log/`) | 결정 이력 저장 (스프린트 3) | QM |

- 데이터는 ChildLock → InputValidator → Arbiter 한 방향으로만 흐릅니다. 컴포넌트는 `*_if.h` 인터페이스로만 통신합니다.
- 입력이 이상하면(무효, 오래됨) 출력을 바꾸지 않고 유지합니다(페일 세이프).
- 상세 내용: 요구사항 [`SRS.md`](docs/01_requirements/SRS.md), 아키텍처 [`SWA.md`](docs/02_architecture/SWA.md), 상세 설계 [`docs/03_detailed_design/`](docs/03_detailed_design/)

## 2. 개발 프로세스와 산출물

하나의 스프린트에서 아래 8단계를 수행하고, 스프린트를 반복하며 기능을 늘립니다.

| 순서 | 단계 | A-SPICE | 산출물 |
|:---:|------|---------|--------|
| 1 | 요구사항 분석 | SWE.1 | [`docs/01_requirements/`](docs/01_requirements/) (SRS, Use Case) |
| 2 | SW 아키텍처 설계 | SWE.2 | [`docs/02_architecture/`](docs/02_architecture/) |
| 3 | SW 상세 설계 | SWE.3 | [`docs/03_detailed_design/`](docs/03_detailed_design/) |
| 4 | 구현 (TDD) | SWE.3 | `src/`, `test/tdd/` |
| 5 | 단위 테스트 | SWE.4 | `test/unit/`, [`docs/04_unit_test/`](docs/04_unit_test/) |
| 6 | 통합 테스트 | SWE.5 | `test/integration/`, [`docs/05_integration_test/`](docs/05_integration_test/) |
| 7 | SW 검증(시스템 테스트) | SWE.6 | `test/system/`, [`docs/06_sw_verification/`](docs/06_sw_verification/) |
| 8 | 스프린트 확인 | – | [`Confirm.md`](Confirm.md), 품질 대시보드 |

- 요구사항부터 테스트까지의 양방향 추적성: [`docs/traceability.md`](docs/traceability.md)
- 개발 계획과 스프린트 범위: [`docs/00_project/SDP.md`](docs/00_project/SDP.md)
- 프로젝트 결정과 OEM 질의: [`decisions.md`](docs/00_project/decisions.md), [`oem_queries.md`](docs/00_project/oem_queries.md)
- 리뷰 기록: [`docs/reviews/`](docs/reviews/)

## 3. 폴더 구조

```
src/<component>/        C 소스와 공개 인터페이스 (*_if.h), src/common/ 공통 타입
test/tdd/               TDD 테스트 (단위 테스트와 분리 측정)
test/unit/              단위 테스트 (Google Test / Google Mock)
test/integration/       통합 테스트
test/system/            시스템 테스트 (SWE.6)
test/fakes/ test/support/   테스트용 fake, 입력 생성 도우미
docs/                   A-SPICE 산출물 (00_project ~ 06_sw_verification, reviews, traceability.md)
tools/dashboard/        품질 대시보드 (Python)
tools/ci/               Jenkins 보고서 변환 (JUnit, Warnings NG)
Jenkinsfile             Jenkins 파이프라인 (10분마다 실행)
cmake/  CMakeLists.txt  빌드 설정 (add_sw_test)
docker/                 빌드 환경 이미지 (Dockerfile, run.sh, run.ps1)
.claude/                작업 스킬, 리뷰어 에이전트, Hook
build/                  테스트 결과, 커버리지, 분석 로그, 대시보드 (git 제외)
```

## 4. 개발 환경 준비

빌드, 테스트, 분석은 모두 Docker 이미지 `claudecodeclang` 안에서 실행합니다. 호스트에는 다음만 있으면 됩니다.

| 도구 | 용도 |
|------|------|
| Docker | 빌드·테스트·분석 실행 |
| Python 3.12 | 품질 대시보드 (표준 라이브러리만 사용, 추가 설치 없음) |
| Git | 소스 관리 |

이미지에 고정된 도구: Clang/LLVM 23.1.8, CMake 3.28.3, Ninja 1.11.1, Google Test 1.14.0, Cppcheck 2.13.0, Lizard 1.26.1, CLOC 1.98, CBMC 5.95.1, Doxygen 1.9.8, Python 3.12.

```bash
# 1회: 이미지 빌드
docker build -t claudecodeclang docker/

# 도구 버전 확인
docker/run.sh versions          # Git Bash / Linux / macOS
docker/run.ps1 versions         # PowerShell
```

`docker/run.sh`(또는 `run.ps1`)는 저장소를 컨테이너의 `/work`에 연결해 명령을 실행합니다.

## 5. 빌드·테스트·분석 실행

저장소 최상위에서 실행합니다. 아래는 Bash 기준이며, PowerShell에서는 `docker/run.sh` 대신 `docker/run.ps1`을 씁니다.

| 목적 | 명령 | 결과 |
|------|------|------|
| 테스트 + 커버리지 | `docker/run.sh python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py <tdd\|unit\|integration\|system>` | `build/<kind>/report/summary.md`, `html/` |
| 시스템 테스트 (스프린트 범위로 요구사항 커버리지 판정) | `docker/run.sh python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py system --scope docs/06_sw_verification/scope_SPRINT-01.txt` | `build/system/report/summary.md` |
| 품질 게이트 (Cppcheck, Lizard, CLOC, 코딩 규칙) | `docker/run.sh python3 .claude/skills/aspice-sw-implementation/tools/quality_gate.py` | `build/quality/summary.md` |
| 컴포넌트 의존성 검사 | `docker/run.sh python3 .claude/skills/aspice-sw-architecture/tools/check_dependencies.py src` | 콘솔 |
| API 문서 | `docker/run.sh doxygen` | `build/doxygen/html/index.html` |
| 품질 대시보드 | `python tools/dashboard/dashboard.py --refresh --open` | `build/dashboard/SPRINT-nn/index.html` |

- 각 도구는 목표를 만족하면 종료 코드 0을 돌려줍니다.
- 테스트를 추가하려면 `test/<kind>/CMakeLists.txt`에 `add_sw_test(NAME … SOURCES … TESTS … [FAKES …] [INCLUDES …])`로 등록합니다. `SOURCES`만 커버리지 계측 대상입니다.

## 6. 품질 대시보드

테스트와 정적 분석 결과를 한 화면에서 목표와 비교해 보여 주는 웹 대시보드입니다(`tools/dashboard/`).

### 6.1 화면 구성

| 페이지 | 내용 |
|--------|------|
| 개요 (`index.html`) | **맨 위에 목표 11개의 달성 여부**(아이콘과 문구로 달성·미달·데이터 없음 표시), TDD·단위·통합·시스템 테스트의 성공률과 커버리지(라인·브랜치·함수·MC/DC)를 **한 그래프**로 비교, 항목별 요약 카드 |
| TDD / 단위 / 통합 / 시스템 | 수준별 그래프, **테스트 파일별 결과 표**, **소스 파일별·커버리지 대상별 표**, 전체 테스트 케이스 목록(실패 메시지 포함), llvm-cov 상세 리포트 링크. 시스템은 요구사항 커버리지도 표시 |
| Cppcheck | 위반 수, **전체 소스 파일별 결과 표**, 위반 목록(위치, 심각도, 룰, 내용) |
| Lizard | 함수 길이와 순환 복잡도 산점도(한도 50라인, CCN 10을 기준선으로 표시), **전체 함수 표** |
| CLOC | 파일별 주석률 그래프(기준 20%), **전체 파일 주석률 표** |

목표 11개는 다음과 같습니다(기준: `CLAUDE.md` 1.2, 2.1~2.4).

| 구분 | 목표 |
|------|------|
| 테스트 (7개) | TDD·단위·통합·시스템 성공률 100%, 단위 MC/DC 100%, 통합 함수 커버리지 100%, 요구사항 커버리지 100% |
| 정적 분석·메트릭·주석 (4개) | Cppcheck 위반 0건, 순환 복잡도(CCN ≤ 10) 위반 0건, 함수 길이(≤ 50라인) 위반 0건, 모든 파일 주석률 20% 이상 |

특징:
- 정적 HTML5 페이지로, 외부 라이브러리나 CDN 없이 오프라인에서 열립니다. 차트는 SVG로 직접 그립니다.
- 웹 표준과 접근성: `lang="ko"`, 시맨틱 마크업, 표 캡션, 차트 요소의 접근성 이름, 키보드 초점으로 보는 툴팁을 지원합니다. 상태는 색만으로 구분하지 않고 아이콘과 문구를 함께 씁니다.
- 라이트/다크 모드(OS 설정 따름), 인쇄 스타일, 표 머리글을 눌러 정렬할 수 있습니다.

### 6.2 실행 방법

```bash
# build/에 이미 있는 결과로 대시보드만 만들기 (수 초)
python tools/dashboard/dashboard.py

# 모든 테스트(TDD, 단위, 통합, 시스템)와 품질 게이트를 Docker에서 다시 실행한 뒤 만들고 브라우저로 열기
python tools/dashboard/dashboard.py --refresh --open
```

| 옵션 | 설명 |
|------|------|
| `--sprint SPRINT-nn` | 표시할 스프린트 이름. 생략하면 브랜치 이름(`feature/sprint-nn-*`)에서 정합니다. |
| `--refresh` | `run_tests.py`(4종)와 `quality_gate.py`를 Docker 이미지 `claudecodeclang`에서 다시 실행합니다. 시스템 테스트는 `docs/06_sw_verification/scope_<스프린트>.txt`가 있으면 그 범위로 판정합니다. |
| `--out DIR` | 출력 폴더. 기본값은 `build/dashboard/<스프린트>/`입니다. |
| `--open` | 만든 `index.html`을 기본 브라우저로 엽니다. |

- 종료 코드: 0 = 목표 모두 달성, 1 = 미달이거나 데이터 없는 지표가 있음, 2 = `--refresh` 중 도구 실행 실패
- 콘솔에도 지표별 `OK / FAIL / N/A` 요약이 출력됩니다.
- 결과 파일은 `build/dashboard/SPRINT-nn/`에 생기며 git에 포함되지 않습니다. 브라우저에서 `index.html`을 직접 열어도 됩니다.

### 6.3 입력 데이터

| 파일 | 만드는 도구 |
|------|-------------|
| `build/<kind>/results/*.xml` (Google Test JUnit XML) | `run_tests.py` |
| `build/<kind>/report/coverage.json` (llvm-cov 파일별 요약) | `run_tests.py` |
| `build/system/report/summary.md` (요구사항 커버리지) | `run_tests.py system` |
| `build/quality/cppcheck.txt` | `quality_gate.py` |
| `build/quality/lizard_functions.csv` (전체 함수) | `quality_gate.py` |
| `build/quality/cloc.json` (파일별) | `quality_gate.py` |

결과가 없는 항목은 "데이터 없음"으로 표시되고 목표 미달로 집계됩니다.

### 6.4 스프린트 종료 시 자동 실행

1. **스프린트 확인 요청 시**: 7단계를 마친 뒤 `dashboard.py --refresh --open`으로 전체를 다시 실행하고 대시보드를 열어 확인을 요청합니다(`CLAUDE.md` 1.4).
2. **스프린트 확인 기록 시**: `Confirm.md`에 `## SPRINT-nn 확인` 기록이 추가되면 Claude Code Hook(`.claude/hooks/sprint_dashboard.py`, `PostToolUse`)이 그 스프린트의 대시보드를 만들어 엽니다. 스프린트마다 한 번만 열립니다.

### 6.5 대시보드 자체 테스트

```bash
python -m unittest discover -s tools/dashboard -v
```

파서(JUnit XML, llvm-cov, Cppcheck, Lizard, CLOC), 목표 판정(달성, 미달, 데이터 없음), 생성 HTML의 구조(문서 형식, 태그 짝, 중복 id, 차트 접근성 이름, 외부 자원 없음)를 검사합니다.

### 6.6 파일 구성

| 파일 | 역할 |
|------|------|
| `tools/dashboard/dashboard.py` | 실행 진입점(옵션 처리, 재실행, 출력, 브라우저 열기) |
| `tools/dashboard/collect.py` | 결과 파일 수집·파싱, 목표값과 달성 판정 |
| `tools/dashboard/render.py` | HTML 페이지와 SVG 차트 생성 |
| `tools/dashboard/static/` | `style.css`, `app.js`(툴팁, 표 정렬) |
| `tools/dashboard/test_dashboard.py` | 테스트 |

목표값을 바꾸려면 `CLAUDE.md`의 기준을 먼저 바꾸고 `collect.py` 상단 상수를 맞춥니다.

## 7. 품질 기준

`src/`의 모든 C 코드에 예외 없이 적용합니다. 상세 기준은 `CLAUDE.md` 2장에 있습니다.

| 항목 | 기준 |
|------|------|
| 컴파일 | `-std=c11 -Wall -Wextra -Wpedantic -Werror` 경고 0건 |
| 정적 분석 | Cppcheck 기본 룰 100%, 억제 금지 |
| 메트릭 | 함수 길이 50라인 이하, 순환 복잡도 10 이하 (Lizard) |
| 주석 | Doxygen 형식, 파일별 주석률 20% 이상 (CLOC), 함수마다 작성 모델·일자·리뷰 상태 |
| 코딩 규칙 | 모든 함수 리턴값, `return` 한 번, 동적 메모리·`goto`·재귀 금지 등 (CR-01~06) |
| 단위 테스트 | MC/DC 100%, 성공률 100% |
| 통합 테스트 | 함수 커버리지 100%, 성공률 100% |
| 시스템 테스트 | 요구사항 커버리지 100% |

## 8. 브랜치 전략과 진행 상황

Gitflow를 따릅니다. `main`과 `develop`에는 직접 커밋하지 않고, 스프린트 브랜치 `feature/sprint-nn-<주제>`는 사용자 확인(`Confirm.md`) 뒤에 Pull Request로 `develop`에 병합합니다.

| 스프린트 | 브랜치 | 범위 | 상태 |
|----------|--------|------|------|
| SPRINT-00 | `feature/sprint-00-setup` | 개발 계획, 결정 기록, 환경 | 완료 (병합 대기) |
| SPRINT-01 | `feature/sprint-01-basic-control` | 입력 검증·신선도, 시동, 운전자 명령, 차속 자동 잠금 (SWR 15개 + NFR 2개) | 사용자 승인 (2026-12-11, `Confirm.md`), develop 병합 대기 |
| SPRINT-02 | – | 충돌·접근 위험·화재 등 안전 우선순위 | 예정 |
| SPRINT-03 | – | 상태·이력 조회, Web 시뮬레이터, 전체 SW 검증 | 예정 |

## 9. Jenkins CI

이 PC의 Docker에서 실행되는 Jenkins(`http://localhost:8080`)가 저장소의 [`Jenkinsfile`](Jenkinsfile)에 따라 **10분마다** 빌드, 테스트, 정적 분석, 대시보드 생성을 실행합니다.

### 9.1 파이프라인

| 단계 | 내용 |
|------|------|
| Prepare | 빌드 이미지 `claudecodeclang` 확인, 이전 결과 삭제 |
| TDD / Unit / Integration / System | `run_tests.py <kind>` (시스템은 가장 최근 스프린트 범위 `scope_SPRINT-nn.txt`로 판정) |
| Quality gate | `quality_gate.py` (Cppcheck, Lizard, CLOC, 코딩 규칙) |
| Tool self-tests | 대시보드와 CI 변환 도구의 단위 테스트 |
| post (항상) | `tools/ci/ci_reports.py`로 보고서 변환, `dashboard.py`로 대시보드 생성, Jenkins에 게시 |

- 모든 명령은 Jenkins 컨테이너가 호스트 Docker 소켓으로 띄운 `claudecodeclang` 컨테이너에서 실행됩니다. 이때 `--volumes-from jenkins`로 같은 작업 공간을 씁니다.
- 빌드 결과: 모든 목표 달성 = SUCCESS(파랑), 테스트 실패나 목표 미달·위반 = UNSTABLE(노랑), 빌드·도구 오류 = FAILURE(빨강)

### 9.2 Jenkins에서 보는 결과

| 화면 (빌드 페이지 왼쪽 메뉴) | 플러그인 | 내용 |
|------------------------------|----------|------|
| **품질 대시보드** | HTML Publisher | 6장의 대시보드 전체 (llvm-cov 상세 리포트 포함). 작업 페이지의 링크는 마지막 빌드의 대시보드를 엽니다 |
| Test Result / Test Result Trend | JUnit | TDD·단위·통합·시스템 테스트 전체. 패키지 이름이 수준(`tdd`, `unit`, `integration`, `system`)입니다 |
| CppCheck Warnings | Warnings NG | Cppcheck 위반 (`build/quality/cppcheck.xml`) |
| Lizard | Warnings NG | 순환 복잡도 10 초과, 함수 길이 50라인 초과 함수 |
| CLOC 주석률 | Warnings NG | 주석률 20% 미만 파일 |
| 코딩 규칙 | Warnings NG | CR-02~04, DOC-01 위반 |

Warnings NG의 각 도구는 위반이 1건이라도 있으면 빌드를 UNSTABLE로 표시합니다. 빌드마다 `summary.md`, `build/quality/`, `build/ci/`를 아티팩트로 보관합니다.

### 9.3 Jenkins 구성

Jenkins 설정은 저장소 밖 `D:\Childlock\jenkins`에 있습니다. 관리자 계정이 든 `.env` 파일이 있어 저장소에 넣지 않습니다.

| 파일 | 내용 |
|------|------|
| `Dockerfile` | `jenkins/jenkins:lts-jdk21` + Docker CLI, 플러그인 설치, 대시보드용 CSP 설정(자체 스크립트·스타일만 허용) |
| `plugins.txt` | Pipeline, Git, JUnit, Warnings NG, HTML Publisher, Job DSL, JCasC 등 |
| `compose.yaml` | 컨테이너 `jenkins`, 포트 8080, 볼륨 `jenkins_home`, 호스트 Docker 소켓 연결 |
| `casc.yaml` | JCasC: 보안, 관리자 계정, Multibranch 작업 `20261209_Dev` 정의 (Job DSL) |

- 작업 `20261209_Dev`는 GitHub 저장소의 `develop`, `feature/*` 브랜치 중 Jenkinsfile이 있는 브랜치를 자동으로 찾아 빌드합니다. 브랜치 검색과 빌드 모두 10분 간격입니다.
- Jenkins 설정을 바꾼 뒤 다시 적용하는 명령:
  ```bash
  cd D:/Childlock/jenkins
  docker compose up -d --build
  ```
- 빌드 이미지 `claudecodeclang`은 호스트에 있어야 합니다(4장).

