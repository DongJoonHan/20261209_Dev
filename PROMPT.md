# PROMPT 기록

사용자 프롬프트와 Claude 답변 요약을 시간순으로 남깁니다.

## 이전 기록 (기록 시작 전)

### 2026-12-11 · 저장소 클론
- **프롬프트:** https://github.com/DongJoonHan/20261209_Dev.git 클론해
- **답변 요약:** PC에 Git이 설치되어 있지 않아 클론하지 못함. winget으로 Git을 설치한 뒤 클론하는 방법과 ZIP으로 받는 방법을 제시하고, Git 설치를 추천함.

### 2026-12-11 · Git 설치 후 클론
- **프롬프트:** 1번으로 진행해
- **답변 요약:** winget으로 Git 2.56.1을 설치하고 `D:\Childlock\20261209_Dev`에 클론함. 원격 저장소가 비어 있어 `.git` 폴더만 생김. 현재 세션의 PATH에는 git이 아직 없어서 터미널을 새로 열어야 한다고 안내함.

## 기록

### 2026-12-11 · 프롬프트 기록 요청
- **프롬프트:** 지금부터 내가 작성한 프롬프트와 네 답변의 요약본을 PROMPT.md에 남겨놔
- **답변 요약:** 저장소 루트에 `PROMPT.md`를 만들고, 앞선 두 대화도 참고용으로 함께 기록함. 이후 프롬프트마다 이 파일에 항목을 추가하기로 함.

### 2026-12-11 · Claude 프로젝트 구성
- **프롬프트:** 이 프로젝트를 Cluade 프로젝트로 만들어줘. 스킬 복사할거니까 skill 폴더까지 만들어줘.
- **답변 요약:** 저장소 루트에 프로젝트 안내와 작업 규칙(PROMPT.md 기록, 요청 시에만 커밋)을 담은 `CLAUDE.md`를 만듦. 스킬을 넣을 `.claude/skills/` 폴더를 만들고, 빈 폴더도 git에 남도록 `.gitkeep`을 넣음. 스킬은 `.claude/skills/<스킬이름>/SKILL.md` 형태로 복사하면 된다고 안내함.

### 2026-12-11 · superpowers TDD 스킬 설치
- **프롬프트:** superpowers 의 TDD 스킬 설치해줘. 프로젝트 설치해줘.
- **답변 요약:** obra/superpowers 저장소(커밋 22f0b46)에서 `test-driven-development` 스킬을 받아 내용을 확인함(스크립트 없이 문서만 있음). 이를 `.claude/skills/test-driven-development/`에 설치함: `SKILL.md`, `writing-good-tests.md`, 그리고 MIT 라이선스 고지를 위한 `LICENSE`. 새 세션부터 인식된다고 안내함.

### 2026-12-11 · A-SPICE 기반 개발 스킬 7종 생성
- **프롬프트:** A-SPICE 기반 스킬 생성 요청 (요구사항 분석 / SW 아키텍처 설계 / SW 상세 설계 / SW 구현 원칙 / SW 단위 테스트 / 통합 테스트 / 리뷰). 세부 요구: 기능·비기능 분리, Usecase 다이어그램·명세, ISO 25010, 양방향 추적성, 인터페이스 전용 통신·SOLID, 모듈 인터페이스·클린코드·SRP, TDD·단일 리턴·Doxygen·주석 비율, 커버리지 100%·쓰레기 테스트 금지·BVA/EP·MC/DC는 스킬 내 LLVM 사용, 인터페이스 중심 통합 테스트, A-SPICE 체크리스트 기반 리뷰.
- **질의 및 결정:** OEM 문서는 Python 3.12 PC/SIL이지만 LLVM MC/DC는 C/C++ 전용이라 언어를 질문 → **C 전용**. LLVM 포함 방식 → **설치 스크립트를 스킬에 포함**(바이너리는 git 제외). 목표 값 → **ASIL B 수준**(단위 문장·분기·MC/DC 100%, 통합 인터페이스 100%, 주석 30%, 복잡도 10, 함수 50줄).
- **답변 요약:** `.claude/skills/`에 aspice-requirements-analysis, aspice-sw-architecture, aspice-sw-detailed-design, aspice-sw-implementation, aspice-sw-unit-test, aspice-sw-integration-test, aspice-review 7개 스킬을 만듦(템플릿, 체크리스트 7종 포함). `CLAUDE.md`에 프로세스 표, ID 규칙, 소스코드 품질 기준 QC-01~14, 테스트 목표를 정의함. 도구 4개를 만들고 시험함: `setup_toolchain.ps1`(llvm-mingw LLVM 23.1.7 + Unity v2.7.0, SHA-256 고정, 설치 완료), `run_coverage.py`(문장·분기·MC/DC·함수 커버리지와 미달 지점 출력), `quality_check.py`(QC-03~10 자동 검사), `check_dependencies.py`(컴포넌트 간 인터페이스 전용 include, 순환 검사). 템플릿 모듈과 테스트로 MC/DC 100% 달성을 확인함. 커밋은 하지 않음.

### 2026-12-11 · 커밋과 push
- **프롬프트:** 커밋하고 push해줘
- **답변 요약:** git 사용자 정보가 없어 사용자가 직접 설정함. 원격 저장소가 공개 상태이고 OEM 요구사항 문서에 외부 공개 제한 문구가 있어 포함 여부를 질문함 → 제외하기로 결정. `.gitignore`에 `OEM_Req/`를 추가하고 나머지를 main에 커밋한 뒤 push함.

### 2026-12-11 · 리뷰어 서브에이전트 생성
- **프롬프트:** 다음 서브에이전트를 생성해줘 — 리뷰어 서브에이전트. review 스킬을 사용한다. 분석, 아키텍처 설계, 상세 설계, 구현의 각 단계가 완료되면 리뷰어 서브에이전트가 산출물 품질을 검토하고, 리뷰 부적합 사항이 모두 조치 완료되어야 각 단계가 종료된다.
- **답변 요약:** `.claude/agents/aspice-reviewer.md`를 만듦(`aspice-review` 스킬 사용, 단계별 체크리스트와 도구 실행, 리뷰 기록만 작성하고 산출물은 고치지 않음, 재확인 리뷰 지원, "단계 종료 가능" 판정 포함). `CLAUDE.md`에 "단계 종료 게이트"(리뷰 → 조치 → 재확인 반복, 열린 Major·Minor 0이어야 종료)를 추가하고, 4개 단계 스킬과 `aspice-review`의 리뷰 절을 이 게이트에 맞게 고침. 이 변경은 아직 커밋하지 않음.

### 2026-12-11 · 리뷰어 서브에이전트 모델 지정
- **프롬프트:** review 서브에이전트는 Sonnet 4.6 으로 설정해줘.
- **답변 요약:** `aspice-reviewer.md` 머리말에 `model: claude-sonnet-4-6`을 추가함. 새 세션부터 적용됨. push는 아직 브라우저 GitHub 인증 대기 중이라고 안내함.

### 2026-12-11 · 응답 언어 지정
- **프롬프트:** 앞으로 한국어로 나한테 얘기해
- **답변 요약:** 작업 중 진행 안내까지 포함해 모든 응답을 한국어로 하기로 하고, 다음 세션에도 이어지도록 메모리에 저장함.
