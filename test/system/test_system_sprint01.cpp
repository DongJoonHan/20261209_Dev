/**
 * @file test_system_sprint01.cpp
 * @brief SWE.6 SW verification tests of SPRINT-01 (test basis: SRS-ECL 0.2).
 *
 * Black-box tests through IF-ChildLock only (ChildLock_Init, ChildLock_Step).
 * Common preconditions (docs/06_sw_verification/ECL_SWE6_SPRINT-01.xlsx, overview sheet):
 * ChildLock_Init(0); 20 ms evaluation cycles; base snapshot S0 = speed 0.0 km/h, gear P,
 * crash NONE, no approach risk, no fire/overtemp/adult/ISOFIX, ignition_on TRUE,
 * sensor_fault FALSE, source_timestamp = now. The test ID equals the Excel TC ID.
 * @trace IF-ChildLock
 */
#include <gtest/gtest.h>
#include "raw_builder.hpp"
extern "C" {
#include "childlock_if.h"
}

namespace {

/** @brief Raw speed in 0.001 km/h from km/h x 1000 (e.g. 2960 = 2.96 km/h). */
RawSnapshot_t S(uint32_t now, int32_t speed_mkph = 0)
{
    RawSnapshot_t s = rb::Snapshot(now);
    s.speed_mkph = rb::Present(speed_mkph);
    return s;
}

/** @brief Fixture: SW started at 0 ms. */
class Sprint01 : public ::testing::Test {
protected:
    void SetUp() override { ASSERT_EQ(E_OK, ChildLock_Init(0u)); }
    /** @brief One evaluation cycle; fails the test if the step is rejected. */
    Decision_t Step(uint32_t now, const RawSnapshot_t *s, const RawCommand_t *c = nullptr)
    {
        Decision_t d{};
        EXPECT_EQ(E_OK, ChildLock_Step(now, s, c, &d)) << now;
        return d;
    }
    /** @brief Snapshot-by-value convenience. */
    Decision_t Step(uint32_t now, RawSnapshot_t s, const RawCommand_t *c = nullptr) { return Step(now, &s, c); }
    /** @brief Brings both outputs to LOCK at 20 ms with a 3.0 km/h snapshot (last valid time 20). */
    void LockBothBySpeed()
    {
        Decision_t d = Step(20u, S(20u, 3000));
        ASSERT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
        ASSERT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    }
    /** @brief Expects outputs held at LOCK/LOCK with DEGRADED, INVALID, INPUT_INVALID. */
    static void ExpectInvalidHold(const Decision_t &d)
    {
        EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
        EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
        EXPECT_EQ(STATE_DEGRADED, d.state);
        EXPECT_EQ(VALIDITY_INVALID, d.input_validity);
        EXPECT_EQ(REASON_INPUT_INVALID, d.reason);
    }
    /** @brief After LOCK/LOCK, applies one invalid snapshot at 40 ms that would release if accepted. */
    void CheckInvalidSnapshot(void (*breakIt)(RawSnapshot_t &))
    {
        LockBothBySpeed();
        RawSnapshot_t s = S(40u);
        s.ignition_on = rb::Present(0); /* would release if the snapshot were used */
        breakIt(s);
        ExpectInvalidHold(Step(40u, s));
    }
};

} // namespace

/**
 * @test ST-001
 * @brief Purpose: a valid LOCK command locks exactly the selected doors for all 4 sources x 3 sides.
 * @par Input
 *   S0 at 20 ms with command (side, lock, source), side in {left, right, all}, source in {physical_button, avn, voice, mobile_app}
 * @par Procedure
 *   1. For each of 12 combinations: ChildLock_Init(0); ChildLock_Step(20, S0, command).
 * @par Expected
 *   selected doors LOCK, other door RELEASE; DRIVER_COMMAND; APPLIED (first cycle)
 * @par Technique
 *   Equivalence partitioning (EC-001-1, EC-023-0), exhaustive combination
 * @trace SWR-001, SWR-023
 */
TEST_F(Sprint01, ST001_DriverLockAllCombinations)
{
    for (int32_t side = 0; side <= 2; side++) {
        for (int32_t source = 0; source <= 3; source++) {
            ASSERT_EQ(E_OK, ChildLock_Init(0u));
            RawCommand_t c = rb::Command(side, rb::LOCK, source);
            Decision_t d = Step(20u, S(20u), &c);
            EXPECT_EQ(side != rb::RIGHT ? LOCK_LOCK : LOCK_RELEASE, d.lock[DOOR_LEFT]) << side << source;
            EXPECT_EQ(side != rb::LEFT ? LOCK_LOCK : LOCK_RELEASE, d.lock[DOOR_RIGHT]) << side << source;
            EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
            EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
        }
    }
}

/**
 * @test ST-002
 * @brief Purpose: a valid RELEASE command releases exactly the selected doors for all 4 sources x 3 sides.
 * @par Input
 *   20 ms: S0 + lock all; 40 ms: S0 + (side, unlock, source)
 * @par Procedure
 *   1. For each of 12 combinations: Init(0); Step(20, lock all); Step(40, unlock).
 * @par Expected
 *   at 40 ms selected doors RELEASE, other door LOCK; DRIVER_COMMAND; APPLIED
 * @par Technique
 *   Equivalence partitioning (EC-001-2), exhaustive combination
 * @trace SWR-002
 */
