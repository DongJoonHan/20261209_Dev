/**
 * @file test_it_stage3_childlock.cpp
 * @brief SWE.5 integration stage 3: COMP-ChildLock + COMP-InputValidator + COMP-Arbiter (no fakes).
 *
 * Test basis: SWA-ECL 3 (IF-ChildLock), 4.1 execution model, 4.2 sequences, 5.3 timing, ITS 3.
 * @trace IF-ChildLock
 */
#include <gtest/gtest.h>
#include "raw_builder.hpp"
extern "C" {
#include "childlock_if.h"
}

namespace {
/** @brief Fixture: SW started at 0 ms. */
class ItStage3 : public ::testing::Test {
protected:
    void SetUp() override { ASSERT_EQ(E_OK, ChildLock_Init(0u)); }
    Decision_t d{};
};
} // namespace

/**
 * @test IT-011
 * @brief Purpose: after Init the first cycles without a snapshot report the start state (INIT) with outputs RELEASE.
 * @par Interface
 *   IF-ChildLock::ChildLock_Init, ChildLock_Step (start sequence, SWA 4.2 seq_init_status)
 * @par Input
 *   no snapshot; now 20 and 200
 * @par Procedure
 *   1. Init(0). 2. Step(20, NULL, NULL). 3. Step(200, NULL, NULL).
 * @par Expected
 *   RELEASE/RELEASE, INIT, reason INIT, NONE, command NONE, eval_time 20 / 200
 * @par Technique
 *   Interface test + boundary value (start window end 200 ms)
 * @trace IF-ChildLock, SWR-026, SWR-033
 */
TEST_F(ItStage3, It011_StartState)
{
    for (uint32_t now : {20u, 200u}) {
        EXPECT_EQ(E_OK, ChildLock_Step(now, nullptr, nullptr, &d));
        EXPECT_EQ(now, d.eval_time_ms);
        EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
        EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
        EXPECT_EQ(STATE_INIT, d.state);
        EXPECT_EQ(REASON_INIT, d.reason);
        EXPECT_EQ(VALIDITY_NONE, d.input_validity);
        EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
    }
}

/**
 * @test IT-012
 * @brief Purpose: without any snapshot the SW is DEGRADED from the first cycle after 200 ms (220 ms at 20 ms cycles).
 * @par Interface
 *   IF-ChildLock::ChildLock_Step (state across components)
 * @par Input
 *   no snapshot; now 220; a driver lock command at 220
 * @par Procedure
 *   1. Step(220, NULL, lock all).
 * @par Expected
 *   RELEASE/RELEASE, DEGRADED, INPUT_STALE (D-ARB-01), NONE, REJECTED
 * @par Technique
 *   Interface test + boundary value (first cycle after the window)
 * @trace IF-ChildLock, SWR-026, SWR-033, SWR-034
 */
TEST_F(ItStage3, It012_NoSnapshotDegraded)
{
    RawCommand_t c = rb::Command(rb::ALL, rb::LOCK);
    EXPECT_EQ(E_OK, ChildLock_Step(220u, nullptr, &c, &d));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(STATE_DEGRADED, d.state);
    EXPECT_EQ(REASON_INPUT_STALE, d.reason);
    EXPECT_EQ(VALIDITY_NONE, d.input_validity);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
}

/**
 * @test IT-013
 * @brief Purpose: a command applies only in its cycle; outputs are kept in later cycles; recovery after DEGRADED.
 * @par Interface
 *   IF-ChildLock::ChildLock_Step (state carried between cycles in COMP-Arbiter and COMP-InputValidator)
 * @par Input
 *   20: snapshot + lock all; 40: snapshot, no command; 60: invalid snapshot (speed missing) + unlock all;
 *   80: valid snapshot, no command; 100: valid snapshot + unlock left
 * @par Procedure
 *   1. Step each cycle in order.
 * @par Expected
 *   20 LOCK/LOCK APPLIED; 40 LOCK/LOCK NO_CHANGE NONE; 60 LOCK/LOCK DEGRADED INPUT_INVALID REJECTED;
 *   80 LOCK/LOCK NORMAL NO_CHANGE NONE (unlock not kept, SWR-034); 100 RELEASE/LOCK APPLIED
 * @par Technique
 *   Interface test + state transition (NORMAL -> DEGRADED -> NORMAL)
 * @trace IF-ChildLock, SWR-001, SWR-002, SWR-024, SWR-030, SWR-034
 */
