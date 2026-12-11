---
name: aspice-sw-integration-test
description: A-SPICE SWE.5 SW 통합 및 통합 검증. SW 아키텍처 설계서(컴포넌트, 인터페이스, 시퀀스)를 테스트 베이시스로 C 컴포넌트를 단계적으로 통합하고, 컴포넌트 간 인터페이스 연동이 명세대로 되는지 확인하는 Google Test 통합 테스트를 작성한다. claudecodeclang Docker 이미지의 LLVM으로 함수 커버리지를 측정해 함수 커버리지 100%·테스트 성공률 100%를 달성할 때까지 의미 있는 테스트를 추가하고, 경계값 분석·동치 분할을 적용하며, 모든 테스트에 목적·입력·절차·예상 출력·기법을 Doxygen 주석으로 남긴다. 사용자가 "통합 테스트", "SWE.5", "인터페이스 테스트", "컴포넌트 연동 테스트", "통합 검증"을 말하면 이 스킬을 쓴다.
---

# SW 통합 테스트 (A-SPICE SWE.5)

단위 검증을 마친 모듈과 컴포넌트를 아키텍처대로 통합하고, **컴포넌트 사이 인터페이스가 명세대로 연동되는지** 검증한다. 목표 수치는 `CLAUDE.md` 2.1의 통합 테스트 목표이고, 이 스킬은 그 목표에 닿는 방법을 정한다(다르면 `CLAUDE.md`가 우선).

입력: `docs/02_architecture/SWA.md`(인터페이스 명세, 시퀀스, 상태), 각 `_if.h`, 단위 검증을 마친 `src/`.

## 결과물

| 파일 | 내용 |
|------|------|
| `docs/05_integration_test/ITS.md` | 통합 전략·순서, 인터페이스 매트릭스, 테스트 케이스 명세 |
| `test/integration/test_it_<단계>.cpp`, `test/integration/CMakeLists.txt` | Google Test 통합 테스트 (통합 단계별 파일) |
| `test/fakes/` | 아직 통합하지 않은 컴포넌트나 시스템 경계(시계, 차량 신호)의 Fake. 필요한 경우만 |
| `docs/05_integration_test/ITR.md` | 결과: `build/integration/report/summary.md` 요약, 미달 처리 근거 |
| `docs/traceability.md` | "통합 테스트" 열 |

## 무엇을 테스트하는가: 인터페이스 중심

통합 테스트는 다음 관점 중 하나 이상을 **인터페이스(`IF-`) 단위로** 확인한다. 한 컴포넌트 내부 로직만 보는 케이스는 단위 테스트로 보낸다.

| 관점 | 확인 내용 |
|------|-----------|
| 데이터 전달 | 제공 측 값이 사용 측에 단위·범위·의미 그대로 전달되는가 |
| 리턴값/오류 전파 | 명세된 리턴값(`E_OK`, `E_NOT_OK`, 열거값) 각각에 사용 측이 명세대로 반응하는가 |
| 호출 순서 | 시퀀스 다이어그램의 호출·초기화 순서를 지키는가 (Init 전 호출 거절 등) |
| 상태 연동 | 한 컴포넌트의 상태 변화가 인터페이스를 거쳐 다른 컴포넌트에 반영되는가 |
| 우선순위/동시 조건 | 여러 컴포넌트 출력이 동시에 올 때 명세된 우선순위로 합쳐지는가 |
| 타이밍 | 주기·지연 예산 안에서 결과가 전달되는가 (PC/SIL 논리 시간) |

## 작업 순서

### 1. 통합 전략과 순서
- 의존 그래프(`python3 .claude/skills/aspice-sw-architecture/tools/check_dependencies.py src`)를 보고 통합 순서를 정한다. 기본은 **상향식**: 의존이 없는 컴포넌트부터 하나씩 붙인다.
- 단계마다 통합되는 컴포넌트, 새로 검증되는 인터페이스, 남은 Fake를 `ITS.md`에 표로 쓴다. 마지막 단계에는 시스템 경계 Fake만 남아야 한다.

### 2. 인터페이스 매트릭스
모든 인터페이스 오퍼레이션에 대해 `ITS.md`에 매트릭스를 만든다. 함수 커버리지 목표(`CLAUDE.md` 2.1)를 채우는 기준이자, 리턴값·오류 경로 누락을 막는 점검표다.

| IF | 오퍼레이션 | 리턴값 / 오류 경로 | 입력 동치 클래스 / 경계 | 테스트 케이스 |
|----|------------|--------------------|-------------------------|---------------|
| IF-Arbiter | Arbiter_Evaluate | E_OK | speed 29 / 30 / 3000 | IT-003, IT-004 |
| IF-Arbiter | Arbiter_Evaluate | E_NOT_OK (snapshot NULL) | – | IT-005 |

