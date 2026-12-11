/**
 * @file test_it_stage2_arbiter.cpp
 * @brief SWE.5 integration stage 2: COMP-InputValidator + COMP-Arbiter.
 *
 * Test basis: SWA-ECL 3 (IF-Arbiter, shared types ValidInput_t and ValidCommand_t), 4.1, ITS 3.
 * The test plays the caller role of COMP-ChildLock: raw inputs enter IF-InputValidator,
 * its outputs are passed to IF-Arbiter unchanged, results are observed in Decision_t.
 * @trace IF-Arbiter, IF-InputValidator
 */
#include <gtest/gtest.h>
#include "raw_builder.hpp"
extern "C" {
#include "input_validator_if.h"
#include "arbiter_if.h"
}

namespace {
/** @brief Fixture: both components started at 0 ms (SWA 4.1 order). */
class ItStage2 : public ::testing::Test {
protected:
    void SetUp() override
    {
        ASSERT_EQ(E_OK, InputValidator_Init(0u));
        ASSERT_EQ(E_OK, Arbiter_Init());
    }
    /** @brief One cycle through both components. */
    Decision_t Cycle(uint32_t now, const RawSnapshot_t *s, const RawCommand_t *c)
    {
        ValidInput_t in{};
        ValidCommand_t cmd{};
        Decision_t d{};
        EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(now, s, &in));
        EXPECT_EQ(E_OK, InputValidator_CheckCommand(c, &cmd));
        EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
        return d;
    }
};
} // namespace

/**
 * @test IT-006
 * @brief Purpose: the converted speed crosses IF-Arbiter with its meaning: 2.999 km/h holds, 3.0 km/h locks.
 * @par Interface
 *   IF-InputValidator -> IF-Arbiter::Arbiter_Evaluate (ValidInput_t.speed_x10)
 * @par Input
 *   speed 2999 at 20 ms; speed 3000 at 40 ms
 * @par Procedure
 *   1. Cycle(20). 2. Cycle(40).
 * @par Expected
 *   20: RELEASE/RELEASE NO_CHANGE NORMAL; 40: LOCK/LOCK AUTO_LOCK_SPEED NORMAL
 * @par Technique
 *   Interface test + boundary value (threshold - 0.001 km/h, threshold)
 * @trace IF-Arbiter, SWR-003
 */
TEST_F(ItStage2, It006_SpeedThresholdAcrossInterface)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(2999);
    Decision_t d = Cycle(20u, &s, nullptr);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(STATE_NORMAL, d.state);
    s = rb::Snapshot(40u);
    s.speed_mkph = rb::Present(3000);
    d = Cycle(40u, &s, nullptr);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
}

/**
 * @test IT-007
 * @brief Purpose: INVALID from the validator makes the arbiter hold the outputs and report DEGRADED, INPUT_INVALID.
 * @par Interface
 *   IF-InputValidator -> IF-Arbiter (ValidInput_t.validity)
 * @par Input
 *   speed 3.0 at 20 (LOCK); at 40 speed 0 with gear 9 (invalid)
 * @par Procedure
 *   1. Cycle(20). 2. Cycle(40).
 * @par Expected
 *   40: LOCK/LOCK held, DEGRADED, INPUT_INVALID, input_validity INVALID
 * @par Technique
 *   Interface test + equivalence partitioning (invalid input class), state interplay
 * @trace IF-Arbiter, SWR-022
 */
TEST_F(ItStage2, It007_InvalidInputHolds)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(3000);
    ASSERT_EQ(LOCK_LOCK, Cycle(20u, &s, nullptr).lock[DOOR_LEFT]);
    s = rb::Snapshot(40u);
    s.gear = rb::Present(9);
    Decision_t d = Cycle(40u, &s, nullptr);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(STATE_DEGRADED, d.state);
    EXPECT_EQ(REASON_INPUT_INVALID, d.reason);
    EXPECT_EQ(VALIDITY_INVALID, d.input_validity);
}

/**
 * @test IT-008
 * @brief Purpose: the validated command (doors, action, validity) is applied by the arbiter as specified.
 * @par Interface
 *   IF-InputValidator::InputValidator_CheckCommand -> IF-Arbiter (ValidCommand_t)
 * @par Input
 *   valid snapshots; command right lock (voice, source 2); then side 3 unlock
 * @par Procedure
 *   1. Cycle(20, right lock). 2. Cycle(40, side 3).
 * @par Expected
 *   1: RELEASE/LOCK, DRIVER_COMMAND, APPLIED. 2: RELEASE/LOCK unchanged, NO_CHANGE, INVALID
 * @par Technique
 *   Interface test + equivalence partitioning (valid command, invalid side)
 * @trace IF-Arbiter, SWR-001, SWR-023
 */
TEST_F(ItStage2, It008_CommandAcrossInterface)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    RawCommand_t c = rb::Command(rb::RIGHT, rb::LOCK, 2);
    Decision_t d = Cycle(20u, &s, &c);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
    s = rb::Snapshot(40u);
    c = rb::Command(3, rb::UNLOCK);
    d = Cycle(40u, &s, &c);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(CMD_RESULT_INVALID, d.cmd_result);
}

/**
 * @test IT-009
 * @brief Purpose: simultaneous conditions from one snapshot are merged by priority: ignition off over speed and a driver lock.
 * @par Interface
 *   IF-InputValidator -> IF-Arbiter (several ValidInput_t fields at once)
 * @par Input
 *   ignition_on 0, speed 3.0 km/h, command all lock
 * @par Procedure
 *   1. Cycle(20).
 * @par Expected
 *   RELEASE/RELEASE, IGNITION_OFF, state OFF, REJECTED
 * @par Technique
 *   Interface test + decision table (priorities 7, 10, 11)
 * @trace IF-Arbiter, SWR-020, SWR-025, SWR-004
 */
TEST_F(ItStage2, It009_PriorityMerge)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.ignition_on = rb::Present(0);
    s.speed_mkph = rb::Present(3000);
    RawCommand_t c = rb::Command(rb::ALL, rb::LOCK);
    Decision_t d = Cycle(20u, &s, &c);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_IGNITION_OFF, d.reason);
    EXPECT_EQ(STATE_OFF, d.state);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
}

/**
 * @test IT-010
 * @brief Purpose: E_NOT_OK of IF-Arbiter reaches the caller and leaves the arbiter state unchanged.
 * @par Interface
 *   IF-Arbiter::Arbiter_Evaluate (E_NOT_OK path)
 * @par Input
 *   LOCK/LOCK after a 3.0 km/h cycle; Evaluate with decision NULL; then a cycle with speed 0
 * @par Procedure
 *   1. Cycle(20, 3.0 km/h). 2. Arbiter_Evaluate(&in, &cmd, NULL). 3. Cycle(40, speed 0).
 * @par Expected
 *   2: E_NOT_OK. 3: LOCK/LOCK NO_CHANGE (previous outputs intact)
 * @par Technique
 *   Interface test + error propagation
 * @trace IF-Arbiter, SWR-030
 */
TEST_F(ItStage2, It010_ArbiterErrorPath)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(3000);
    ASSERT_EQ(LOCK_LOCK, Cycle(20u, &s, nullptr).lock[DOOR_LEFT]);
    ValidInput_t in{};
    ValidCommand_t cmd{};
    EXPECT_EQ(E_NOT_OK, Arbiter_Evaluate(&in, &cmd, nullptr));
    s = rb::Snapshot(40u);
    Decision_t d = Cycle(40u, &s, nullptr);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
}