TEST_F(Sprint01, ST002_DriverReleaseAllCombinations)
{
    RawCommand_t lockAll = rb::Command(rb::ALL, rb::LOCK);
    for (int32_t side = 0; side <= 2; side++) {
        for (int32_t source = 0; source <= 3; source++) {
            ASSERT_EQ(E_OK, ChildLock_Init(0u));
            ASSERT_EQ(LOCK_LOCK, Step(20u, S(20u), &lockAll).lock[DOOR_LEFT]);
            RawCommand_t c = rb::Command(side, rb::UNLOCK, source);
            Decision_t d = Step(40u, S(40u), &c);
            EXPECT_EQ(side != rb::RIGHT ? LOCK_RELEASE : LOCK_LOCK, d.lock[DOOR_LEFT]) << side << source;
            EXPECT_EQ(side != rb::LEFT ? LOCK_RELEASE : LOCK_LOCK, d.lock[DOOR_RIGHT]) << side << source;
            EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
            EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
        }
    }
}

namespace {
/** @brief Shared check of an invalid command: outputs, state and validity unchanged, INVALID. */
void CheckInvalidCommand(const RawCommand_t &bad)
{
    Decision_t d{};
    RawCommand_t lockAll = rb::Command(rb::ALL, rb::LOCK);
    RawSnapshot_t s = S(20u);
    ASSERT_EQ(E_OK, ChildLock_Step(20u, &s, &lockAll, &d));
    s = S(40u);
    ASSERT_EQ(E_OK, ChildLock_Step(40u, &s, &bad, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(CMD_RESULT_INVALID, d.cmd_result);
}
} // namespace

/**
 * @test ST-003
 * @brief Purpose: side = "middle" is rejected as INVALID without changing outputs, state or input_validity.
 * @par Input
 *   20 ms: lock all; 40 ms: side = middle, action = unlock, source = physical_button
 * @par Procedure
 *   1. Step(20, S0, lock all). 2. Step(40, S0, invalid command).
 * @par Expected
 *   LOCK/LOCK, NORMAL, VALID, NO_CHANGE, INVALID
 * @par Technique
 *   Equivalence partitioning (EC-023-1, invalid class)
 * @trace SWR-023
 */
TEST_F(Sprint01, ST003_InvalidSide)
{
    CheckInvalidCommand(rb::Command(3, rb::UNLOCK));
}

/**
 * @test ST-004
 * @brief Purpose: action = "toggle" is rejected as INVALID.
 * @par Input
 *   20 ms: lock all; 40 ms: side = all, action = toggle
 * @par Procedure
 *   1. Step(20, S0, lock all). 2. Step(40, S0, invalid command).
 * @par Expected
 *   LOCK/LOCK, NORMAL, VALID, NO_CHANGE, INVALID
 * @par Technique
 *   Equivalence partitioning (EC-023-2, invalid class)
 * @trace SWR-023
 */
TEST_F(Sprint01, ST004_InvalidAction)
{
    CheckInvalidCommand(rb::Command(rb::ALL, 2));
}

/**
 * @test ST-005
 * @brief Purpose: source = "sms" is rejected as INVALID.
 * @par Input
 *   20 ms: lock all; 40 ms: side = all, action = unlock, source = sms
 * @par Procedure
 *   1. Step(20, S0, lock all). 2. Step(40, S0, invalid command).
 * @par Expected
 *   LOCK/LOCK, NORMAL, VALID, NO_CHANGE, INVALID
 * @par Technique
 *   Equivalence partitioning (EC-023-3, invalid class)
 * @trace SWR-023
 */
TEST_F(Sprint01, ST005_InvalidSource)
{
    CheckInvalidCommand(rb::Command(rb::ALL, rb::UNLOCK, 4));
}

/**
 * @test ST-006
 * @brief Purpose: a command with a missing field is rejected as INVALID.
 * @par Input
 *   20 ms: lock all; 40 ms: side = all, action missing, source = avn
 * @par Procedure
 *   1. Step(20, S0, lock all). 2. Step(40, S0, invalid command).
 * @par Expected
 *   LOCK/LOCK, NORMAL, VALID, NO_CHANGE, INVALID
 * @par Technique
 *   Equivalence partitioning (EC-023-4, invalid class)
 * @trace SWR-023
 */
TEST_F(Sprint01, ST006_MissingCommandField)
{
    CheckInvalidCommand(RawCommand_t{rb::Present(rb::ALL), rb::Missing(), rb::Present(1)});
}

/**
 * @test ST-007
 * @brief Purpose: a LOCK command is not applied while a higher-priority condition (ignition off) decides the doors.
 * @par Input
 *   20 ms: S0 with ignition_on = false + lock all
 * @par Procedure
 *   1. Step(20).
 * @par Expected
 *   RELEASE/RELEASE, IGNITION_OFF, REJECTED, state OFF
 * @par Technique
 *   Decision table (DT-025-2: priority 7 over 11)
 * @trace SWR-001, SWR-004, SWR-020
 */
TEST_F(Sprint01, ST007_LockRejectedByIgnitionOff)
{
    RawSnapshot_t s = S(20u);
    s.ignition_on = rb::Present(0);
    RawCommand_t c = rb::Command(rb::ALL, rb::LOCK);
    Decision_t d = Step(20u, s, &c);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_IGNITION_OFF, d.reason);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
    EXPECT_EQ(STATE_OFF, d.state);
}

/**
 * @test ST-008
 * @brief Purpose: a RELEASE command at 3.0 km/h is not applied (SWR-004 example).
 * @par Input
 *   20 ms: speed 3.0; 40 ms: speed 3.0 + unlock all
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK, AUTO_LOCK_SPEED, REJECTED
 * @par Technique
 *   Decision table (DT-025-3: priority 10 over 11)
 * @trace SWR-002, SWR-004
 */
TEST_F(Sprint01, ST008_ReleaseRejectedAtSpeed)
{
    LockBothBySpeed();
    RawCommand_t c = rb::Command(rb::ALL, rb::UNLOCK);
    Decision_t d = Step(40u, S(40u, 3000), &c);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
}

/**
 * @test ST-009
 * @brief Purpose: after speed drops from 3.0 to 2.9 km/h a RELEASE command is applied (no hysteresis).
 * @par Input
 *   20 ms: speed 3.0; 40 ms: speed 2.9 + unlock all
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   RELEASE/RELEASE, DRIVER_COMMAND, APPLIED
 * @par Technique
 *   Boundary value analysis (BV-003-1 after BV-003-3), state transition
 * @trace SWR-003, SWR-004
 */
TEST_F(Sprint01, ST009_ReleaseAppliedBelowThreshold)
{
    LockBothBySpeed();
    RawCommand_t c = rb::Command(rb::ALL, rb::UNLOCK);
    Decision_t d = Step(40u, S(40u, 2900), &c);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
}

/**
 * @test ST-010
 * @brief Purpose: at exactly 3.0 km/h both doors lock in the first cycle.
 * @par Input
 *   20 ms: vehicle_speed_kph = 3.0
 * @par Procedure
 *   1. Step(20).
 * @par Expected
 *   LOCK/LOCK, AUTO_LOCK_SPEED, NORMAL
 * @par Technique
 *   Boundary value analysis (BV-003-3)
 * @trace SWR-003
 */
TEST_F(Sprint01, ST010_AutoLockAtThreshold)
{
    Decision_t d = Step(20u, S(20u, 3000));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
    EXPECT_EQ(STATE_NORMAL, d.state);
}

/**
 * @test ST-011
 * @brief Purpose: at the range maximum 300.0 km/h the speed is valid and both doors lock.
 * @par Input
 *   20 ms: vehicle_speed_kph = 300.0
 * @par Procedure
 *   1. Step(20).
 * @par Expected
 *   LOCK/LOCK, AUTO_LOCK_SPEED, VALID
 * @par Technique
 *   Boundary value analysis (BV-003-4, BV-022-2)
 * @trace SWR-003, SWR-022
 */
TEST_F(Sprint01, ST011_AutoLockAtMaxSpeed)
{
    Decision_t d = Step(20u, S(20u, 300000));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
}

/**
 * @test ST-012
 * @brief Purpose: 2.9 km/h and 2.96 km/h (floored to 2.9) do not lock.
 * @par Input
 *   20 ms: speed 2.9; 40 ms: speed 2.96
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   both cycles RELEASE/RELEASE, NO_CHANGE
 * @par Technique
 *   Boundary value analysis (BV-003-1, BV-003-2)
 * @trace SWR-003
 */
TEST_F(Sprint01, ST012_NoLockBelowThreshold)
{
    for (int32_t speed : {2900, 2960}) {
        Decision_t d = Step(speed == 2900 ? 20u : 40u, S(speed == 2900 ? 20u : 40u, speed));
        EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]) << speed;
        EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]) << speed;
        EXPECT_EQ(REASON_NO_CHANGE, d.reason) << speed;
    }
}

