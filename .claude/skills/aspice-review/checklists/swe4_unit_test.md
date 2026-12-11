# SWE.4 SW 단위 검증 체크리스트

대상: `docs/04_unit_test/UTS-*.md`, `UTR-*.md`, `test/unit/`, `test/fakes/`, `build/unit/report/`

먼저 도구를 실행하고 결과를 리뷰 기록에 붙인다:
```
docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py unit
```

| ID | 점검 항목 | 근거 | 점검 방법 | 심각도 기본값 |
|----|-----------|------|-----------|---------------|
| UT-01 | 상세 설계의 모든 모듈·함수에 단위 테스트가 있는가? | SWE.4 BP1, BP4 | 문서 | Major |
| UT-02 | 함수마다 동치 클래스(유효/무효)와 경계값 도출표가 UTS에 있는가? | SWE.4 BP1, 프로젝트 규칙 | 문서 | Major |
| UT-03 | 도출한 모든 클래스·경계가 케이스로 옮겨졌고, 무효 클래스는 케이스 하나에 하나씩인가? | 동치 분할 원칙 | 표본 | Major |
| UT-04 | 경계값이 경계-1, 경계, 경계+1과 타입 최소/최대를 포함하는가? | 경계값 분석 원칙 | 표본 | Major |
| UT-05 | 모든 테스트(`TEST`/`TEST_F`)에 Doxygen `@test`, Purpose, `@par Input`, `@par Procedure`, `@par Expected`, `@par Technique`, `@trace`가 있는가? | 프로젝트 규칙 | 문서 (전수) | Minor |
| UT-06 | `@par Expected`와 실제 단언이 일치하고, 기대값이 설계에서 도출한 리터럴인가(실행 결과 복사가 아닌가)? | 테스트 정당성 | 표본 | Major |
| UT-07 | 쓰레기 테스트가 없는가? (단언 없음, 같은 클래스 반복, 내부 구현만 확인, 커버리지용 테스트 전용 코드) | 프로젝트 규칙 | 전수 | Major |
| UT-08 | 각 테스트에 "이 테스트가 실패하면 어떤 결함인가"를 설계 용어로 답할 수 있는가? | 테스트 정당성 | 표본 | Major |
| UT-09 | 테스트 성공률이 `CLAUDE.md` 2.1 단위 목표를 만족하는가? | CLAUDE.md 2.1, SWE.4 BP3 | 도구 | Major |
| UT-10 | MC/DC 커버리지가 `CLAUDE.md` 2.1 단위 목표를 만족하는가? | CLAUDE.md 2.1 | 도구 | Major |
| UT-11 | 미달 항목이 있다면 근거(dead code 수정, 설계 변경, 승인된 예외)가 UTR에 있는가? | SWE.4 BP5 | 문서 | Major |
| UT-12 | MC/DC 독립 쌍으로 추가한 케이스의 `@par Technique`에 조건과 짝 케이스가 적혀 있는가? CBMC 생성 입력을 쓴 경우 기대값이 실행 결과가 아니라 설계에서 도출되었는가? | 추적 가능성, 테스트 정당성 | 표본 | Major |
| UT-13 | Fake/Mock이 테스트 대상 밖의 제어 어려운 의존에만 쓰이고, 실제 로직을 재구현하지 않으며, 명세 범위 안의 값만 돌려주는가? | 프로젝트 규칙 (Stub 최소화) | 문서 | Major |
| UT-14 | 테스트가 서로 독립인가(setUp에서 상태 초기화, 순서 의존 없음)? | 테스트 신뢰성 | 표본 | Minor |
| UT-15 | 커버리지 측정 대상(`add_sw_test`의 `SOURCES`)이 테스트 대상 모듈만이고 Fake·테스트 코드가 포함되지 않았는가? | 측정 정확성 | 도구 로그 | Major |
| UT-16 | UTR에 결과, 커버리지 표, 도구 버전(`docker/run.ps1 versions`)이 기록되어 있는가? | SWE.4 BP5 | 문서 | Minor |
| UT-17 | 모듈·함수 ↔ UT ID 양방향 추적이 기록되어 있는가? | SWE.4 BP4 | 문서 | Major |
