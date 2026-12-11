---
name: aspice-sw-implementation
description: A-SPICE SWE.3 SW 구현(유닛 구현). 상세 설계서(SWD)를 바탕으로 C11 소스를 TDD(실패 테스트 → 최소 구현 → 리팩터링)로 작성한다. 모든 함수는 값을 리턴하고 리턴은 함수 끝에서 한 번만 하며, 마땅한 리턴값이 없으면 Std_ReturnType(E_OK/E_NOT_OK)을 리턴한다. CLAUDE.md의 소스코드 품질 기준(복잡도, 길이, 중첩, 주석 비율 30%, 동적 메모리·goto·재귀 금지 등)을 quality_check.py로 검사하고, 주석은 Doxygen 형식으로 쓴다. 사용자가 "구현", "코딩", "소스 작성", "SWE.3 구현", "모듈 구현", "함수 구현"을 말하면 이 스킬을 쓴다.
---

# SW 구현 (A-SPICE SWE.3 – 유닛 구현)

상세 설계서대로 모듈을 C 코드로 구현한다. 구현 방법은 **TDD**이고, 결과 코드는 프로젝트 `CLAUDE.md`의 **소스코드 품질 기준(QC-01~QC-14)을 반드시** 만족해야 한다.

입력: `docs/03_detailed_design/SWD-<component>.md`(리뷰 완료), 모듈 헤더, `_if.h`.

## 결과물

| 파일 | 내용 |
|------|------|
| `src/<component>/<module>.c`, `.h` | 모듈 구현 |
| `src/common/Std_Types.h` | 없으면 `templates/Std_Types.h`를 복사 |
| `test/unit/test_<module>.c` | TDD 중에 만든 단위 테스트 (SWE.4에서 보강) |
| `docs/traceability.md` | "함수 (파일)" 열 |

## 구현 규칙

### 1. TDD를 따른다
`test-driven-development` 스킬을 먼저 읽고 그 순서를 지킨다. 함수 하나, 동작 하나씩:

1. **RED**: 상세 설계의 동작 하나를 검증하는 Unity 테스트를 `test/unit/test_<module>.c`에 쓴다. 실행해서 **기대한 이유로 실패하는지 본다**(컴파일 오류는 실패가 아니다. 함수 원형과 빈 구현부터 만든다).
2. **GREEN**: 그 테스트를 통과시키는 가장 단순한 코드를 쓴다.
3. **REFACTOR**: 테스트가 초록인 상태에서 이름, 중복, 구조를 정리한다. 품질 검사(아래 4절)를 여기서 돌린다.

테스트 빌드·실행은 `aspice-sw-unit-test/tools/run_coverage.py`를 쓴다(LLVM과 Unity가 그 스킬에 들어 있다).

```
python .claude/skills/aspice-sw-unit-test/tools/run_coverage.py --name SpeedLock ^
    --src src/arbiter/speed_lock.c --test test/unit/test_speed_lock.c ^
    -I src/common -I src/arbiter --werror
```

### 2. 모든 함수는 리턴값을 가지고, 리턴은 끝에서 한 번만 (QC-07, QC-08)

- `void` 리턴 함수를 만들지 않는다.
- 계산 결과가 자연스러운 리턴값이면 그것을 리턴한다(예: `uint16_t Filter_Average(...)`).
- 마땅한 리턴값이 없으면(초기화, 상태 변경, 출력 포인터로 결과를 넘기는 함수) **정상 실행 여부**를 `Std_ReturnType`으로 리턴한다: `E_OK` / `E_NOT_OK`. 오류 종류를 구분해야 하면 모듈 전용 열거형을 리턴한다.
- 리턴은 함수 마지막 문장 하나뿐이다. 결과 변수를 비관적 기본값(`E_NOT_OK`)으로 초기화하고, 조건에 따라 바꾼 뒤, 끝에서 리턴한다.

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

