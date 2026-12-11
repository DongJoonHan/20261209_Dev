---
name: aspice-sw-unit-test
description: A-SPICE SWE.4 SW 단위 검증. C 모듈에 대해 상세 설계를 테스트 베이시스로 Google Test/Google Mock 단위 테스트를 설계·작성하고, claudecodeclang Docker 이미지의 LLVM(llvm-cov)으로 MC/DC 커버리지를 측정해 MC/DC 100%·테스트 성공률 100%를 달성할 때까지 의미 있는 테스트 케이스를 추가한다. 미달 조건의 입력은 CBMC + SAT Solver로 생성한다. 경계값 분석과 동치 분할을 적용하고, 모든 테스트에 목적·입력·절차·예상 출력·기법을 Doxygen 주석으로 남기며, Fake/Mock은 최소한으로만 쓴다. 사용자가 "단위 테스트", "유닛 테스트", "SWE.4", "커버리지", "MC/DC", "테스트 케이스 추가"를 말하면 이 스킬을 쓴다.
---

# SW 단위 테스트 (A-SPICE SWE.4)

모듈(유닛)이 상세 설계대로 동작하는지 검증한다. 목표 수치는 `CLAUDE.md` 2.1의 단위 테스트 목표이고, 이 스킬은 그 목표에 닿는 방법을 정한다(다르면 `CLAUDE.md`가 우선). 목표에 닿을 때까지 테스트를 추가하되, 추가하는 모든 테스트는 **설계상 의미 있는 동작**을 검증해야 한다.

입력: `docs/03_detailed_design/SWD-<component>.md`(테스트 베이시스), `src/`. TDD 테스트(`test/tdd/`)는 참고만 하고, 단위 테스트는 따로 설계한다.

## 도구

모두 Docker 이미지 안에서 실행한다(실행 환경과 명령: `CLAUDE.md` 4장).

| 도구 | 용도 |
|------|------|
| `tools/run_tests.py <kind>` | CMake 구성·빌드 → CTest 실행 → 성공률 → LLVM 커버리지(Line/Branch/Function/MC/DC) → 목표 판정 → `build/<kind>/report/` |
| `tools/cbmc_mcdc.py` | CBMC(`--cover mcdc`, SAT Solver MiniSat)로 함수의 MC/DC 목표별 입력값 생성 |
| `templates/test_unit_template.cpp` | 단위 테스트 템플릿 (Doxygen 테스트 주석 포함) |
| `templates/CMakeLists_test_template.txt` | `add_sw_test()` 등록 형식 |
| `templates/fake_gmock_template.hpp` | C 인터페이스를 Google Mock으로 대체하는 Fake 형식 |

빌드 규칙은 프로젝트 루트의 `CMakeLists.txt`와 `cmake/SwTest.cmake`에 있다. `add_sw_test(NAME … SOURCES … TESTS … [FAKES …])`로 등록하면 **SOURCES만** 커버리지 계측(`-fcoverage-mcdc`)되고, 테스트·Fake 코드는 계측되지 않는다.

## 결과물

| 파일 | 내용 |
|------|------|
| `test/unit/test_<module>.cpp`, `test/unit/CMakeLists.txt` | Google Test 단위 테스트 (모듈당 파일 하나) |
| `test/fakes/fake_<대상>.hpp/.cpp` | 필요한 경우만 |
| `docs/04_unit_test/UTS-<module>.md` | 단위 테스트 명세: 동치 클래스·경계값 도출표, 케이스 목록 |
| `docs/04_unit_test/UTR-<module>.md` | 단위 테스트 결과: `build/unit/report/summary.md` 요약, 미달 처리 근거 |
| `docs/traceability.md` | "단위 테스트" 열 |

## 작업 순서

### 1. 테스트 설계: 동치 분할과 경계값 분석
함수마다 `UTS-<module>.md`에 도출표를 먼저 쓰고 케이스를 만든다(케이스부터 만들고 근거를 붙이면 빠진 클래스가 드러나지 않는다).

1. **입력 식별**: 매개변수, 읽는 모듈 상태, Fake가 돌려주는 값.
2. **동치 클래스(EC)**: 입력마다 유효/무효 클래스. 설계의 조건식과 상태별 동작이 경계가 된다. 포인터는 유효/NULL, 열거형은 값마다 + 미정의 값.
3. **경계값(BVA)**: 범위마다 `경계-1, 경계, 경계+1`과 타입 최소/최대.
4. **케이스 매핑**: 유효 클래스는 묶을 수 있지만 **무효 클래스는 케이스 하나에 하나씩**.
5. 결정 테이블·상태 전이가 설계에 있으면 규칙·전이마다 케이스를 만든다.

### 2. 테스트 작성: Doxygen 테스트 주석 (필수)
**모든 테스트**(`TEST`/`TEST_F`)는 다음 블록을 가진다.

```cpp
/**
 * @test UT-<Module>-nnn
 * @brief Purpose: <확인하는 동작 한 문장>
 * @par Input
 *   <매개변수, 상태, Fake 설정 값>
 * @par Procedure
 *   1. <준비>  2. <호출>
 * @par Expected
 *   <리턴값, 출력, 상태 변화 — 설계에서 손으로 도출한 값>
 * @par Technique
 *   <경계값 분석 / 동치 분할(EC 번호) / 결정 테이블 / 상태 전이 / MC/DC 독립 쌍>
 * @trace SWR-nnn, MOD-<Module>
 */
TEST(<Module>, Ut<nnn>_<WhatItChecks>)
```