/**
 * @test ST-013
 * @brief Purpose: stale is detected in the first cycle after 200 ms and the outputs are held.
 * @par Input
 *   20 ms: speed 3.0 (last valid t = 20); no snapshot at 220 and 240
 * @par Procedure
 *   1. Step(20). 2. Step(220, none). 3. Step(240, none).
 * @par Expected
 *   220 (t+200): NORMAL, VALID. 240 (t+220): DEGRADED, STALE, INPUT_STALE, LOCK/LOCK
 * @par Technique
 *   Boundary value analysis (BV-013-1, BV-013-2)
 * @trace SWR-013, NFR-Q-002
 */
TEST_F(Sprint01, ST013_StaleAfter200ms)
{
    LockBothBySpeed();
    Decision_t d = Step(220u, nullptr);
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
    d = Step(240u, nullptr);
    EXPECT_EQ(STATE_DEGRADED, d.state);
    EXPECT_EQ(VALIDITY_STALE, d.input_validity);
    EXPECT_EQ(REASON_INPUT_STALE, d.reason);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
}

/**
 * @test ST-014
 * @brief Purpose: with a snapshot every cycle the input never becomes stale.
 * @par Input
 *   S0 every 20 ms from 20 to 1000 ms
 * @par Procedure
 *   1. Step every 20 ms.
 * @par Expected
 *   every cycle NORMAL, VALID
 * @par Technique
 *   Equivalence partitioning (EC-013-1, fresh class)
 * @trace SWR-013
 */
