# 프로젝트 결정 기록 (DEC)

OEM 입력(`OEM-SWR-001` Rev 1.0, BL-OEM-1.0)에 없거나 서로 상충하는 사항에 대해 프로젝트가 정한 결정이다.
SWE.1 요구사항 분석은 이 결정을 입력으로 쓰며, 이 결정에서 나온 요구사항의 근거 열에는 `DEC-nnn`을 적는다.
OEM 확인이 필요한 결정은 `oem_queries.md`의 질의(`OQ-nnn`)와 연결되며, OEM 답변이 오면 결정을 갱신하고 영향받는 산출물을 변경한다.

| 상태 | 의미 |
|------|------|
| 승인 | 사용자가 승인함. OEM 확인 불필요 |
| 잠정 | 사용자가 승인했으나 OEM 답변에 따라 바뀔 수 있음 |
| 제안 | 리뷰 결함 조치 중 Claude가 정한 결정. 사용자 확인 전이며 OEM 답변에 따라 바뀔 수 있음 |

승인: 사용자 "모두 추천대로 진행해" (2026-12-11)

DEC-015~023, DEC-025 승인: 사용자 "스프린트 1 승인해. 결정 사항도 모두 승인" (2026-12-11 15:37). OEM 질의가 걸린 DEC-015~019는 OEM 답변에 따라 바뀔 수 있어 "잠정"으로 둔다.

## 결정 목록

| ID | 주제 | 결정 | 근거 | 상태 | OEM 질의 |
|----|------|------|------|------|----------|
| DEC-001 | 실행 환경 | 제어 로직은 C11 라이브러리로 구현한다. PC/SIL 검증은 C 하네스 + Google Test로 한다. Web 시뮬레이터는 C 라이브러리를 호출하는 얇은 Python 3.12 HTTP 래퍼로 스프린트 3에 만든다. 래퍼에는 제어 로직을 두지 않는다 | OEM 3장 실행 환경(Python 3.12 PC/SIL, Web)과 프로젝트 언어(C) 차이 | 잠정 | OQ-001 |
| DEC-002 | 저장소 공개 범위 | GitHub 저장소를 **공개로 유지**한다(사용자 결정, 2026-12-11). OEM 문서 원본은 계속 git에서 제외한다. push 시점은 사용자가 정한다 | 사용자 결정. 위험: 파생 산출물(SRS 등)에 OEM 요구 내용이 들어가며, OEM 문서에는 과정 밖 공개 제한 문구가 있음(SDP 4장) | 승인 | – |
| DEC-003 | 입력 우선순위 | 아래 "우선순위 표"를 따른다. ASIL B 요구를 QM 요구보다 위에 둔다 | SR-001 "다른 명령보다 우선", ASIL B와 QM 간 간섭 방지 | 잠정 | OQ-002, OQ-003 |
| DEC-004 | 접근위험 override | 접근위험 경고 후 10초 이내 같은 도어 해제 재입력은 override 상태와 이유코드로 기록한다. 접근위험이 TRUE인 동안 출력은 LOCK을 유지한다 | FR-003 수용기준(상태·이유코드 생성)과 SR-002(해제 요청에도 LOCK 유지)를 모두 만족하는 해석 | 잠정 | OQ-002 |
| DEC-005 | 충돌과 sensor fault 동시 발생 | 충돌 CONFIRMED가 sensor_fault의 출력 유지보다 우선한다 | SR-001 "다른 명령보다 우선", 생명 안전 | 잠정 | OQ-003 |
| DEC-006 | 평가 주기 | 20 ms 고정 주기로 평가한다 | SR-001 300 ms, SR-003 100 ms 요구에 여유 | 잠정 | OQ-004 |
| DEC-007 | 수치 표현 | 차속은 0.1 km/h 단위 `uint16_t`(0~3000), 시각은 ms 단위 `uint32_t`를 쓴다. 부동소수점을 쓰지 않는다. 경계 입력(km/h 실수, 초)은 입력 검증에서 변환한다 | 결정론(NFR-001), MC/DC 분석 용이성 | 승인 | – |
| DEC-008 | crash PENDING | 출력을 바꾸지 않고 이유코드만 기록한다 | OEM 9장 "PENDING 처리" 언급, 동작 미정의 | 잠정 | OQ-005 |
| DEC-009 | DEGRADED 출력 | 필수 입력이 stale이거나 무효이면 직전 확정 출력을 유지하고 DEGRADED 상태가 된다 | SR-003에 출력 동작 미정의, SR-004와 같은 안전 상태 | 잠정 | OQ-006 |
| DEC-010 | 운전자 해제 허용 조건 | 차속 3 km/h 미만이고 우선순위 1~9 조건이 없을 때만 운전자 해제를 적용한다 | FR-001, FR-002 조합 | 잠정 | OQ-007 |
| DEC-011 | 자동 잠금 히스테리시스 | 두지 않는다. 유효 차속 3.0 km/h 이상이면 LOCK | FR-002 수용기준 그대로 | 잠정 | OQ-007 |
| DEC-012 | SWR 번호 | OEM 9장이 예고한 SWR-001~SWR-021 번호를 그대로 쓴다. SWR-019는 결번으로 두고 이유를 SRS에 적는다 | OEM 추적성과 일치 | 잠정 | OQ-008 |
| DEC-013 | 범위 | 범위 밖: HIL, 실차, 타깃 ECU, RTOS, CAN/LIN 드라이버, 도어 래치·구동기, HARA·ASIL 도출, 인증·법규 적합성. 범위 안: G2 정적분석 계획, G3 SBOM | OEM 1.2, 1.3, 3장, 8장 | 승인 | OQ-009 |
| DEC-014 | 브랜치 | Gitflow를 적용한다. `develop`을 만들고 스프린트는 `feature/sprint-nn-*`에서 개발한다 | `CLAUDE.md` 3장 | 승인 | – |

