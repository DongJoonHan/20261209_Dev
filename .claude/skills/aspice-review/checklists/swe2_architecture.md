# SWE.2 SW 아키텍처 설계 체크리스트

대상: `docs/02_architecture/SWA.md`, `docs/02_architecture/diagrams/`, `src/*/*_if.h`, `src/common/Std_Types.h`

| ID | 점검 항목 | 근거 | 점검 방법 | 심각도 기본값 |
|----|-----------|------|-----------|---------------|
| ARC-01 | 모든 SWR/NFR이 하나 이상의 컴포넌트에 할당되었는가? | SWE.2 BP1, BP4 | 문서 | Major |
| ARC-02 | 컴포넌트마다 책임이 한 문장으로 정의되어 있고, 하나의 책임만 가지는가(응집도, SRP)? | 프로젝트 원칙 (강한 응집, SOLID-S) | 문서 | Major |
| ARC-03 | 모든 컴포넌트가 인터페이스 헤더(`*_if.h`)를 정의하는가? | 프로젝트 원칙 | 도구: `check_dependencies.py` (ARCH-03) | Major |
| ARC-04 | 컴포넌트 간 include가 `*_if.h`로만 이루어지는가(인터페이스 전용 통신)? | 프로젝트 원칙 | 도구: `check_dependencies.py` (ARCH-01) | Major |
| ARC-05 | 컴포넌트 의존 그래프에 순환이 없는가? | 낮은 결합 | 도구: `check_dependencies.py` (ARCH-02) | Major |
| ARC-06 | fan-out ≤ 3, 인터페이스당 공개 함수 ≤ 7을 지키거나, 넘는 경우 근거가 있는가? | 낮은 결합, SOLID-I | 도구 + 문서 | Minor |
| ARC-07 | 공유 전역 변수나 `extern`으로 다른 컴포넌트 데이터에 접근하지 않는가? | 캡슐화, CR-06 | 문서 (`_if.h`에 extern 변수 없음) | Major |
| ARC-08 | 인터페이스 오퍼레이션마다 매개변수(방향, 타입, 단위, 범위), 모든 리턴값과 의미, 사전/사후 조건, 오류 처리, 타이밍, 추적이 정의되어 있는가? | SWE.2 BP1 | 표본 (전체 IF, 오퍼레이션 최소 50%) | Major |
| ARC-09 | 모든 인터페이스 함수가 값을 리턴하는가(void 없음, 필요 시 `Std_ReturnType`)? | CLAUDE.md 1.5, CR-02 | 문서 | Major |
| ARC-10 | `_if.h`의 내용이 설계서 인터페이스 명세와 일치하는가? | SWE.2 BP4 (일관성) | 표본 | Major |
| ARC-11 | 동적 동작(시퀀스 다이어그램, 상태 다이어그램, 실행 주기·초기화 순서)이 기술되어 있는가? | SWE.2 BP2 | 문서 | Major |
| ARC-12 | 상위 정책 컴포넌트가 하위 구현(신호, 시계)이 아니라 인터페이스에 의존하는가(DIP)? 확장이 기존 코드 수정 없이 가능한가(OCP)? | SOLID-D, SOLID-O | 문서 | Minor |
| ARC-13 | 같은 인터페이스의 여러 구현이 같은 계약(사전/사후 조건, 리턴 의미)을 지키는가(LSP)? 클라이언트별로 필요한 함수만 의존하는가(ISP)? | SOLID-L, SOLID-I | 문서 | Minor |
| ARC-14 | 설계 대안과 선택 근거가 기록되어 있는가? | SWE.2 BP3 | 문서 | Minor |
| ARC-15 | 타이밍·자원 예산이 성능 NFR을 만족한다는 분석이 있는가? | SWE.2 BP3 | 문서 | Major |
| ARC-16 | ASIL B 컴포넌트와 QM 컴포넌트 사이 간섭 방지 근거가 있는가? | ISO 26262-6 (선정 활동) | 문서 | Major |
| ARC-17 | 제약사항(NFR-C: 언어, 동적 메모리 금지 등)이 설계에 반영되었는가? | SWE.2 BP1 | 문서 | Major |