TEST_F(Sprint01, ST014_FreshNeverStale)
{
    for (uint32_t now = 20u; now <= 1000u; now += 20u) {
        Decision_t d = Step(now, S(now));
        EXPECT_EQ(STATE_NORMAL, d.state) << now;
        EXPECT_EQ(VALIDITY_VALID, d.input_validity) << now;
    }
}

/**
 * @test ST-015
 * @brief Purpose: ignition off releases both doors in the first cycle.
 * @par Input
 *   20 ms: S0 + lock all; 40 ms: S0 with ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   40 ms: RELEASE/RELEASE, OFF, IGNITION_OFF
 * @par Technique
 *   Equivalence partitioning (EC-020-1)
 * @trace SWR-020, SWR-033
 */
TEST_F(Sprint01, ST015_IgnitionOffReleases)
{
    RawCommand_t c = rb::Command(rb::ALL, rb::LOCK);
    ASSERT_EQ(LOCK_LOCK, Step(20u, S(20u), &c).lock[DOOR_RIGHT]);
    RawSnapshot_t s = S(40u);
    s.ignition_on = rb::Present(0);
    Decision_t d = Step(40u, s);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(STATE_OFF, d.state);
    EXPECT_EQ(REASON_IGNITION_OFF, d.reason);
}

/**
 * @test ST-016
 * @brief Purpose: a missing ignition_on does not release (invalid input has priority 4).
 * @par Input
 *   20 ms: speed 3.0; 40 ms: S0 with ignition_on missing
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Equivalence partitioning (EC-020-2, EC-022-7)
 * @trace SWR-020, SWR-022
 */
TEST_F(Sprint01, ST016_IgnitionMissingHolds)
{
    LockBothBySpeed();
    RawSnapshot_t s = S(40u);
    s.ignition_on = rb::Missing();
    ExpectInvalidHold(Step(40u, s));
}

/**
 * @test ST-017
 * @brief Purpose: speed 300.04 km/h (over range before conversion) makes the snapshot invalid.
 * @par Input
 *   20 ms: speed 3.0; 40 ms: speed 300.04, ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK held, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Boundary value analysis (BV-022-3)
 * @trace SWR-022
 */
TEST_F(Sprint01, ST017_SpeedOverRange)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.speed_mkph = rb::Present(300040); });
}

/**
 * @test ST-018
 * @brief Purpose: speed -0.04 km/h makes the snapshot invalid.
 * @par Input
 *   20 ms: speed 3.0; 40 ms: speed -0.04, ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK held, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Boundary value analysis (BV-022-4)
 * @trace SWR-022
 */
TEST_F(Sprint01, ST018_SpeedNegative)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.speed_mkph = rb::Present(-40); });
}

/**
 * @test ST-019
 * @brief Purpose: a non-numeric speed makes the snapshot invalid.
 * @par Input
 *   20 ms: speed 3.0; 40 ms: vehicle_speed_kph = "fast" (bad format), ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK held, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Equivalence partitioning (EC-022-1)
 * @trace SWR-022
 */
TEST_F(Sprint01, ST019_SpeedNotNumeric)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.speed_mkph = rb::BadFormat(); });
}

/**
 * @test ST-020
 * @brief Purpose: gear = "X" makes the snapshot invalid.
 * @par Input
 *   20 ms: speed 3.0; 40 ms: gear = X, ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK held, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Equivalence partitioning (EC-022-2)
 * @trace SWR-022
 */
TEST_F(Sprint01, ST020_GearUnknown)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.gear = rb::Present(4); });
}

/**
 * @test ST-021
 * @brief Purpose: a non-boolean approach risk makes the snapshot invalid.
 * @par Input
 *   20 ms: speed 3.0; 40 ms: rear_left_approach_risk = "yes" (bad format), ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK held, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Equivalence partitioning (EC-022-3)
 * @trace SWR-022
 */
TEST_F(Sprint01, ST021_ApproachRiskNotBoolean)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.approach_risk[DOOR_LEFT] = rb::BadFormat(); });
}

/**
 * @test ST-022
 * @brief Purpose: an unknown crash_status makes the snapshot invalid (DEGRADED, INVALID).
 * @par Input
 *   20 ms: speed 3.0; 40 ms: crash_status = MAYBE (code 3), ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK held, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Equivalence partitioning (EC-022-4)
 * @trace SWR-022
 */
TEST_F(Sprint01, ST022_CrashStatusUnknown)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.crash_status = rb::Present(3); });
}

/**
 * @test ST-023
 * @brief Purpose: a missing field (fire_detected) makes the snapshot invalid.
 * @par Input
 *   20 ms: speed 3.0; 40 ms: fire_detected missing, ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK held, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Equivalence partitioning (EC-022-5)
 * @trace SWR-022
 */
TEST_F(Sprint01, ST023_FieldMissing)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.fire = rb::Missing(); });
}

/**
 * @test ST-024
 * @brief Purpose: speeds 0.0 and 300.0 km/h are valid range ends.
 * @par Input
 *   20 ms: speed 0.0; 40 ms: speed 300.0
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   20: NORMAL, VALID, NO_CHANGE. 40: VALID, LOCK/LOCK
 * @par Technique
 *   Boundary value analysis (BV-022-1, BV-022-2)
 * @trace SWR-022
 */
