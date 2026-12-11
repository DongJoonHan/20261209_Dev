---
name: aspice-sw-implementation
description: A-SPICE SWE.3 SW 구현(유닛 구현). 상세 설계서(SWD)를 바탕으로 C11 소스를 TDD(실패 테스트 → 최소 구현 → 리팩터링)로 작성한다. TDD 테스트는 Google Test로 test/tdd/에 두고 결과·커버리지를 단위 테스트와 분리해 build/tdd/에 낸다. 모든 함수는 값을 리턴하고 리턴은 끝에서 한 번, 시간 복잡도는 최적으로 하며, Cppcheck 기본 룰 100%, Lizard(함수 50라인·복잡도 10 이하), CLOC 주석률 20% 이상, 함수별 Doxygen 주석(AI 모델·작성일·사용자 리뷰 상태·복잡도)을 claudecodeclang Docker 이미지에서 검사한다. 사용자가 "구현", "코딩", "소스 작성", "SWE.3 구현", "모듈 구현", "함수 구현"을 말하면 이 스킬을 쓴다.
---

# SW 구현 (A-SPICE SWE.3 – 유닛 구현)

상세 설계서대로 모듈을 C 코드로 구현한다. 구현 방법은 **TDD**이고, 결과 코드는 프로젝트 `CLAUDE.md` 2장(소스코드 품질 기준)을 **예외 없이** 만족해야 한다. 모든 빌드·테스트·분석은 Docker 이미지 `claudecodeclang` 안에서 실행한다(`docker/run.ps1 <명령>`).

입력: `docs/03_detailed_design/SWD-<component>.md`(Reviewer 승인 완료), 모듈 헤더, `_if.h`.

## 결과물

| 파일 | 내용 |
|------|------|
| `src/<component>/<module>.c`, `.h` | 모듈 구현 |
| `src/common/Std_Types.h` | 없으면 `templates/Std_Types.h`를 복사 |
| `test/tdd/test_tdd_<module>.cpp`, `test/tdd/CMakeLists.txt` | TDD 테스트 (Google Test). 단위 테스트와 **분리** |
| `build/tdd/report/` | TDD 테스트 결과와 커버리지 (별도 산출) |
| `build/quality/summary.md` | 품질 게이트 결과 (Cppcheck, Lizard, CLOC, 코딩 규칙) |
| `docs/traceability.md` | "함수 (파일)" 열 |

## 구현 절차

### 1. TDD (RED → GREEN → REFACTOR)
`test-driven-development` 스킬을 먼저 읽고 그 순서를 지킨다. 함수 하나, 동작 하나씩:

1. **RED**: 상세 설계의 동작 하나를 검증하는 Google Test를 `test/tdd/test_tdd_<module>.cpp`에 쓴다(템플릿 `templates/test_tdd_template.cpp`, ID `TDD-<모듈>-nnn`). 실행해 **기대한 이유로 실패하는지** 본다. 컴파일 오류는 실패가 아니므로 원형과 빈 구현부터 만든다.
2. **GREEN**: 그 테스트를 통과시키는 가장 단순한 코드를 쓴다.
3. **REFACTOR**: 테스트가 통과하는 상태에서 이름, 중복, 구조, **시간 복잡도**를 정리하고 품질 게이트(4절)를 돌린다.

TDD 테스트는 `test/tdd/CMakeLists.txt`에 `add_sw_test()`로 등록한다(형식: `aspice-sw-unit-test/templates/CMakeLists_test_template.txt`). 실행:
```
docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py tdd
```
- 결과와 커버리지는 `build/tdd/report/`에 **따로** 나온다. 단위 테스트(`build/unit/`)와 합산하지 않는다.
- TDD 테스트는 SWE.4 단위 테스트를 대신하지 않는다. 단위 테스트는 `aspice-sw-unit-test` 스킬로 상세 설계에서 따로 설계한다.

### 2. 함수 규칙 (CLAUDE.md 1.5, 2.5)
- `void` 리턴 금지. 계산 결과가 자연스러우면 그것을, 아니면 정상 실행 여부를 `Std_ReturnType`(`E_OK`/`E_NOT_OK`)으로 리턴한다.
- `return`은 함수 마지막 한 번. 결과 변수를 비관적 기본값으로 초기화하고 조건에 따라 바꾼 뒤 끝에서 리턴한다.
- 호출한 함수의 리턴값은 반드시 확인한다. 의도적으로 무시하면 `(void)` 캐스트와 이유 주석을 단다.
- 중첩 4 이하, 매개변수 5개 이하, 동적 메모리·`goto`·재귀 금지, 고정 폭 정수형, 매직 넘버 금지.

```c
Std_ReturnType Module_Do(const Input_t *in, Output_t *out)
{
    Std_ReturnType result = E_NOT_OK;          /* pessimistic default */

    if ((in != NULL) && (out != NULL)) {
        out->value = in->value;
        result = E_OK;
    }

    return result;                              /* single exit */
}
```

