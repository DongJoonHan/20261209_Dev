# SWE.3 소스 코드 체크리스트

대상: `src/**/*.c`, `src/**/*.h`, `test/tdd/`. 기준: `CLAUDE.md` 1.5(구현 원칙), 2장(소스코드 품질 기준).

먼저 도구를 실행하고 결과를 리뷰 기록에 붙인다 (Docker 이미지 `claudecodeclang`):
```
docker/run.ps1 python3 .claude/skills/aspice-sw-implementation/tools/quality_gate.py
docker/run.ps1 python3 .claude/skills/aspice-sw-architecture/tools/check_dependencies.py src
docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py tdd
```

| ID | 점검 항목 | 근거 | 점검 방법 | 심각도 기본값 |
|----|-----------|------|-----------|---------------|
| CODE-01 | Cppcheck 기본 룰 위반이 0이고, `--suppress`·억제 파일·인라인 억제(`cppcheck-suppress`)가 없는가? | CLAUDE.md 2.2 | 도구 (`quality_gate.py` 1번) | Major |
| CODE-02 | 모든 함수가 `CLAUDE.md` 2.3의 Lizard 기준(함수 길이, 순환 복잡도)을 만족하는가? | CLAUDE.md 2.3 | 도구 (`quality_gate.py` 2번) | Major |
| CODE-03 | 파일별 CLOC 주석률이 `CLAUDE.md` 2.4 기준 이상인가? | CLAUDE.md 2.4 | 도구 (`quality_gate.py` 3번) | Major |
| CODE-04 | 코딩 규칙 CR-02~CR-04 위반이 0인가? (void 리턴, 단일 리턴, 중첩·매개변수, 동적 메모리·goto·재귀) | CLAUDE.md 2.5 | 도구 (`quality_gate.py` 4번) | Major |
| CODE-05 | 모든 함수 주석에 `@par Complexity`, `@author <AI 모델>`, `@date`, `@par Review`가 있는가(DOC-01)? | CLAUDE.md 2.4 | 도구 (`quality_gate.py` 4번) | Major |
| CODE-06 | `@par Review`가 `완료`인 함수는 `Confirm.md`에 사용자 확인 기록이 있는가? AI가 스스로 `완료`로 표시하지 않았는가? | CLAUDE.md 2.4 | 문서 | Major |
| CODE-07 | `@author`가 실제 작성 모델을 가리키고, 크게 수정된 함수는 `@date` 갱신과 `@par Review` `미완료` 복귀가 되었는가? | CLAUDE.md 2.4 | 표본 | Minor |
| CODE-08 | `-Wall -Wextra -Wpedantic -Werror` 빌드 경고가 0인가? | CLAUDE.md 2.5 CR-01 | 도구 (`run_tests.py` 빌드 로그) | Major |
| CODE-09 | 마땅한 리턴값이 없는 함수가 `Std_ReturnType`으로 정상 실행 여부를 리턴하고, 호출자가 그 값을 확인하는가? | CLAUDE.md 1.5 | 표본 | Major |
| CODE-10 | 시간 복잡도가 요구사항을 만족하는 범위에서 최적이고, 더 낮출 수 없는 경우 근거가 `@par Complexity`에 있는가? | CLAUDE.md 1.5 | 표본 | Major |
| CODE-11 | `check_dependencies.py` 위반이 0인가(컴포넌트 간 `*_if.h`로만 통신)? | 아키텍처 원칙 | 도구 | Major |
| CODE-12 | 구현이 상세 설계와 일치하는가(함수 목록, 원형, 알고리즘, 경계 조건)? 설계에 없는 동작이 없는가? | SWE.3 BP3, BP4 | 표본 (모듈마다 함수 최소 2개) | Major |
| CODE-13 | TDD로 구현되었는가: 모든 함수에 `test/tdd/` 테스트가 있고 통과하며, 결과·커버리지가 `build/tdd/`에 단위 테스트와 **분리되어** 있는가? | CLAUDE.md 1.5 | 도구 + 문서 | Major |
| CODE-14 | 고정 폭 정수형·`bool` 사용, 매직 넘버 없음, 전역 상태는 파일 범위 `static`만인가? | CLAUDE.md 2.5 CR-05, CR-06 | 표본 | Minor |
| CODE-15 | 포인터 NULL 검사와 범위 밖 입력 처리가 설계의 오류 처리대로 구현되었는가? | SWE.3 BP3 | 표본 | Major |
| CODE-16 | 클린코드: 의도가 드러나는 이름, 함수 하나에 한 가지 일, 중복 없음, 숨은 부작용 없음 | 클린코드 원칙 | 표본 | Minor |
| CODE-17 | 함수마다 `@trace`가 있고 `docs/traceability.md` "함수 (파일)" 열과 일치하는가? | SWE.3 BP4 | 표본 | Minor |