- 조기 리턴 대신 조건을 묶거나, 검증 결과를 담는 지역 변수를 쓰거나, 함수를 나눈다. 중첩이 4단계를 넘을 것 같으면(QC-05) 검증 부분을 별도 `static` 함수로 뺀다.
- 호출한 함수의 리턴값은 반드시 확인한다. 의도적으로 무시하면 `(void)` 캐스트와 주석으로 이유를 남긴다.

### 3. Doxygen 주석과 주석 비율 (QC-09, QC-13)

- 파일 머리: `@file`, `@brief`, `@trace`.
- 모든 함수(`static` 포함): `@brief`, `@param[in|out]`(단위, 범위), `@return`(값별 의미), 필요 시 `@pre`/`@post`, `@trace`.
- 모든 상수·타입·구조체 필드: `@brief` 또는 `/**< ... */`.
- 본문 주석은 *무엇*이 아니라 *왜*를 쓴다: 요구사항 근거, 경계값 출처, 안전상 이유.
- 파일별 주석 비율 **30% 이상** (= 주석이 있는 줄 ÷ 빈 줄 아닌 줄). 비율을 맞추려고 의미 없는 주석을 넣지 않는다. 비율이 모자라면 대개 `@param` 범위, 리턴값 의미, 요구사항 근거가 빠진 것이다.
- 템플릿: `templates/module_template.c`, `templates/module_template.h` (품질 검사 통과, 경고 0 빌드 확인됨).

### 4. 품질 기준 검사 (QC-02 ~ QC-10)

REFACTOR 단계마다, 그리고 모듈 완료 전에 반드시 돌린다. 위반이 0이 될 때까지 고친다.

```
python .claude/skills/aspice-sw-implementation/tools/quality_check.py src
```

- QC-02(경고 0 빌드)는 `run_coverage.py --werror`나 `clang -std=c11 -Wall -Wextra -Wpedantic -Werror`로 확인한다. clang은 `aspice-sw-unit-test/tools/llvm/bin/clang.exe`에 있다.
- QC-01(MISRA), QC-11~QC-14는 자동 검사가 없으니 구현 후 직접 점검하고 리뷰에서 확인한다. 주요 항목: 모든 `if`/`else`/루프 본문에 중괄호, `switch`에 `default`, 부호 있는/없는 정수 섞어 쓰지 않기, 암묵적 형 변환 대신 명시적 캐스트, 상수에 `u` 접미사, 함수 원형과 정의의 이름 일치.
- `clang-tidy`도 같은 폴더에 있다. 추가 검사가 필요하면 `clang-tidy <file> -- -std=c11 -I...`로 돌린다.

### 5. 설계와의 일치
- 상세 설계에 없는 함수·동작을 만들지 않는다. 구현하다 설계 변경이 필요하면 먼저 SWD를 고치고(변경 이유 기록) 리뷰 후 구현한다.
- 함수마다 `@trace`로 SWR과 MOD ID를 단다. `docs/traceability.md`의 "함수 (파일)" 열을 채운다.

### 6. 리뷰
모듈 구현이 끝나면 `aspice-review` 스킬의 `checklists/swe3_code.md`로 리뷰한다. 리뷰어가 품질 검사(`quality_check.py --json`)를 직접 실행해 결과를 리뷰 기록에 첨부한다. 리뷰는 **`aspice-reviewer` 서브에이전트**가 수행하고, 열린 결함(Major·Minor)을 모두 조치해 리뷰어의 재확인에서 "단계 종료 가능: 예"를 받아야 이 단계가 종료된다(`CLAUDE.md` 단계 종료 게이트).

## 완료 기준
- [ ] 상세 설계의 모든 함수가 TDD로 구현되었고 단위 테스트가 모두 통과한다
- [ ] `quality_check.py src` 위반 0
- [ ] `-Werror` 빌드 경고 0
- [ ] 모든 함수가 값을 리턴하고 리턴은 끝에서 한 번
- [ ] 모든 파일 주석 비율 30% 이상, Doxygen 형식
- [ ] 함수 → SWR/MOD 추적(`@trace`, 추적성 매트릭스)이 있다
- [ ] 코드 리뷰 기록에 미해결 결함이 없다