TEST_F(Sprint01, ST024_SpeedRangeEndsValid)
{
    Decision_t d = Step(20u, S(20u, 0));
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    d = Step(40u, S(40u, 300000));
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
}

/**
 * @test ST-025
 * @brief Purpose: a valid snapshot in DEGRADED restores NORMAL and re-decides outputs in the same cycle.
 * @par Input
 *   20 S0; 40 gear X; 60 S0; 80 gear X; 100 speed 3.0
 * @par Procedure
 *   1. Step each cycle.
 * @par Expected
 *   40 DEGRADED; 60 NORMAL, VALID, NO_CHANGE; 80 DEGRADED; 100 NORMAL, LOCK/LOCK, AUTO_LOCK_SPEED
 * @par Technique
 *   State transition (TR-024-1, TR-024-2)
 * @trace SWR-024
 */
TEST_F(Sprint01, ST025_RecoveryFromDegraded)
{
    RawSnapshot_t bad = S(40u);
    bad.gear = rb::Present(4);
    Step(20u, S(20u));
    EXPECT_EQ(STATE_DEGRADED, Step(40u, bad).state);
    Decision_t d = Step(60u, S(60u));
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    bad.timestamp.value_us = 80000;
    EXPECT_EQ(STATE_DEGRADED, Step(80u, bad).state);
    d = Step(100u, S(100u, 3000));
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
}

/**
 * @test ST-026
 * @brief Purpose: another invalid snapshot in DEGRADED keeps DEGRADED and the held outputs.
 * @par Input
 *   20 speed 3.0; 40 gear X; 60 gear X with speed 0 and ignition_on = false
 * @par Procedure
 *   1. Step each cycle.
 * @par Expected
 *   60: LOCK/LOCK, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   State transition (TR-024-3, DEGRADED self-transition)
 * @trace SWR-024, SWR-022
 */
TEST_F(Sprint01, ST026_StaysDegradedOnInvalid)
{
    LockBothBySpeed();
    RawSnapshot_t bad = S(40u);
    bad.gear = rb::Present(4);
    ExpectInvalidHold(Step(40u, bad));
    bad = S(60u);
    bad.gear = rb::Present(4);
    bad.ignition_on = rb::Present(0);
    ExpectInvalidHold(Step(60u, bad));
}

/**
 * @test ST-027
 * @brief Purpose: a snapshot older than the last valid one (999 ms after 1,000 ms) is invalid and does not move the last valid time.
 * @par Input
 *   1000: speed 3.0 at ts 1.000 s; 1100: ts 0.999 s, ignition_on = false; 1200 and 1220: no snapshot
 * @par Procedure
 *   1. Step(1000). 2. Step(1100). 3. Step(1200). 4. Step(1220).
 * @par Expected
 *   1100: LOCK/LOCK, DEGRADED, INVALID. 1200: VALID (1200 - 1000 = 200). 1220: STALE
 * @par Technique
 *   Boundary value analysis (BV-032-1)
 * @trace SWR-032
 */
TEST_F(Sprint01, ST027_TimestampOlderThanLast)
{
    ASSERT_EQ(LOCK_LOCK, Step(1000u, S(1000u, 3000)).lock[DOOR_LEFT]);
    RawSnapshot_t s = S(999u);
    s.ignition_on = rb::Present(0);
    ExpectInvalidHold(Step(1100u, s));
    EXPECT_EQ(VALIDITY_VALID, Step(1200u, nullptr).input_validity);
    EXPECT_EQ(VALIDITY_STALE, Step(1220u, nullptr).input_validity);
}

/**
 * @test ST-028
 * @brief Purpose: a snapshot time later than now (2,001 ms at now 2,000) is invalid.
 * @par Input
 *   1900: speed 3.0 at ts 1.900 s; 2000: ts 2.001 s, ignition_on = false; 2101: no snapshot
 * @par Procedure
 *   1. Step(1900). 2. Step(2000). 3. Step(2101).
 * @par Expected
 *   2000: LOCK/LOCK, DEGRADED, INVALID. 2101: STALE (last valid still 1900)
 * @par Technique
 *   Boundary value analysis (BV-032-3)
 * @trace SWR-032
 */
TEST_F(Sprint01, ST028_TimestampInFuture)
{
    ASSERT_EQ(LOCK_LOCK, Step(1900u, S(1900u, 3000)).lock[DOOR_LEFT]);
    RawSnapshot_t s = S(2001u);
    s.ignition_on = rb::Present(0);
    ExpectInvalidHold(Step(2000u, s));
    EXPECT_EQ(VALIDITY_STALE, Step(2101u, nullptr).input_validity);
}

/**
 * @test ST-029
 * @brief Purpose: a negative snapshot time (-0.001 s) is invalid.
 * @par Input
 *   20 speed 3.0; 40: source_timestamp_s = -0.001, ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Boundary value analysis (BV-032-4)
 * @trace SWR-032
 */
TEST_F(Sprint01, ST029_TimestampNegative)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.timestamp.value_us = -1000; });
}

/**
 * @test ST-030
 * @brief Purpose: a missing snapshot time is invalid.
 * @par Input
 *   20 speed 3.0; 40: source_timestamp_s missing, ignition_on = false
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK, DEGRADED, INVALID, INPUT_INVALID
 * @par Technique
 *   Equivalence partitioning (EC-032-1)
 * @trace SWR-032
 */
