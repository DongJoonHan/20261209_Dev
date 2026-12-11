# 테스트 케이스 JSON 형식 (build_testcase_xlsx.py 입력)

UTF-8로 저장한다. 문자열 대신 리스트를 쓰면 셀 안에서 줄바꿈된다 (`procedure`는 리스트면 번호가 자동으로 붙는다).

```json
{
  "project": {
    "title": "VJ-ECL-2026 SW Verification 테스트 케이스 명세서",
    "name": "VJ-ECL-2026 전자식 차일드락 제어 SW",
    "test_level": "SWE.6 Software Verification",
    "basis_doc": "ENG-SWE1-001_SW 요구사항 명세서",
    "basis_version": "1.0 / BL-SWR-1.0",
    "environment": "PC/SIL (Python 3.12.11), REST API, Web 시뮬레이터, 주입 시계",
    "out_of_scope": "HIL, 실차, 타깃 ECU WCET — 명세 1.3 적용 경계",
    "common_preconditions": ["POST /api/reset {\"timestamp_s\": 0.0} → READY", "기본 스냅샷 S0: ignition_on=true, gear=P, ..."],
    "author": "",
    "created": "2026-12-10"
  },

  "requirements": [
    {
      "id": "SWR-003",
      "title": "차속 3 km/h 이상 시 양측 자동 LOCK",
      "text": "요구사항 원문 (선택)",
      "type": "functional",
      "asil": "QM",
      "verification_method": "UT/SIL",
      "iso25010": ""
    },
    {
      "id": "SWR-019",
      "title": "정상 제어결정 p95 ≤ 20 ms",
      "type": "non-functional",
      "iso25010": "성능 효율성 › 시간 반응성",
      "verification_method": "UT/SIL"
    }
  ],

  "test_design": [
    {
      "id": "TD-003-BVA",
      "technique": "경계값 분석",
      "requirement_ids": ["SWR-003"],
      "analysis": [
        "조건 식별: '유효 차속이 3 km/h 이상' → 순서형 입력 vehicle_speed_kph, 임계 3.0 (이상 = 경계 포함)",
        "정밀도: 명세 검증기준이 0.1 km/h 단위(2.9/3.0/3.1)를 사용 → step 0.1",
        "3-value BVA: 2.9(경계 아래, 출력 유지) / 3.0(경계, LOCK) / 3.1(경계 위, LOCK)",
        "3.1은 3.0과 같은 LOCK 동작이지만 명세 검증기준에 명시되어 있어 유지"
      ],
      "items": [
        {"id": "BV-003-1", "description": "경계 바로 아래", "value": "vehicle_speed_kph = 2.9", "category": "무효", "expected": "기존 출력 유지"},
        {"id": "BV-003-2", "description": "경계 (이상 → 포함)", "value": "vehicle_speed_kph = 3.0", "category": "유효", "expected": "50 ms 이내 양측 LOCK"},
        {"id": "BV-003-3", "description": "경계 바로 위", "value": "vehicle_speed_kph = 3.1", "category": "유효", "expected": "50 ms 이내 양측 LOCK"}
      ]
    },
    {
      "id": "TD-004-EP",
      "technique": "동치 분할",
      "requirement_ids": ["SWR-004"],
      "analysis": ["입력 gear 열거값을 처리 방식으로 분할: 해제 허용(P/N) / 해제 불가(R/D) / 형식 오류", "..."],
      "items": [
        {"id": "EC-004-1", "description": "해제 허용 기어", "value": "gear ∈ {P, N}", "category": "유효", "expected": "RELEASE 적용"},
        {"id": "EC-004-3", "description": "열거 밖 값", "value": "gear = X", "category": "무효", "expected": "HTTP 400", "excluded_reason": "TC-F-013-04 가 같은 클래스를 확인 (데이터 사전 공통 규칙)"}
      ]
    }
  ],

  "pict_models": [
    {
      "id": "PW-01",
      "title": "수동 명령 source × scope × gear",
      "requirement_ids": ["SWR-001", "SWR-002", "SWR-004"],
      "rationale": "4×3×2×4 = 96 전수 조합 → 2-way로 축소. 파라미터 간 3-way 상호작용 근거 없음",
      "result_file": "pw_PW-01.json"
    }
  ],

  "test_cases": [
    {
      "id": "TC-F-003-01",
      "type": "functional",
      "basis_ids": ["SWR-003"],
      "objective": "경계값 3.0 km/h(경계 포함)에서 양측 자동 LOCK 확인",
      "limitations": "차속은 정규화된 합성 신호로 주입. 실제 차속 센서 지연은 범위 밖",
      "preconditions": ["서비스 초기화(POST /api/reset)", "ignition_on=true, gear=D, 양측 RELEASE 상태"],
      "inputs": {"vehicle_speed_kph": 3.0, "gear": "D", "command": "null"},
      "procedure": ["POST /api/evaluate 로 입력 전송", "응답의 left/right 출력 확인", "GET /api/events?limit=1 로 이유 확인"],
      "expected": ["left=LOCK, right=LOCK", "평가 시각 기준 50 ms 이내 적용", "state=LOCKED"],
      "technique": "경계값 분석",
      "derivation_ids": ["BV-003-2"],
      "polarity": "긍정",
      "case_kind": "일반",
      "proposal": false
    },
    {
      "id": "TC-F-PW01-05",
      "type": "functional",
      "basis_ids": ["SWR-002", "SWR-004"],
      "objective": "PICT PW-01 5행 조합",
      "technique": "페어와이즈, 동치 분할",
      "pairwise": {"model": "PW-01", "row": 5},
      "...": "나머지 필수 항목"
    },
    {
      "id": "TC-N-019-01",
      "type": "non-functional",
      "basis_ids": ["SWR-019", "CON-003"],
      "quality_characteristic": "성능 효율성",
      "sub_characteristic": "시간 반응성",
      "measurement": "time.perf_counter_ns 로 evaluate_control 1회 경과시간, 고정 입력 10,000회, inclusive p95 계산, JUnit property 기록",
      "acceptance_criteria": "p95 ≤ 20 ms, 표본 수 = 10,000",
      "case_kind": "일반",
      "...": "나머지 필수 항목"
    }
  ],

  "proposals": [
    {
      "id": "P-01",
      "technique": "상태 전이 (1-switch)",
      "rationale": "OVERRIDE_PENDING → LOCKED → READY 연속 전이에서 창 초기화 누락 결함 위험",
      "requirement_ids": ["SWR-006"],
      "test_case_ids": ["TC-F-006-P1"]
    }
  ]
}
```

