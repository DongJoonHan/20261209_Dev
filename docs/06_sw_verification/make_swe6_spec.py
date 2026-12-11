"""Build the SWE.6 test case spec JSON for SPRINT-01 from test/system and the design below.

Usage: python docs/06_sw_verification/make_swe6_spec.py  -> docs/06_sw_verification/swe6_spec_SPRINT-01.json
The test ID in test/system equals the TC ID in the Excel file (ST-nnn).
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "test" / "system" / "test_system_sprint01.cpp"
OUT = ROOT / "docs" / "06_sw_verification" / "swe6_spec_SPRINT-01.json"

REQS = [
    ("SWR-001", "유효한 LOCK 명령: 선택 도어 LOCK", "functional", "QM"),
    ("SWR-002", "유효한 RELEASE 명령: 선택 도어 RELEASE", "functional", "QM"),
    ("SWR-003", "유효 차속 ≥ 3.0 km/h: 두 도어 LOCK", "functional", "QM"),
    ("SWR-004", "상위 순위 조건 도어에는 명령 미반영, REJECTED/PARTIAL", "functional", "QM"),
    ("SWR-013", "stale(200 ms 초과): DEGRADED, STALE, 출력 유지", "functional", "ASIL B"),
    ("SWR-020", "ignition_on FALSE: 두 도어 RELEASE", "functional", "QM"),
    ("SWR-022", "무효 필드: DEGRADED, INVALID, 출력 유지", "functional", "ASIL B"),
    ("SWR-023", "무효 명령: 미반영, INVALID", "functional", "QM"),
    ("SWR-024", "DEGRADED에서 유효 스냅샷: 그 주기에 재결정", "functional", "ASIL B"),
    ("SWR-025", "도어별 최고 순위 조건으로 결정", "functional", "ASIL B"),
    ("SWR-026", "시작 상태 RELEASE, INIT, NONE, INIT", "functional", "ASIL B"),
    ("SWR-030", "조건 없음: 출력 유지, NO_CHANGE", "functional", "ASIL B"),
    ("SWR-032", "스냅샷 시각 무효 조건", "functional", "ASIL B"),
    ("SWR-033", "state를 SRS 3.3 순서로 결정", "functional", "ASIL B"),
    ("SWR-034", "명령은 받은 주기에만 적용", "functional", "ASIL B"),
    ("NFR-Q-002", "stale 성립부터 DEGRADED까지 ≤ 100 ms", "non-functional", "ASIL B"),
    ("NFR-Q-006", "입력 이상 시 출력 불변 (페일 세이프)", "non-functional", "ASIL B"),
]

# ST id -> (type, technique, derivation ids, polarity, case kind)
META = {
    "ST-001": ("functional", "동치 분할", ["EC-001-1", "EC-023-0"], "긍정", "일반"),
    "ST-002": ("functional", "동치 분할", ["EC-001-2"], "긍정", "일반"),
    "ST-003": ("functional", "동치 분할", ["EC-023-1"], "부정", "일반"),
    "ST-004": ("functional", "동치 분할", ["EC-023-2"], "부정", "일반"),
    "ST-005": ("functional", "동치 분할", ["EC-023-3"], "부정", "일반"),
    "ST-006": ("functional", "동치 분할", ["EC-023-4"], "부정", "일반"),
    "ST-007": ("functional", "결정 테이블", ["DT-025-2"], "부정", "일반"),
    "ST-008": ("functional", "결정 테이블", ["DT-025-3"], "부정", "일반"),
    "ST-009": ("functional", "경계값 분석, 상태 전이", ["BV-003-1", "TR-003-1"], "긍정", "일반"),
    "ST-010": ("functional", "경계값 분석", ["BV-003-3"], "긍정", "일반"),
    "ST-011": ("functional", "경계값 분석", ["BV-003-4", "BV-022-2"], "긍정", "엣지"),
    "ST-012": ("functional", "경계값 분석", ["BV-003-1", "BV-003-2"], "부정", "엣지"),
    "ST-013": ("functional", "경계값 분석", ["BV-013-1", "BV-013-2"], "긍정", "일반"),
    "ST-014": ("functional", "동치 분할", ["EC-013-1"], "부정", "일반"),
    "ST-015": ("functional", "동치 분할", ["EC-020-1"], "긍정", "일반"),
    "ST-016": ("functional", "동치 분할", ["EC-020-2", "EC-022-7"], "부정", "일반"),
    "ST-017": ("functional", "경계값 분석", ["BV-022-3"], "부정", "일반"),
    "ST-018": ("functional", "경계값 분석", ["BV-022-4"], "부정", "일반"),
    "ST-019": ("functional", "동치 분할", ["EC-022-1"], "부정", "일반"),
    "ST-020": ("functional", "동치 분할", ["EC-022-2"], "부정", "일반"),
    "ST-021": ("functional", "동치 분할", ["EC-022-3"], "부정", "일반"),
    "ST-022": ("functional", "동치 분할", ["EC-022-4"], "부정", "일반"),
    "ST-023": ("functional", "동치 분할", ["EC-022-5"], "부정", "일반"),
    "ST-024": ("functional", "경계값 분석", ["BV-022-1", "BV-022-2"], "긍정", "엣지"),
    "ST-025": ("functional", "상태 전이", ["TR-024-1", "TR-024-2"], "긍정", "일반"),
    "ST-026": ("functional", "상태 전이", ["TR-024-3"], "부정", "일반"),
    "ST-027": ("functional", "경계값 분석", ["BV-032-1"], "부정", "일반"),
    "ST-028": ("functional", "경계값 분석", ["BV-032-3"], "부정", "일반"),
    "ST-029": ("functional", "경계값 분석", ["BV-032-4"], "부정", "일반"),
    "ST-030": ("functional", "동치 분할", ["EC-032-1"], "부정", "일반"),
    "ST-031": ("functional", "경계값 분석", ["BV-032-2"], "긍정", "엣지"),
    "ST-032": ("functional", "경계값 분석", ["BV-032-5"], "긍정", "엣지"),
    "ST-033": ("functional", "결정 테이블", ["DT-025-2", "DT-025-3", "DT-025-4"], "긍정", "일반"),
    "ST-034": ("functional", "결정 테이블", ["DT-025-1"], "부정", "일반"),
    "ST-035": ("functional", "상태 전이", ["TR-033-1"], "긍정", "일반"),
    "ST-036": ("functional", "경계값 분석", ["BV-026-1", "BV-026-2"], "부정", "일반"),
    "ST-037": ("functional", "결정 테이블", ["DT-025-5"], "긍정", "일반"),
    "ST-038": ("functional", "결정 테이블", ["DT-025-6"], "부정", "일반"),
    "ST-039": ("functional", "상태 전이", ["TR-033-2", "TR-033-3", "TR-033-4", "TR-033-5"], "긍정", "일반"),
    "ST-040": ("functional", "결정 테이블", ["DT-033-1", "DT-033-2"], "부정", "일반"),
    "ST-041": ("functional", "상태 전이", ["TR-034-1"], "부정", "일반"),
    "ST-042": ("functional", "상태 전이", ["TR-034-2"], "긍정", "일반"),
    "ST-043": ("non-functional", "성능 측정", [], "긍정", "일반"),
    "ST-044": ("non-functional", "스트레스 시험, 결함 주입", [], "부정", "스트레스"),
}

NFR = {
    "ST-043": dict(quality_characteristic="성능 효율성", sub_characteristic="시간 반응성",
                   measurement="PC/SIL 고정 시계(논리 시간). 스냅샷 시각 위상 k = 0~19 ms 20가지, 위상마다 20 ms 주기로 DEGRADED가 처음 보고된 평가 시각 T를 찾아 지연 = T − (스냅샷 시각 + 200 ms) 계산. 최댓값을 Google Test 속성 max_stale_delay_ms로 기록",
                   acceptance_criteria="20가지 위상 모두 지연 ≤ 100 ms (요구), 최대 지연 ≤ 20 ms (설계 목표), 표본 20",
                   derivation="SWA 5.3 타이밍 예산: 최악 지연은 1 평가 주기. 위상을 바꿔 최악값을 찾음"),
    "ST-044": dict(quality_characteristic="안전성", sub_characteristic="페일 세이프",
                   measurement="LOCK/LOCK 상태에서 이상 입력 10,000 주기(무효 필드 + 해제 명령, 과거 시각 스냅샷, 스냅샷 없음을 번갈아)를 주입하고 출력 변경 횟수를 센다. 결과를 Google Test 속성 output_changes로 기록",
                   acceptance_criteria="출력 변경 0회, 이상 스냅샷 주기와 220 ms 이후 주기 모두 DEGRADED, 해제 명령 모두 REJECTED",
                   derivation="NFR-Q-006 측정 방법(이상 주입 시 출력 변경 횟수)을 고빈도로 반복해 저하 없이 유지되는지 확인"),
}

DESIGN = [
    dict(id="TD-001-EP", technique="동치 분할", requirement_ids=["SWR-001", "SWR-002", "SWR-023"],
         analysis=["입력 식별: 운전자 명령 side, action, source (SRS 3.1 OEM-IF-004)",
                   "분할 기준: 명령이 반영되는가(유효) / 거절되는가(무효, SWR-023)",
                   "유효 클래스: side 3 × source 4 × action 2 = 24조합. 조합 수가 작아 페어와이즈 없이 전수 실행",
                   "무효 클래스: side 미등록, action 미등록, source 미등록, 필드 누락 → 한 케이스에 하나씩"],
         items=[dict(id="EC-001-1", description="유효 LOCK 명령 12조합", value="side ∈ {left,right,all}, source ∈ 4종, action=lock", category="유효", expected="선택 도어 LOCK, APPLIED"),
                dict(id="EC-001-2", description="유효 RELEASE 명령 12조합", value="action=unlock", category="유효", expected="선택 도어 RELEASE, APPLIED"),
                dict(id="EC-023-0", description="등록된 값만 가진 명령은 거절되지 않음", value="EC-001-1과 같음", category="유효", expected="INVALID 아님"),
                dict(id="EC-023-1", description="side 미등록", value="side = middle", category="무효", expected="INVALID, 출력·state·validity 불변"),
                dict(id="EC-023-2", description="action 미등록", value="action = toggle", category="무효", expected="INVALID"),
                dict(id="EC-023-3", description="source 미등록", value="source = sms", category="무효", expected="INVALID"),
                dict(id="EC-023-4", description="필드 누락", value="action 없음", category="무효", expected="INVALID")]),
    dict(id="TD-003-BVA", technique="경계값 분석", requirement_ids=["SWR-003", "SWR-004"],
         analysis=["경계 식별: '유효 차속이 3.0 km/h 이상' → 임계 3.0 포함, 범위 0.0~300.0",
                   "정밀도: SRS 검증기준 2.9/2.96/3.0/300.0, 변환은 0.1 km/h 버림(DEC-021)",
                   "선택 값: 2.9(아래), 2.96(버림 후 2.9), 3.0(경계), 300.0(상한)",
                   "생략: 3.1은 3.0과 같은 동작이고 SRS 검증기준에 없어 제외"],
         items=[dict(id="BV-003-1", description="경계 아래", value="2.9 km/h", category="무효", expected="출력 변화 없음"),
                dict(id="BV-003-2", description="버림으로 경계 아래가 되는 값", value="2.96 km/h", category="무효", expected="출력 변화 없음"),
                dict(id="BV-003-3", description="경계", value="3.0 km/h", category="유효", expected="1번째 주기에 LOCK/LOCK"),
                dict(id="BV-003-4", description="범위 상한", value="300.0 km/h", category="유효", expected="LOCK/LOCK"),
                dict(id="BV-003-5", description="경계 위", value="3.1 km/h", category="유효", expected="LOCK/LOCK", excluded_reason="BV-003-3과 같은 동작, SRS 검증기준 밖")]),
    dict(id="TD-013-BVA", technique="경계값 분석", requirement_ids=["SWR-013", "NFR-Q-002"],
         analysis=["경계 식별: 마지막 유효 스냅샷 시각 t, 'now − t > 200 ms'이면 stale",
                   "정밀도: 평가 주기 20 ms (DEC-006) → t+200(아직 신선), t+220(첫 stale 주기)",
                   "유효 클래스(신선): 매 주기 스냅샷"],
         items=[dict(id="BV-013-1", description="한계", value="now = t+200", category="유효", expected="NORMAL, VALID"),
                dict(id="BV-013-2", description="한계 넘은 첫 주기", value="now = t+220", category="무효", expected="DEGRADED, STALE, INPUT_STALE, 출력 유지")]),
    dict(id="TD-013-EP", technique="동치 분할", requirement_ids=["SWR-013"],
         analysis=["입력 식별: 스냅샷 도착 간격", "클래스: 신선(매 주기 도착) / stale(200 ms 초과, TD-013-BVA)"],
         items=[
                dict(id="EC-013-1", description="매 주기 스냅샷(신선)", value="20 ms마다 S0, 1 s", category="유효", expected="계속 NORMAL")]),
    dict(id="TD-020-EP", technique="동치 분할", requirement_ids=["SWR-020"],
         analysis=["입력 식별: ignition_on (OEM-IF-009)", "클래스: 유효 FALSE / 유효 TRUE / 무효(누락)",
                   "TRUE는 다른 모든 케이스의 기본 입력이라 따로 만들지 않음"],
         items=[dict(id="EC-020-1", description="유효 FALSE", value="ignition_on = false", category="유효", expected="RELEASE/RELEASE, OFF"),
                dict(id="EC-020-2", description="누락", value="ignition_on 없음", category="무효", expected="출력 유지, DEGRADED"),
                dict(id="EC-020-3", description="유효 TRUE", value="ignition_on = true", category="유효", expected="해제 없음", excluded_reason="모든 케이스의 기본 스냅샷 S0이 확인")]),
    dict(id="TD-022-EP", technique="동치 분할", requirement_ids=["SWR-022"],
         analysis=["입력 식별: crash_status, sensor_fault 외 스냅샷 필드와 crash_status 미정 값(SRS 3.1, SWR-022 검증기준)",
                   "분할 기준: 필드가 유효한가 / 누락·형식·범위 오류",
                   "무효 클래스는 케이스 하나에 하나씩. 무효 스냅샷에 ignition_on=false를 함께 넣어, 스냅샷이 잘못 쓰이면 출력이 RELEASE로 바뀌도록 함(판별력)"],
         items=[dict(id="EC-022-1", description="차속 숫자 아님", value="vehicle_speed_kph = \"fast\"", category="무효", expected="DEGRADED, INVALID, 출력 유지"),
                dict(id="EC-022-2", description="gear 미정 값", value="gear = X", category="무효", expected="같음"),
                dict(id="EC-022-3", description="불리언 아닌 접근위험", value="rear_left_approach_risk = \"yes\"", category="무효", expected="같음"),
                dict(id="EC-022-4", description="crash_status 미정 값", value="crash_status = MAYBE", category="무효", expected="같음"),
                dict(id="EC-022-5", description="필드 누락", value="fire_detected 없음", category="무효", expected="같음"),
                dict(id="EC-022-6", description="sensor_fault 무효", value="sensor_fault 없음", category="무효", expected="같음", excluded_reason="sensor_fault 평가(SWR-021)는 SPRINT-02 범위. 단위 테스트 UT-InputValidator-004가 필드 유효성 확인"),
                dict(id="EC-022-7", description="ignition_on 누락", value="ignition_on 없음", category="무효", expected="같음")]),
    dict(id="TD-022-BVA", technique="경계값 분석", requirement_ids=["SWR-022", "SWR-003"],
         analysis=["경계 식별: 차속 범위 0.0~300.0 km/h, 변환 전 값으로 검사(DEC-021)",
                   "정밀도: SRS 검증기준 -0.04, 300.04 (0.1 단위로 버리면 범위 안이 되는 값)"],
         items=[dict(id="BV-022-1", description="하한", value="0.0", category="유효", expected="VALID"),
                dict(id="BV-022-2", description="상한", value="300.0", category="유효", expected="VALID"),
                dict(id="BV-022-3", description="상한 위", value="300.04", category="무효", expected="INVALID"),
                dict(id="BV-022-4", description="하한 아래", value="-0.04", category="무효", expected="INVALID")]),
    dict(id="TD-032-BVA", technique="경계값 분석", requirement_ids=["SWR-032"],
         analysis=["경계 식별: 마지막 유효 시각(이상이면 유효), now_ms(이하이면 유효), 범위 0~4,294,967.295 s",
                   "값 선택: SRS 검증기준 999/1,000 ms, 2,001 ms(now 2,000), -0.001 s, 최댓값",
                   "관찰: 무효 스냅샷이 마지막 유효 시각을 바꾸지 않았는지는 이후 stale 판정 시각으로 확인"],
         items=[dict(id="BV-032-1", description="마지막 유효 − 1 ms", value="1,000 후 999 ms", category="무효", expected="INVALID, 마지막 유효 시각 1,000 유지"),
                dict(id="BV-032-2", description="마지막 유효와 같은 시각", value="1,000 ms", category="유효", expected="VALID"),
                dict(id="BV-032-3", description="now + 1 ms", value="now 2,000, 2,001 ms", category="무효", expected="INVALID"),
                dict(id="BV-032-4", description="하한 아래", value="-0.001 s", category="무효", expected="INVALID"),
                dict(id="BV-032-5", description="상한", value="4,294,967.295 s", category="유효", expected="VALID")]),
    dict(id="TD-032-EP", technique="동치 분할", requirement_ids=["SWR-032"],
         analysis=["입력 식별: source_timestamp_s 존재 여부", "무효 클래스: 누락 (범위·순서 경계는 TD-032-BVA)"],
         items=[
                dict(id="EC-032-1", description="시각 누락", value="source_timestamp_s 없음", category="무효", expected="INVALID")]),
    dict(id="TD-025-DT", technique="결정 테이블", requirement_ids=["SWR-025", "SWR-004", "SWR-020", "SWR-030"],
         analysis=["조건 식별: SPRINT-01에 구현된 순위 4(입력 이상), 7(ignition off), 10(차속), 11(명령), 12(없음)",
                   "규칙: 인접 순위 쌍을 동시에 성립시켜 높은 순위가 이기는지 확인",
                   "순위 1~3, 5, 6, 8, 9 조합은 SPRINT-02에서 추가"],
         items=[dict(id="DT-025-1", description="4 vs 7·10·11", category="규칙", expected="출력 유지, INPUT_INVALID, REJECTED"),
                dict(id="DT-025-2", description="7 vs 10·11", category="규칙", expected="RELEASE, IGNITION_OFF, REJECTED"),
                dict(id="DT-025-3", description="10 vs 11", category="규칙", expected="LOCK, AUTO_LOCK_SPEED, REJECTED"),
                dict(id="DT-025-4", description="11 vs 12 (도어 간)", category="규칙", expected="명령 도어만 변경, DRIVER_COMMAND"),
                dict(id="DT-025-5", description="12 단독", category="규칙", expected="출력 유지, NO_CHANGE"),
                dict(id="DT-025-6", description="10 단독 (유지 대신 결정)", category="규칙", expected="LOCK, AUTO_LOCK_SPEED"),
                dict(id="DT-025-7", description="순위 1~3, 5, 6, 8, 9 관련 규칙", category="규칙", excluded_reason="SPRINT-02 범위(충돌, 접근위험, sensor fault, 화재·과온·성인, ISOFIX)")]),
    dict(id="TD-033-ST", technique="상태 전이", requirement_ids=["SWR-033", "SWR-026", "SWR-024", "SWR-034"],
         analysis=["상태: INIT, NORMAL, OFF, DEGRADED (FAULT, OVERRIDE는 SPRINT-02)",
                   "전이: 시작, 유효 스냅샷, ignition off/on, 무효 스냅샷, 회복",
                   "명령 수명: 명령은 받은 주기에만 존재하는 이벤트로 모델링"],
         items=[dict(id="TR-033-1", description="시작 → INIT", category="유효 전이", expected="RELEASE/RELEASE, INIT, NONE"),
                dict(id="TR-033-2", description="INIT → NORMAL", category="유효 전이", expected="NORMAL"),
                dict(id="TR-033-3", description="NORMAL → OFF", category="유효 전이", expected="OFF"),
                dict(id="TR-033-4", description="OFF → NORMAL", category="유효 전이", expected="NORMAL"),
                dict(id="TR-033-5", description="NORMAL → DEGRADED → NORMAL", category="유효 전이", expected="DEGRADED, NORMAL"),
                dict(id="TR-033-6", description="FAULT, OVERRIDE 관련 전이", category="유효 전이", excluded_reason="SPRINT-02 범위"),
                dict(id="TR-024-1", description="DEGRADED → NORMAL (조건 없음)", category="유효 전이", expected="같은 주기 NORMAL, NO_CHANGE"),
                dict(id="TR-024-2", description="DEGRADED → NORMAL (차속 3.0)", category="유효 전이", expected="같은 주기 LOCK/LOCK"),
                dict(id="TR-024-3", description="DEGRADED → DEGRADED (무효 반복)", category="유효 전이", expected="출력 유지"),
                dict(id="TR-034-1", description="DEGRADED 주기 명령 → 회복 주기", category="무효 전이", expected="명령 미적용, NONE"),
                dict(id="TR-034-2", description="명령 주기 → 다음 주기", category="유효 전이", expected="APPLIED 후 NONE"),
                dict(id="TR-003-1", description="3.0 → 2.9 km/h 후 RELEASE 명령 적용(히스테리시스 없음)", category="유효 전이", expected="RELEASE, APPLIED")]),
    dict(id="TD-033-DT", technique="결정 테이블", requirement_ids=["SWR-033"],
         analysis=["SRS 3.3 표 순서(처음 성립하는 조건)를 인접 쌍으로 확인", "SPRINT-01 범위 쌍: INIT-DEGRADED, DEGRADED-OFF"],
         items=[dict(id="DT-033-1", description="INIT과 무효 스냅샷 동시", category="규칙", expected="INIT"),
                dict(id="DT-033-2", description="DEGRADED와 OFF 동시", category="규칙", expected="DEGRADED"),
                dict(id="DT-033-3", description="FAULT·OVERRIDE 포함 쌍", category="규칙", excluded_reason="SPRINT-02 범위")]),
    dict(id="TD-026-BVA", technique="경계값 분석", requirement_ids=["SWR-026", "SWR-033"],
         analysis=["경계 식별: 시작 후 200 ms 창(포함)", "값: 200 ms(창 안), 220 ms(창 후 첫 주기)"],
         items=[dict(id="BV-026-1", description="창 끝", value="now = 200", category="유효", expected="INIT"),
                dict(id="BV-026-2", description="창 후 첫 주기", value="now = 220", category="무효", expected="DEGRADED, RELEASE 유지")]),
]


def blocks():
    """Yield (id, fields) for every @test block of the system test file."""
    text = SRC.read_text(encoding="utf-8")
    for m in re.finditer(r"/\*\*((?:(?!\*/).)*)\*/\s*TEST_F", text, re.S):
        doc = m.group(1)
        tid = re.search(r"@test (ST-\d+)", doc).group(1)
        def sect(name):
            mm = re.search(rf"@par {name}\s*\n(.*?)(?=\n \* @|\Z)", doc, re.S)
            return " ".join(l.strip(" *") for l in mm.group(1).splitlines()).strip() if mm else ""
        purpose = re.search(r"@brief Purpose: (.*?)\n \* @", doc, re.S).group(1)
        trace = re.findall(r"SWR-\d{3}|NFR-[QLC]-\d{3}", re.search(r"@trace (.*)", doc).group(1))
        yield tid, dict(objective=" ".join(purpose.split()), inputs=sect("Input"),
                        procedure=sect("Procedure"), expected=sect("Expected"), trace=trace)


def main():
    """Write the spec JSON."""
    cases = []
    for tid, b in blocks():
        typ, tech, der, pol, kind = META[tid]
        steps = [s.strip() for s in re.split(r"\s*\d+\.\s+", b["procedure"]) if s.strip()]
        case = dict(id=tid, type=typ, basis_ids=b["trace"], objective=b["objective"],
                    limitations="PC/SIL 논리 시간, IF-ChildLock 직접 호출(Web 시뮬레이터는 SPRINT-03). 실차 신호·구동기 피드백은 범위 밖(NFR-L-001, 003)",
                    preconditions=["공통 사전조건"], inputs=b["inputs"], procedure=steps or [b["procedure"]],
                    expected=b["expected"], technique=tech, polarity=pol, case_kind=kind)
        if der:
            case["derivation_ids"] = der
        if tid in NFR:
            case.update(NFR[tid])
        cases.append(case)
    spec = dict(
        project=dict(title="ECL SW Verification 테스트 케이스 명세서 (SPRINT-01)",
                     name="전자식 차일드락 제어 SW", test_level="SWE.6 Software Verification",
                     basis_doc="SRS-ECL (docs/01_requirements/SRS.md)", basis_version="0.2",
                     environment="PC/SIL: Docker claudecodeclang, Google Test, IF-ChildLock(ChildLock_Init/Step), 고정 논리 시계",
                     out_of_scope="SPRINT-02/03 요구사항(scope_SPRINT-01.txt 밖), 상태·이력 조회 API와 Web 시뮬레이터(SPRINT-03), HIL·실차",
                     common_preconditions=["ChildLock_Init(0) 후 20 ms 주기로 ChildLock_Step 호출",
                                           "기본 스냅샷 S0: vehicle_speed_kph=0.0, gear=P, crash_status=NONE, 접근위험 false, fire/overtemp/adult false, ISOFIX false, ignition_on=true, sensor_fault=false, source_timestamp_s=now",
                                           "테스트 코드: test/system/test_system_sprint01.cpp (TC ID = @test ID)"],
                     author="Claude Opus 5.5 (claude-opus-5-5)", created="2026-12-11"),
        requirements=[dict(id=i, title=t, type=ty, asil=a, verification_method="SWE.6 PC/SIL")
                      for i, t, ty, a in REQS],
        test_design=DESIGN, pict_models=[], test_cases=cases, proposals=[])
    OUT.write_text(json.dumps(spec, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"{len(cases)} cases -> {OUT}")


if __name__ == "__main__":
    main()