TEST_F(Sprint01, ST030_TimestampMissing)
{
    CheckInvalidSnapshot([](RawSnapshot_t &s) { s.timestamp.status = FIELD_MISSING; });
}

/**
 * @test ST-031
 * @brief Purpose: a snapshot with the same time as the last valid one (1,000 ms) is valid.
 * @par Input
 *   1000: speed 3.0 at ts 1.000 s; 1100: ts 1.000 s, ignition_on = false
 * @par Procedure
 *   1. Step(1000). 2. Step(1100).
 * @par Expected
 *   1100: VALID, RELEASE/RELEASE, OFF, IGNITION_OFF
 * @par Technique
 *   Boundary value analysis (BV-032-2)
 * @trace SWR-032
 */
TEST_F(Sprint01, ST031_TimestampSameAsLast)
{
    ASSERT_EQ(LOCK_LOCK, Step(1000u, S(1000u, 3000)).lock[DOOR_LEFT]);
    RawSnapshot_t s = S(1000u);
    s.ignition_on = rb::Present(0);
    Decision_t d = Step(1100u, s);
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(STATE_OFF, d.state);
    EXPECT_EQ(REASON_IGNITION_OFF, d.reason);
}

/**
 * @test ST-032
 * @brief Purpose: the largest valid snapshot time 4,294,967.295 s is accepted.
 * @par Input
 *   ChildLock_Init(4,294,967,000); at now 4,294,967,295: snapshot ts 4,294,967.295 s, speed 3.0
 * @par Procedure
 *   1. Init. 2. Step(4,294,967,295).
 * @par Expected
 *   VALID, NORMAL, LOCK/LOCK
 * @par Technique
 *   Boundary value analysis (BV-032-5)
 * @trace SWR-032
 */
TEST_F(Sprint01, ST032_TimestampMaximum)
{
    ASSERT_EQ(E_OK, ChildLock_Init(4294967000u));
    RawSnapshot_t s = S(0u, 3000);
    s.timestamp.value_us = 4294967295000LL;
    Decision_t d = Step(4294967295u, s);
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
}

/**
 * @test ST-033
 * @brief Purpose: adjacent implemented priorities resolve as SRS 4.1 (7 > 10, 10 > 11, 11 > 12).
 * @par Input
 *   (a) ignition off + speed 3.0; (b) speed 3.0 + unlock all; (c) lock left only, no other condition
 * @par Procedure
 *   1. For each: Init(0); Step(20).
 * @par Expected
 *   (a) RELEASE/RELEASE IGNITION_OFF; (b) LOCK/LOCK AUTO_LOCK_SPEED REJECTED; (c) LOCK/RELEASE DRIVER_COMMAND
 * @par Technique
 *   Decision table (DT-025-2, DT-025-3, DT-025-4)
 * @trace SWR-025
 */
TEST_F(Sprint01, ST033_PriorityPairs)
{
    RawSnapshot_t s = S(20u, 3000);
    s.ignition_on = rb::Present(0);
    Decision_t d = Step(20u, s);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(REASON_IGNITION_OFF, d.reason);
    ASSERT_EQ(E_OK, ChildLock_Init(0u));
    RawCommand_t unlock = rb::Command(rb::ALL, rb::UNLOCK);
    d = Step(20u, S(20u, 3000), &unlock);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
    ASSERT_EQ(E_OK, ChildLock_Init(0u));
    RawCommand_t lockLeft = rb::Command(rb::LEFT, rb::LOCK);
    d = Step(20u, S(20u), &lockLeft);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
}

/**
 * @test ST-034
 * @brief Purpose: invalid input (priority 4) blocks ignition off, speed and driver command.
 * @par Input
 *   20 speed 3.0; 40: gear X with ignition_on = false + unlock all
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   LOCK/LOCK, DEGRADED, INVALID, INPUT_INVALID, REJECTED
 * @par Technique
 *   Decision table (DT-025-1)
 * @trace SWR-025, SWR-022
 */
TEST_F(Sprint01, ST034_InvalidInputHasPriority)
{
    LockBothBySpeed();
    RawSnapshot_t s = S(40u);
    s.gear = rb::Present(4);
    s.ignition_on = rb::Present(0);
    RawCommand_t c = rb::Command(rb::ALL, rb::UNLOCK);
    Decision_t d = Step(40u, s, &c);
    ExpectInvalidHold(d);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
}

/**
 * @test ST-035
 * @brief Purpose: the start state is RELEASE/RELEASE, INIT, NONE, reason INIT.
 * @par Input
 *   no snapshot at 20 ms
 * @par Procedure
 *   1. Step(20, none).
 * @par Expected
 *   RELEASE/RELEASE, INIT, NONE, INIT, command NONE
 * @par Technique
 *   State transition (TR-033-1 start state)
 * @trace SWR-026, SWR-033
 */
TEST_F(Sprint01, ST035_StartState)
{
    Decision_t d = Step(20u, nullptr);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(STATE_INIT, d.state);
    EXPECT_EQ(VALIDITY_NONE, d.input_validity);
    EXPECT_EQ(REASON_INIT, d.reason);
    EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
}

