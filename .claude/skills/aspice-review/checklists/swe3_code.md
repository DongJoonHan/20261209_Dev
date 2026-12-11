# SWE.3 소스 코드 체크리스트

대상: `src/**/*.c`, `src/**/*.h`. 기준: `CLAUDE.md` 소스코드 품질 기준 QC-01~QC-14.

먼저 도구를 실행하고 결과를 리뷰 기록에 붙인다:
```
python .claude/skills/aspice-sw-implementation/tools/quality_check.py src --json build/quality.json
python .claude/skills/aspice-sw-architecture/tools/check_dependencies.py src
```

| ID | 점검 항목 | 근거 | 점검 방법 | 심각도 기본값 |
|----|-----------|------|-----------|---------------|
| CODE-01 | `-std=c11 -Wall -Wextra -Wpedantic -Werror`로 경고 0건 빌드되는가? | QC-02 | 도구 (`run_coverage.py --werror` 빌드 로그) | Major |
| CODE-02 | `quality_check.py` 위반이 0인가? (QC-03~QC-10: 복잡도, 길이, 중첩, 매개변수, void 리턴, 단일 리턴, 주석 비율, 동적 메모리·goto·재귀) | QC-03~QC-10 | 도구 | Major |
| CODE-03 | 마땅한 리턴값이 없는 함수가 `Std_ReturnType`(또는 모듈 열거형)으로 정상 실행 여부를 리턴하고, 호출자가 그 리턴값을 확인하는가? | QC-07 | 표본 | Major |
| CODE-04 | `check_dependencies.py` 위반이 0인가(인터페이스 전용 통신)? | 아키텍처 원칙 | 도구 | Major |
| CODE-05 | 구현이 상세 설계와 일치하는가(함수 목록, 원형, 알고리즘, 경계 조건)? 설계에 없는 동작이 없는가? | SWE.3 BP3, BP4 | 표본 (모듈마다 함수 최소 2개) | Major |
| CODE-06 | 모든 파일과 함수에 Doxygen 주석(`@file`, `@brief`, `@param[in/out]`, `@return` 값별 의미, `@trace`)이 있는가? | QC-13 | 문서 | Minor |
| CODE-07 | 주석이 "무엇"이 아니라 "왜"(요구사항 근거, 경계 출처, 안전 이유)를 설명하는가? 비율을 채우려는 무의미한 주석이 없는가? | QC-09 취지 | 표본 | Minor |
| CODE-08 | MISRA C:2012 주요 규칙: 모든 제어문 본문 중괄호, `switch`의 `default`, 명시적 형 변환, 부호 혼합 연산 없음, 상수 `u` 접미사, 원형·정의 일치 | QC-01 | 표본 (필요 시 `clang-tidy`) | Major |
| CODE-09 | 고정 폭 정수형과 `bool`만 쓰고 매직 넘버가 없는가? | QC-11 | 문서 | Minor |
| CODE-10 | 전역 상태가 파일 범위 `static`뿐이고 다른 컴포넌트 데이터에 직접 접근하지 않는가? | QC-12 | 문서 | Major |
| CODE-11 | 클린코드: 의도가 드러나는 이름, 함수 하나에 한 가지 일, 중복 없음, 숨은 부작용 없음 | QC-14 | 표본 | Minor |
| CODE-12 | 포인터 인자 NULL 검사와 범위 밖 입력 처리가 설계의 오류 처리대로 구현되었는가? | SWE.3 BP3 | 표본 | Major |
| CODE-13 | TDD 흔적: 구현된 모든 함수에 대응하는 단위 테스트가 있고 통과하는가? | 프로젝트 규칙 (TDD) | 도구 (`run_coverage.py`) | Major |
| CODE-14 | 함수마다 `@trace`가 있고 `docs/traceability.md` "함수 (파일)" 열과 일치하는가? | SWE.3 BP4 | 표본 | Minor |