## 필드 규칙

| 필드 | 필수 | 값 |
|---|---|---|
| `id` | O | 고유. 권장: `TC-F-<요구번호>-<nn>` (기능), `TC-N-<요구번호>-<nn>` (비기능), 페어와이즈 `TC-F-PW<모델>-<행>`, 제안 `...-P<n>` |
| `type` | O | `functional` → 기능 시트, `non-functional` → 비기능 시트 |
| `basis_ids` | O | `requirements[].id` 중 하나 이상 |
| `objective`, `limitations`, `preconditions`, `inputs`, `procedure`, `expected` | O | 비우지 않는다. 제한 사항이 정말 없으면 "해당 없음"이라고 쓴다 |
| `technique` | O | references/test-design.md 10절의 이름, 쉼표 구분 |
| `derivation_ids` | 구조적 기법이면 O | 이 케이스가 나온 `test_design[].items[].id`. 동치 분할·경계값 분석·결정 테이블·상태 전이·원인-결과 그래프를 `technique`에 적었으면 그 기법 블록의 항목을 하나 이상 가리켜야 한다 |
| `derivation` | - | 항목 ID로 설명되지 않는 근거를 짧게 (예: 오류 추정 근거, 측정 설계 근거). `derivation_ids`/`pairwise`가 없으면 필수 |
| `polarity` | O | `긍정` / `부정` |
| `case_kind` | - | `일반`(기본) / `엣지` / `스트레스` |
| `proposal` | - | `true`면 시트 맨 끝으로 가고 "제안" 표시, 커버리지 산정에서 제외 |
| `proposal_ref` | - | 제안 케이스가 속한 `proposals[].id` |
| `pairwise` | 페어와이즈면 O | `{"model": "PW-01", "row": n}` — n은 PICT 결과 1부터 |
| `quality_characteristic`, `sub_characteristic`, `measurement`, `acceptance_criteria` | 비기능이면 O | references/iso25010-nfr.md 참조 |

## test_design 규칙

| 필드 | 필수 | 값 |
|---|---|---|
| `id` | O | 권장: `TD-<요구번호>-<EP/BVA/DT/ST/CEG>` |
| `technique` | O | 기법명 하나 (블록 하나 = 기법 하나) |
| `requirement_ids` | O | 이 분석이 다루는 요구사항 |
| `analysis` | O | 도출 과정. 리스트면 번호가 붙는다. references/test-design.md 11절의 단계대로 쓴다 |
| `items[].id` | O | 고유. 권장: 동치 클래스 `EC-`, 경계 `BV-`, 결정 규칙 `DT-`, 전이 `ST-` + 요구번호 + 순번 |
| `items[].description` | O | 클래스·경계·규칙·전이 설명 |
| `items[].value` | - | 조건식 또는 대표값 |
| `items[].category` | - | `유효`/`무효`(EP·BVA), `규칙`(DT), `유효 전이`/`무효 전이`(ST) 등 |
| `items[].expected` | - | 이 항목에서 기대되는 동작 |
| `items[].excluded_reason` | 케이스가 없으면 O | 케이스로 옮기지 않은 이유 (다른 케이스가 같은 클래스 확인, 물리적으로 불가능한 조합 등) |

케이스와 항목의 연결은 케이스의 `derivation_ids`로만 적는다. Excel의 테스트 설계 시트에서 항목별 TC ID는 자동으로 역산된다.

실제 출력값, 테스트 날짜, 통과 여부는 실행 시 기입하는 칸이라 JSON에 넣지 않는다. Excel에는 빈 칸(노란색)으로 만들어지고, 통과 여부에는 Pass/Fail/Blocked/N/A 드롭다운이 걸린다.

`pict_models[]`는 `result_file`(pict_tool.py 결과 JSON 경로, spec 파일 기준 상대경로 가능) 대신 `rows`, `parameters`, `model`, `command`를 직접 넣어도 된다.