TEST_F(ItStage3, It013_CycleSequence)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    RawCommand_t lockAll = rb::Command(rb::ALL, rb::LOCK);
    RawCommand_t unlockAll = rb::Command(rb::ALL, rb::UNLOCK);
    RawCommand_t unlockLeft = rb::Command(rb::LEFT, rb::UNLOCK, 3);
    ASSERT_EQ(E_OK, ChildLock_Step(20u, &s, &lockAll, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
    s = rb::Snapshot(40u);
    ASSERT_EQ(E_OK, ChildLock_Step(40u, &s, nullptr, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
    s = rb::Snapshot(60u);
    s.speed_mkph = rb::Missing();
    ASSERT_EQ(E_OK, ChildLock_Step(60u, &s, &unlockAll, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(STATE_DEGRADED, d.state);
    EXPECT_EQ(REASON_INPUT_INVALID, d.reason);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
    s = rb::Snapshot(80u);
    ASSERT_EQ(E_OK, ChildLock_Step(80u, &s, nullptr, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
    s = rb::Snapshot(100u);
    ASSERT_EQ(E_OK, ChildLock_Step(100u, &s, &unlockLeft, &d));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
}

/**
 * @test IT-014
 * @brief Purpose: stale detection meets the timing budget: DEGRADED in the first 20 ms cycle after 200 ms without a valid snapshot.
 * @par Interface
 *   IF-ChildLock::ChildLock_Step (PC/SIL logical time, SWA 5.3)
 * @par Input
 *   valid snapshot at 20 ms with speed 3.0 (LOCK); then 20 ms cycles without snapshot
 * @par Procedure
 *   1. Step(20, s). 2. Step every 20 ms with NULL until DEGRADED.
 * @par Expected
 *   220 NORMAL (200 ms old), 240 DEGRADED INPUT_STALE with LOCK/LOCK held; detection delay 240 - 220 = 20 ms <= 100 ms
 * @par Technique
 *   Interface test + timing (boundary of the stale limit)
 * @trace IF-ChildLock, SWR-013, NFR-Q-002
 */
TEST_F(ItStage3, It014_StaleTiming)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(3000);
    ASSERT_EQ(E_OK, ChildLock_Step(20u, &s, nullptr, &d));
    uint32_t degradedAt = 0u;
    for (uint32_t now = 40u; (now <= 400u) && (degradedAt == 0u); now += 20u) {
        ASSERT_EQ(E_OK, ChildLock_Step(now, nullptr, nullptr, &d));
        if (d.state == STATE_DEGRADED) {
            degradedAt = now;
            EXPECT_EQ(REASON_INPUT_STALE, d.reason);
            EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
            EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
        } else {
            EXPECT_EQ(STATE_NORMAL, d.state) << now;
        }
    }
    EXPECT_EQ(240u, degradedAt);
    EXPECT_LE(degradedAt - (20u + 200u), 100u);
}

/**
 * @test IT-015
 * @brief Purpose: ChildLock_Step rejects a NULL decision and the cycle has no effect.
 * @par Interface
 *   IF-ChildLock::ChildLock_Step (E_NOT_OK path)
 * @par Input
 *   snapshot at 20 with speed 3.0 and decision NULL; then snapshot at 40 with speed 0
 * @par Procedure
 *   1. Step(20, s, NULL, NULL). 2. Step(40, s2, NULL, &d).
 * @par Expected
 *   1: E_NOT_OK. 2: RELEASE/RELEASE NO_CHANGE (the rejected cycle did not lock)
 * @par Technique
 *   Interface test + error propagation
 * @trace IF-ChildLock, SWR-025
 */
TEST_F(ItStage3, It015_NullDecision)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(3000);
    EXPECT_EQ(E_NOT_OK, ChildLock_Step(20u, &s, nullptr, nullptr));
    s = rb::Snapshot(40u);
    EXPECT_EQ(E_OK, ChildLock_Step(40u, &s, nullptr, &d));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
}