- 인터페이스 매개변수에 **경계값 분석**(경계-1, 경계, 경계+1)과 **동치 분할**(유효/무효)을 적용한다. 무효 클래스는 케이스 하나에 하나씩.
- 명세된 모든 리턴값·오류 경로가 사용 측까지 전달되는 상황을 최소 1회 검증한다.

### 3. 테스트 작성: Doxygen 테스트 주석 (필수)
```cpp
/**
 * @test IT-nnn
 * @brief Purpose: <어떤 인터페이스 계약을 확인하는지 한 문장>
 * @par Interface
 *   IF-<이름>::<오퍼레이션>  (COMP-<제공> → COMP-<사용>)
 * @par Input
 *   <경계 입력(Fake 설정), 초기 상태>
 * @par Procedure
 *   1. <각 컴포넌트 Init (시퀀스 순서)>  2. <입력 주입>  3. <주기 실행 / 호출>
 * @par Expected
 *   <사용 측에서 관찰되는 결과 — 명세에서 손으로 도출>
 * @par Technique
 *   <인터페이스 테스트 + 경계값 분석 / 동치 분할 / 상태 전이 / 결정 테이블>
 * @trace IF-<이름>, SWR-nnn
 */
TEST(It<Stage>, It<nnn>_<WhatItChecks>)
```
- 입력은 통합 범위의 바깥 경계(가장 바깥 컴포넌트의 공개 인터페이스, 시스템 경계 Fake)로 넣고, 결과는 사용 측에서 관찰한다. 중간 컴포넌트 내부 상태를 직접 들여다보지 않는다.
- `test/integration/CMakeLists.txt`에 단계별로 등록한다. `SOURCES`에 **통합된 컴포넌트의 소스 전부**를 넣는다.

```cmake
add_sw_test(NAME Stage2
            SOURCES src/input/input_validator.c src/arbiter/arbiter_core.c
            TESTS   test/integration/test_it_stage2.cpp
            FAKES   test/fakes/fake_vehicle.cpp)
```

### 4. 실행과 측정
```
docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py integration
```
- 판정 목표는 `CLAUDE.md` 2.1 통합 목표(도구 기본값에 반영됨). Line/Branch/MC/DC는 참고로 보고된다.
- 결과: `build/integration/report/summary.md`, `coverage_gaps.txt`.

### 5. 목표 달성까지 테스트 추가 (반복)
호출되지 않은 함수나 매트릭스의 빈 칸마다:
1. 그 함수·리턴값이 사용 측에서 어떤 동작으로 나타나야 하는지 아키텍처 명세에서 찾는다.
2. 그 동작을 사용 측에서 관찰하는 케이스를 추가한다.
3. 명세에 사용 측 동작이 정의되지 않았다면 테스트를 만들지 말고 **아키텍처 결함**으로 보고한다.
4. 통합 범위 밖에서 호출되는 함수라 이 단계에서 도달할 수 없으면(예: 다음 단계 컴포넌트만 호출) 해당 단계의 `SOURCES`에서 빼고 그 함수를 쓰는 단계에서 검증한다. 근거를 `ITR.md`에 남긴다.

### 6. 금지 사항
- **커버리지만을 위한 쓰레기 테스트 금지**: 기준은 `aspice-sw-unit-test` 5절과 같다.
- **Fake 과다 사용 금지**: 이미 통합된 컴포넌트를 Fake로 바꾸지 않는다. Fake는 아직 통합 전인 컴포넌트와 시스템 경계에만, 단순하게 쓴다. 마지막 단계에서 남은 Fake 목록과 이유를 `ITR.md`에 쓴다.

### 7. 결과 정리와 추적성
- `ITR.md`: 단계별 결과(성공률, 함수 커버리지), 매트릭스 최종본, 미달 처리 근거, 발견 결함.
- `docs/traceability.md`의 "통합 테스트" 열: 인터페이스·SWR ↔ IT ID 양방향.
- 필요하면 `aspice-review` 스킬의 `checklists/swe5_integration_test.md`로 점검한다(리뷰 여부와 효력: `CLAUDE.md` 1.2).

## 완료 기준
- [ ] 통합 순서와 단계별 Fake 계획이 문서화되었다
- [ ] 인터페이스 매트릭스의 모든 리턴값·오류 경로가 통과한 케이스로 채워졌다
- [ ] `run_tests.py integration` 종료 코드 0 (`CLAUDE.md` 2.1 통합 목표 달성, `build/integration/report/summary.md`)
- [ ] 모든 테스트에 목적·인터페이스·입력·절차·예상·기법 Doxygen 주석이 있다
- [ ] 경계값·동치 분할이 인터페이스 매개변수에 적용되었다
- [ ] 쓰레기 테스트 없음, Fake는 경계에만
- [ ] ITS/ITR, 추적성 열 완료