| DEC-015 | 이유코드와 명령 결과 | 평가 주기마다 reason_code는 하나(출력을 정한 가장 높은 순위 조건)만 기록한다. 운전자 명령의 처리 결과는 별도 필드 `command_result`(NONE, APPLIED, PARTIAL, REJECTED, INVALID)로 기록한다. DEC-003의 RELEASE_REJECTED·COMMAND_INVALID 이유코드를 없앤다 | REV-001-F01: 이유코드 규칙 모순 해소 | 잠정 | OQ-016 |
| DEC-016 | crash PENDING의 순위 | PENDING을 우선순위 2(충돌 CONFIRMED 바로 아래)에 두고, 두 출력을 직전 확정 출력으로 유지한다(DEC-008 구체화) | REV-001-F02 | 잠정 | OQ-005 |
| DEC-017 | 시간 기준 | 경과 시간은 평가 시각(`now_ms`, 고정 시계 입력)과 스냅샷 시각(`source_timestamp_s`를 ms로 변환)으로 잰다. stale: `now_ms` − 마지막 유효 스냅샷 시각 > 200 ms. 스냅샷 시각이 이전 유효 스냅샷보다 과거이거나 `now_ms`보다 미래이면 무효. 시작 기준 시각은 초기화 때 받은 `now_ms`. 운전자 명령 시각은 같은 주기 스냅샷 시각(OEM-IF-004)이며, override 창은 첫 억제 명령 시각부터 10,000 ms 이하 | REV-001-F03 | 잠정 | OQ-017 |
| DEC-018 | 운전자 명령 수명 | 평가 1회는 운전자 명령을 0개 또는 1개 받는다. 명령은 받은 평가 주기에만 적용하고 다음 주기로 보관하지 않는다. 여러 명령은 상위(하네스·래퍼)가 주기마다 하나씩 넣는다 | REV-001-F04 | 잠정 | OQ-016 |
| DEC-019 | 필드 단위 유효성 | 유효성은 필드 단위로 판정한다. `crash_status`와 `sensor_fault`는 그 필드가 유효하면 다른 필드의 무효와 무관하게 평가한다. 그 밖의 필드가 하나라도 무효면 우선순위 4(DEGRADED)가 된다 | REV-001-F05: 무관한 필드 오류로 충돌 해제가 막히지 않게 함 | 잠정 | OQ-015 |
| DEC-020 | 안전 등급 상속 | 우선순위 중재(SWR-025, 030), 초기 상태(SWR-026), 상태 결정(SWR-033), 명령 수명(SWR-034), 시각 검증(SWR-032)은 ASIL B 요구의 출력 경로에 있으므로 ASIL B로 개발한다(ASIL 분해·간섭 배제 분석을 하지 않는 한 높은 등급 상속) | REV-001-F06, ISO 26262-9 공존 기준 | 승인 | – |
| DEC-021 | 수치 변환 규칙 | 범위 검사는 변환 전 원래 값(km/h 실수, s 실수)으로 한다. 변환은 버림: 차속 0.1 km/h = ⌊v × 10⌋, 시각 ms = ⌊t × 1000⌋. 따라서 2.96 km/h → 29(자동 잠금 아님), 300.04 km/h → 범위 오류(DEC-007 구체화) | REV-001-F08 | 승인 | – |
| DEC-022 | 이력·상태 필드 | 결정 이력 필드: event_id, eval_time_ms, lock_left, lock_right, state, reason_code, input_validity, command_result (8개). 상태 응답: OEM-IF-006 4개 필드 + lock_left, lock_right, command_result | REV-001-F13, OEM-NFR-002, OEM-FR-004 | 승인 | – |
| DEC-023 | 상태 집합과 결정 규칙 | state ∈ {INIT, FAULT, DEGRADED, OFF, OVERRIDE, NORMAL}을 평가 주기마다 이 순서의 첫 성립 조건으로 정한다(SRS 3.3). input_validity ∈ {NONE, VALID, INVALID, STALE} | REV-001-F12, F13 | 승인 | – |
| DEC-024 | SPRINT-01 리뷰 생략 | SPRINT-01의 SWE.2, SWE.3 설계 단계는 리뷰어 리뷰 없이 진행한다. SWE.1 REV-001 결함은 조치하되 재확인 리뷰는 하지 않는다(CLAUDE.md 1.3 게이트의 이번 스프린트 예외) | 사용자 지시 "이번 이터레이션의 이후 단계에서는 리뷰는 수행하지 말고 진행해" (2026-12-11) | 승인 | – |
| DEC-025 | 스프린트 범위 요구사항 커버리지 | 스프린트 SWE.6의 요구사항 커버리지 100%(CLAUDE.md 2.1)는 그 스프린트 범위 파일(`docs/06_sw_verification/scope_SPRINT-nn.txt`)의 요구사항에 대해 판정한다(`run_tests.py system --scope`). SRS 전체 커버리지는 참고로 함께 보고하고, 마지막 스프린트(SPRINT-03, OEM G4)에서 SRS 전체 100%를 판정한다 | SPRINT-01 SWE.6: 구현 범위가 SRS 일부라 전체 기준으로는 항상 미달. CLAUDE.md 1.2 애자일 생명주기 | 승인 | – |