### 3. 시간 복잡도 최적화
- 요구사항을 만족하는 범위에서 시간 복잡도가 가장 낮은 방법을 고른다. 예: 매 주기 선형 탐색 대신 인덱스 직접 접근(O(1)), 고정 크기 링 버퍼(삽입 O(1)), 결정 테이블 조회.
- 함수마다 `@par Complexity`에 시간·공간 복잡도를 쓰고, 더 낮출 수 없거나 일부러 높인 경우(가독성, 메모리 제약) 이유를 함께 쓴다.
- 고정 크기 배열 순회처럼 상한이 상수인 루프는 그 상수를 적는다(예: `O(N), N = HISTORY_SIZE = 100`).

### 4. 품질 게이트 (CLAUDE.md 2.2~2.5)
REFACTOR 단계마다, 그리고 모듈 완료 전에 반드시 돌리고 모두 PASS가 될 때까지 고친다.
```
docker/run.ps1 python3 .claude/skills/aspice-sw-implementation/tools/quality_gate.py
```

| 검사 | 기준 | 도구 |
|------|------|------|
| 정적분석 | Cppcheck 기본 룰(warning, style, performance, portability) 위반 0. `--suppress`·인라인 억제 금지 | `cppcheck` |
| 메트릭 | 함수 길이 50라인 이하, 순환 복잡도 10 이하 | `lizard -l c -L 50 -C 10 -w src` |
| 주석률 | 파일별 주석 ÷ (코드 + 주석) ≥ 20% | `cloc --by-file` |
| 코딩 규칙 | CR-02~CR-04, DOC-01(함수 주석 필수 항목) | `tools/quality_check.py` |
| 경고 | `-Wall -Wextra -Wpedantic -Werror` 경고 0 | 테스트 빌드 시 자동 |

- **구현 완료 Hook**: Claude가 응답을 마칠 때 `src/`가 바뀌었으면 Stop Hook(`.claude/hooks/lizard_gate.py`)이 Lizard 검사를 자동으로 실행한다. 위반이 있으면 종료가 막히고 위반 목록이 돌아온다. 고친 뒤에 다시 마친다.
- Cppcheck 경고는 억제하지 말고 코드를 고친다. 도구 오탐으로 보이면 같은 동작을 다른 코드로 표현해 경고를 없앤다.

### 5. Doxygen 주석 (CLAUDE.md 2.4)
- 파일 머리: `@file`, `@brief`, `@trace`.
- **모든 함수**(static 포함) 정의 앞에 다음을 둔다. 템플릿: `templates/module_template.c`.

```c
/**
 * @brief <한 문장>
 * @param[in]  <이름> <단위, 범위>
 * @param[out] <이름> <의미, NULL 허용 여부>
 * @return <값별 의미>
 * @par Complexity
 *   Time O(1), space O(1)
 * @author <AI 모델 이름> (<모델 ID>)      예: Claude Opus 5.5 (claude-opus-5-5)
 * @date YYYY-MM-DD                        작성(또는 마지막 수정) 일자
 * @par Review
 *   미완료                                사용자 리뷰 완료 시: 완료 — <검토자 이름>, YYYY-MM-DD
 * @trace SWR-nnn, MOD-<이름>
 */
```

- `@author`에는 실제로 코드를 쓴 모델을 쓴다. 함수를 크게 고치면 `@author`와 `@date`를 갱신하고 `@par Review`를 `미완료`로 되돌린다.
- `@par Review`는 **사용자가 리뷰 완료를 명시했을 때만** `완료 — <검토자>, <날짜>`로 바꾸고, 같은 내용을 `Confirm.md`에 기록한다. 스스로 `완료`로 바꾸지 않는다.
- 주석은 *왜*(요구사항 근거, 경계 출처, 안전 이유)를 쓴다. 주석률을 채우려는 무의미한 주석은 쓰지 않는다.

### 6. 설계와의 일치와 추적성
- 상세 설계에 없는 함수·동작을 만들지 않는다. 설계 변경이 필요하면 SWD를 먼저 고치고 Reviewer 재리뷰를 받는다.
- 함수마다 `@trace`로 SWR과 MOD를 단다. `docs/traceability.md`의 "함수 (파일)" 열을 채운다.

## 완료 기준
- [ ] 상세 설계의 모든 함수가 TDD로 구현되었고, TDD 테스트가 모두 통과한다 (`build/tdd/report/summary.md`)
- [ ] `quality_gate.py` 4개 검사가 모두 PASS (Cppcheck, Lizard, CLOC 20%, 코딩 규칙·주석 항목)
- [ ] 구현 완료 Hook(Lizard)이 통과한다
- [ ] 모든 함수에 시간·공간 복잡도가 적혀 있고 최적이거나 근거가 있다
- [ ] 함수 → SWR/MOD 추적(`@trace`, 추적성 매트릭스)이 있다