/**
 * @test ST-036
 * @brief Purpose: without a snapshot until 220 ms the SW leaves INIT for DEGRADED and keeps RELEASE.
 * @par Input
 *   no snapshot at 200 and 220 ms
 * @par Procedure
 *   1. Step(200, none). 2. Step(220, none).
 * @par Expected
 *   200: INIT. 220: DEGRADED, NONE, INPUT_STALE, RELEASE/RELEASE
 * @par Technique
 *   Boundary value analysis (BV-026-1, BV-026-2)
 * @trace SWR-026, SWR-033
 */
TEST_F(Sprint01, ST036_NoSnapshotAfterStartWindow)
{
    EXPECT_EQ(STATE_INIT, Step(200u, nullptr).state);
    Decision_t d = Step(220u, nullptr);
    EXPECT_EQ(STATE_DEGRADED, d.state);
    EXPECT_EQ(VALIDITY_NONE, d.input_validity);
    EXPECT_EQ(REASON_INPUT_STALE, d.reason);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
}

/**
 * @test ST-037
 * @brief Purpose: with no condition the previous outputs (LOCK, RELEASE) are kept with NO_CHANGE.
 * @par Input
 *   20: S0 + lock left; 40: S0
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   40: LOCK/RELEASE, NO_CHANGE, command NONE
 * @par Technique
 *   Decision table (DT-025-5)
 * @trace SWR-030
 */
TEST_F(Sprint01, ST037_NoConditionKeepsOutputs)
{
    RawCommand_t c = rb::Command(rb::LEFT, rb::LOCK);
    Step(20u, S(20u), &c);
    Decision_t d = Step(40u, S(40u));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
}

/**
 * @test ST-038
 * @brief Purpose: when a condition holds the outputs are not simply kept (no NO_CHANGE).
 * @par Input
 *   20: S0 + lock left; 40: speed 3.0
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   40: LOCK/LOCK, AUTO_LOCK_SPEED
 * @par Technique
 *   Decision table (DT-025-6)
 * @trace SWR-030
 */
TEST_F(Sprint01, ST038_ConditionOverridesKeep)
{
    RawCommand_t c = rb::Command(rb::LEFT, rb::LOCK);
    Step(20u, S(20u), &c);
    Decision_t d = Step(40u, S(40u, 3000));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
}

/**
 * @test ST-039
 * @brief Purpose: the state follows the SRS 3.3 transitions INIT -> NORMAL -> OFF -> NORMAL -> DEGRADED -> NORMAL.
 * @par Input
 *   20 none; 40 S0; 60 ignition off; 80 S0; 100 gear X; 120 S0
 * @par Procedure
 *   1. Step each cycle.
 * @par Expected
 *   INIT, NORMAL, OFF, NORMAL, DEGRADED, NORMAL
 * @par Technique
 *   State transition (TR-033-2..TR-033-5)
 * @trace SWR-033
 */
TEST_F(Sprint01, ST039_StateTransitions)
{
    RawSnapshot_t off = S(60u);
    off.ignition_on = rb::Present(0);
    RawSnapshot_t bad = S(100u);
    bad.gear = rb::Present(4);
    EXPECT_EQ(STATE_INIT, Step(20u, nullptr).state);
    EXPECT_EQ(STATE_NORMAL, Step(40u, S(40u)).state);
    EXPECT_EQ(STATE_OFF, Step(60u, off).state);
    EXPECT_EQ(STATE_NORMAL, Step(80u, S(80u)).state);
    EXPECT_EQ(STATE_DEGRADED, Step(100u, bad).state);
    EXPECT_EQ(STATE_NORMAL, Step(120u, S(120u)).state);
}

/**
 * @test ST-040
 * @brief Purpose: a lower state is not reported when a higher one holds (INIT over DEGRADED, DEGRADED over OFF).
 * @par Input
 *   20: gear X (start window); 40: S0; 60: gear X with ignition_on = false
 * @par Procedure
 *   1. Step each cycle.
 * @par Expected
 *   20: INIT, reason INIT. 60: DEGRADED (not OFF), INPUT_INVALID
 * @par Technique
 *   Decision table of SRS 3.3 (DT-033-1, DT-033-2)
 * @trace SWR-033
 */
TEST_F(Sprint01, ST040_StatePrecedence)
{
    RawSnapshot_t bad = S(20u);
    bad.gear = rb::Present(4);
    Decision_t d = Step(20u, bad);
    EXPECT_EQ(STATE_INIT, d.state);
    EXPECT_EQ(REASON_INIT, d.reason);
    Step(40u, S(40u));
    bad = S(60u);
    bad.gear = rb::Present(4);
    bad.ignition_on = rb::Present(0);
    d = Step(60u, bad);
    EXPECT_EQ(STATE_DEGRADED, d.state);
    EXPECT_EQ(REASON_INPUT_INVALID, d.reason);
}

/**
 * @test ST-041
 * @brief Purpose: a RELEASE rejected in a DEGRADED cycle is not applied later when the input recovers (SWR-034 example).
 * @par Input
 *   20: S0 + lock all; 40: gear X + unlock all; 60: S0 without command
 * @par Procedure
 *   1. Step each cycle.
 * @par Expected
 *   40: LOCK/LOCK, REJECTED. 60: NORMAL, LOCK/LOCK, NO_CHANGE, command NONE
 * @par Technique
 *   State transition (TR-034-1)
 * @trace SWR-034
 */