## 우선순위 표 (DEC-003, DEC-016 반영)

높은 순위의 조건이 성립하면 낮은 순위는 그 도어의 출력을 바꾸지 못한다. 도어별 조건(5, 9, 11)은 해당 도어에만 적용된다.

| 순위 | 조건 | 출력 | reason_code | 근거 |
|:---:|------|------|-------------|------|
| 1 | 충돌 CONFIRMED (재시작까지 유지) | 양쪽 RELEASE | CRASH_RELEASE | SR-001, DEC-005 |
| 2 | 충돌 PENDING | 직전 확정 출력 유지 | CRASH_PENDING | DEC-008, DEC-016 |
| 3 | sensor_fault TRUE | 직전 확정 출력 유지 | SENSOR_FAULT | SR-004 |
| 4 | 스냅샷 없음(INIT), stale, 필드 무효 | 직전 확정 출력 유지 | INIT / INPUT_STALE / INPUT_INVALID | SR-003, DEC-009, DEC-019 |
| 5 | 후측방 접근위험 TRUE (도어별) | 해당 도어 LOCK | APPROACH_RISK / APPROACH_OVERRIDE | SR-002, FR-003, DEC-004 |
| 6 | 화재 또는 과온 | 양쪽 RELEASE | FIRE / OVERTEMP | FR-005 |
| 7 | ignition_on FALSE | 양쪽 RELEASE | IGNITION_OFF | FR-007 |
| 8 | 성인 탑승 | 양쪽 RELEASE | ADULT_PRESENT | FR-005 |
| 9 | ISOFIX 연결 (도어별) | 해당 도어 LOCK | ISOFIX | FR-006 |
| 10 | 유효 차속 3.0 km/h 이상 | 양쪽 LOCK | AUTO_LOCK_SPEED | FR-002, DEC-011 |
| 11 | 운전자 명령 (도어별) | 선택한 도어에 적용 | DRIVER_COMMAND | FR-001, DEC-010 |
| 12 | 성립 조건 없음 | 직전 확정 출력 유지 | NO_CHANGE | SWR-030 |
