# SWE.5 SW 통합 검증 체크리스트

대상: `docs/05_integration_test/ITS.md`, `ITR.md`, `test/integration/`, `test/fakes/`, `build/integration/report/`

먼저 도구를 실행하고 결과를 리뷰 기록에 붙인다:
```
docker/run.ps1 python3 .claude/skills/aspice-sw-unit-test/tools/run_tests.py integration
```

| ID | 점검 항목 | 근거 | 점검 방법 | 심각도 기본값 |
|----|-----------|------|-----------|---------------|
| IT-01 | 통합 전략과 순서가 아키텍처 의존 구조에 맞게 정의되어 있고, 단계별 통합 컴포넌트·검증 인터페이스·남은 Fake가 표로 있는가? | SWE.5 BP1 | 문서 | Major |
| IT-02 | 아키텍처의 모든 인터페이스 오퍼레이션이 인터페이스 커버리지 매트릭스에 있는가? | SWE.5 BP1, BP6 | 문서 | Major |
| IT-03 | 매트릭스에 오퍼레이션별 모든 명세 리턴값·오류 경로가 행으로 있는가? | 프로젝트 규칙 (인터페이스 커버리지) | 문서 | Major |
| IT-04 | 매트릭스의 모든 리턴값·오류 경로가 통과한 케이스로 채워졌는가? | 프로젝트 규칙 (인터페이스 중심) | 문서 + 도구 | Major |
| IT-05 | 통합된 컴포넌트의 함수 커버리지가 `CLAUDE.md` 2.1 통합 목표를 만족하는가? | CLAUDE.md 2.1 | 도구 (`run_tests.py integration`) | Major |
| IT-06 | 테스트가 인터페이스 계약(데이터 전달, 오류 전파, 호출 순서, 상태 연동, 우선순위, 타이밍)을 확인하는가? 내부 로직만 보는 케이스는 없는가? | 프로젝트 규칙 (인터페이스 중심) | 표본 | Major |
| IT-07 | 입력은 통합 범위의 바깥 경계로 넣고, 결과는 사용 측 컴포넌트에서 관찰하는가? | 통합 테스트 원칙 | 표본 | Minor |
| IT-08 | 인터페이스 매개변수에 경계값 분석과 동치 분할이 적용되었는가? | 프로젝트 규칙 | 문서 | Major |
| IT-09 | 모든 테스트 함수에 Doxygen `@test`, Purpose, `@par Interface`, Input, Procedure, Expected, Technique, `@trace`가 있는가? | 프로젝트 규칙 | 문서 (전수) | Minor |
| IT-10 | 기대값이 인터페이스 명세에서 도출한 리터럴이고 단언과 일치하는가? | 테스트 정당성 | 표본 | Major |
| IT-11 | 쓰레기 테스트가 없는가? | 프로젝트 규칙 | 전수 | Major |
| IT-12 | 이미 통합된 컴포넌트를 Fake로 대체하지 않았는가? 최종 단계의 남은 Fake가 시스템 경계뿐이고 이유가 기록되어 있는가? | 프로젝트 규칙 (Fake 최소화) | 문서 | Major |
| IT-13 | 시퀀스 다이어그램의 호출·초기화 순서가 테스트 절차에 반영되었는가? | SWE.5 BP1, BP2 | 표본 | Minor |
| IT-14 | 테스트 성공률이 `CLAUDE.md` 2.1 통합 목표를 만족하는가? 실패·결함이 ITR에 기록되어 있는가? | CLAUDE.md 2.1, SWE.5 BP4, BP7 | 도구 + 문서 | Major |
| IT-15 | 인터페이스·SWR ↔ IT ID 양방향 추적이 기록되어 있는가? | SWE.5 BP6 | 문서 | Major |
| IT-16 | ITR에 단계별 결과, 매트릭스 최종본, 함수 커버리지, 미달 처리 근거가 있는가? | SWE.5 BP7 | 문서 | Minor |