TEST_F(Sprint01, ST041_RejectedCommandNotKept)
{
    RawCommand_t lockAll = rb::Command(rb::ALL, rb::LOCK);
    RawCommand_t unlockAll = rb::Command(rb::ALL, rb::UNLOCK);
    Step(20u, S(20u), &lockAll);
    RawSnapshot_t bad = S(40u);
    bad.gear = rb::Present(4);
    Decision_t d = Step(40u, bad, &unlockAll);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
    d = Step(60u, S(60u));
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
}

/**
 * @test ST-042
 * @brief Purpose: a command is applied in the cycle it is received and the next cycle without a command reports NONE.
 * @par Input
 *   20: S0 + lock right; 40: S0
 * @par Procedure
 *   1. Step(20). 2. Step(40).
 * @par Expected
 *   20: RELEASE/LOCK, APPLIED. 40: RELEASE/LOCK, NONE
 * @par Technique
 *   State transition (TR-034-2)
 * @trace SWR-034
 */
TEST_F(Sprint01, ST042_CommandOnlyInItsCycle)
{
    RawCommand_t c = rb::Command(rb::RIGHT, rb::LOCK);
    Decision_t d = Step(20u, S(20u), &c);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
    d = Step(40u, S(40u));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
}

/**
 * @test ST-043
 * @brief Purpose: measure the delay from stale (more than 200 ms) to DEGRADED for 20 phase offsets of the snapshot time.
 * @par Input
 *   at now 1000: valid snapshot with ts = 1000 - k ms, k = 0..19; then 20 ms cycles without snapshot
 * @par Procedure
 *   1. For each k: Init(0); Step(1000, snapshot); step every 20 ms until DEGRADED; delay = T_degraded - (ts + 200).
 * @par Expected
 *   every delay <= 100 ms (requirement); maximum delay <= 20 ms (design goal); DEGRADED never before ts + 200
 * @par Technique
 *   Performance measurement (logical fixed clock)
 * @trace NFR-Q-002, SWR-013
 */
TEST_F(Sprint01, ST043_StaleDetectionDelay)
{
    uint32_t maxDelay = 0u;
    for (uint32_t k = 0u; k < 20u; k++) {
        ASSERT_EQ(E_OK, ChildLock_Init(0u));
        const uint32_t ts = 1000u - k;
        Step(1000u, S(ts));
        uint32_t degradedAt = 0u;
        for (uint32_t now = 1020u; (now <= 2000u) && (degradedAt == 0u); now += 20u) {
            if (Step(now, nullptr).state == STATE_DEGRADED) {
                degradedAt = now;
            }
        }
        ASSERT_GT(degradedAt, ts + 200u) << k;
        const uint32_t delay = degradedAt - (ts + 200u);
        EXPECT_LE(delay, 100u) << k;
        maxDelay = (delay > maxDelay) ? delay : maxDelay;
    }
    RecordProperty("max_stale_delay_ms", static_cast<int>(maxDelay));
    EXPECT_LE(maxDelay, 20u);
}

/**
 * @test ST-044
 * @brief Purpose: under 10,000 cycles of abnormal input the outputs never change (fail-safe hold).
 * @par Input
 *   20: speed 3.0 (LOCK/LOCK); then 10,000 cycles rotating: invalid snapshot (gear X, ignition off, unlock all),
 *   snapshot older than the last valid one (ignition off), no snapshot
 * @par Procedure
 *   1. Step(20). 2. Run the 10,000 abnormal cycles and count output changes.
 * @par Expected
 *   output changes = 0; every cycle with an abnormal snapshot, and every cycle after 220 ms, DEGRADED;
 *   every command REJECTED
 * @par Technique
 *   Stress test, fault injection
 * @trace NFR-Q-006, SWR-013, SWR-022, SWR-032
 */
TEST_F(Sprint01, ST044_StressAbnormalInputHolds)
{
    LockBothBySpeed();
    RawCommand_t unlockAll = rb::Command(rb::ALL, rb::UNLOCK);
    uint32_t changes = 0u;
    uint32_t notDegraded = 0u;
    uint32_t notRejected = 0u;
    for (uint32_t i = 0u; i < 10000u; i++) {
        const uint32_t now = 40u + (20u * i);
        RawSnapshot_t s = S(now);
        s.ignition_on = rb::Present(0);
        Decision_t d{};
        if ((i % 3u) == 0u) {
            s.gear = rb::Present(4);
            d = Step(now, s, &unlockAll);
            notRejected += (d.cmd_result == CMD_RESULT_REJECTED) ? 0u : 1u;
        } else if ((i % 3u) == 1u) {
            s.timestamp.value_us = 10000; /* 10 ms: older than the last valid 20 ms */
            d = Step(now, s);
        } else {
            d = Step(now, nullptr);
        }
        changes += ((d.lock[DOOR_LEFT] != LOCK_LOCK) || (d.lock[DOOR_RIGHT] != LOCK_LOCK)) ? 1u : 0u;
        const bool fresh = ((i % 3u) == 2u) && (now <= 220u); /* no snapshot, last valid 20 ms still fresh */
        notDegraded += ((d.state == STATE_DEGRADED) || fresh) ? 0u : 1u;
    }
    RecordProperty("output_changes", static_cast<int>(changes));
    EXPECT_EQ(0u, changes);
    EXPECT_EQ(0u, notDegraded);
    EXPECT_EQ(0u, notRejected);
}