- C 헤더는 `extern "C" { #include "<module>.h" }`로 포함한다.
- 기대값은 **설계·요구사항에서 손으로 도출한 리터럴**. 실행 결과를 그대로 옮기지 않는다.
- 출력 포인터는 호출 전에 틀린 값으로 미리 채워 "쓰지 않음"도 잡는다.
- 모듈 상태는 `TEST_F` 픽스처의 `SetUp()`에서 매번 초기화한다(테스트 순서 의존 금지).
- `test/unit/CMakeLists.txt`에 `add_sw_test()`로 등록한다. `SOURCES`에는 **테스트 대상 모듈만** 넣는다.

### 3. 실행과 측정
```
docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py unit
```
- 판정 목표는 `CLAUDE.md` 2.1 단위 목표(도구 기본값에 반영됨). Line/Branch/Function은 참고로 함께 보고된다.
- 종료 코드: 0 목표 달성 / 1 테스트 실패 / 2 목표 미달 / 3 빌드 오류.
- 결과: `build/unit/report/summary.md`, `coverage_gaps.txt`(미달 지점), `coverage_annotated.txt`, `html/index.html`.
- 특정 모듈만: `run_tests.py unit -R SpeedLock`.

### 4. MC/DC 목표(`CLAUDE.md` 2.1)까지 테스트 추가 (반복)
`coverage_gaps.txt`의 `MCDC` 항목마다:

1. **설계상 어떤 결정인가?** 설계서에서 그 조건식이 실현하는 동작을 찾는다.
2. **독립 쌍 찾기**: `Cn-Pair: not covered`이면 조건 Cn만 바뀌고 결과가 달라지는 두 입력이 필요하다. `Executed` 표에 이미 있는 벡터의 짝을 만드는 것이 가장 적다.
3. **입력을 손으로 찾기 어려우면 CBMC로 생성한다**:
   ```
   docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/cbmc_mcdc.py ^
       --function SpeedLock_Evaluate src/arbiter/speed_lock.c -I src/common -I src/arbiter
   ```
   CBMC가 SAT Solver로 MC/DC 목표마다 입력값을 찾아 `build/cbmc/<함수>.txt`에 쓴다. 이 값은 **입력 후보일 뿐**이다. 각 입력의 기대값을 설계에서 도출하고, 그 입력이 어떤 동치 클래스·경계에 속하는지 도출표에 추가한 뒤에만 테스트로 만든다.
4. 추가한 테스트의 `@par Technique`에 "MC/DC: Cn 독립 쌍, UT-xxx와 짝 (CBMC 생성 입력)"처럼 근거를 적는다.
5. **의미 있는 테스트로 도달할 수 없다면** 억지로 만들지 않는다. 도달 불가 코드는 결함으로 보고해 코드를 고치고, 조건 구조 때문에 독립 쌍이 불가능하면 구현을 재구성한다. 처리 내용을 `UTR`에 남긴다.

### 5. 금지: 커버리지만을 위한 쓰레기 테스트
리뷰에서 발견되면 결함이다.
- 단언이 없거나 "죽지 않음"만 확인하는 테스트
- 실행 결과를 근거 없이 기대값으로 복사한 테스트 (CBMC 입력에 실행 결과를 기대값으로 붙이는 것 포함)
- 같은 동치 클래스를 이름만 바꿔 반복하는 테스트
- 내부 구현 세부만 보고 동작은 보지 않는 테스트, Mock 자체만 단언하는 테스트
- 커버리지를 올리려고 소스에 테스트 전용 분기·함수를 넣는 것
- `@par Expected`와 실제 단언이 다른 테스트

판단 기준: **"이 테스트가 실패하면 어떤 결함 때문인가?"** 에 설계·요구사항 용어로 답할 수 없으면 쓰레기 테스트다(`test-driven-development` 스킬의 `writing-good-tests.md` 참고).

### 6. Fake / Mock 사용 원칙
- 같은 컴포넌트의 실제 모듈을 쓸 수 있으면 실제 모듈을 쓴다(`SOURCES`가 아니라 테스트 대상 밖이면 `FAKES` 자리에 실제 `.c`를 넣어도 된다 — 계측되지 않음).
- Fake는 테스트 대상 밖의 제어하기 어려운 의존(다른 컴포넌트의 `_if.h`, 시간, HW 추상화)에만 쓴다. 형식은 `templates/fake_gmock_template.hpp`.
- Fake는 단순해야 한다: Mock으로 호출 넘기기, 설정한 값 돌려주기. 실제 로직을 다시 구현하지 않는다.
- Fake 리턴값은 인터페이스 명세의 값 범위 안에서만 쓴다.
- Fake 설정이 테스트의 절반 이상이거나 Fake 없이는 아무것도 검증할 수 없다면 결합도가 높다는 신호 → 설계 이슈로 기록한다.

### 7. 결과 정리와 추적성
- `UTR-<module>.md`: `build/unit/report/summary.md` 요약(테스트 수, 성공률, MC/DC), 4절 미달 처리 근거, 도구 버전(`docker/run.ps1 versions` 출력).
- `docs/traceability.md`의 "단위 테스트" 열: 모듈·함수 ↔ UT ID 양방향. 설계의 모든 함수가 최소 하나의 테스트를 가진다.
- 필요하면 `aspice-review` 스킬의 `checklists/swe4_unit_test.md`로 점검한다(리뷰 여부와 효력: `CLAUDE.md` 1.2).

## 완료 기준
- [ ] 모든 함수에 동치 클래스·경계값 도출표가 있고 모두 케이스로 옮겨졌다
- [ ] 모든 테스트에 목적·입력·절차·예상·기법 Doxygen 주석이 있다
- [ ] `run_tests.py unit` 종료 코드 0 (`CLAUDE.md` 2.1 단위 목표 달성, `build/unit/report/summary.md`)
- [ ] 쓰레기 테스트 없음, Fake는 최소한
- [ ] UTS/UTR, 추적성 열 완료
