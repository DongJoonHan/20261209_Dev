/**
 * @file test_arbiter.cpp
 * @brief SWE.4 unit tests of MOD-Arbiter (test basis: SWD-Arbiter 3, UTS-Arbiter).
 *
 * MOD-ArbiterRules is replaced by a Google Mock fake so that any pair of door
 * decisions (including ones the SPRINT-01 rule table cannot yet produce,
 * such as ISOFIX on one door) can be given to the combination logic.
 * @trace MOD-Arbiter
 */
#include <gtest/gtest.h>
#include "fake_components.hpp"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Eq;
using ::testing::Return;
using ::testing::SetArgPointee;

namespace {
/** @brief Fixture: arbiter reset, valid input, no command, rules faked. */
class Arbiter : public ::testing::Test {
protected:
    void SetUp() override
    {
        ASSERT_EQ(E_OK, Arbiter_Init());
        in = ValidInput_t{};
        in.validity = VALIDITY_VALID;
        in.ignition_on = true;
        cmd = ValidCommand_t{};
        d = Decision_t{};
        d.reason = REASON_COUNT;
    }
    /** @brief Rule fake returns the given decisions for LEFT and RIGHT once. */
    void Rules(DoorAction_t la, Reason_t lr, DoorAction_t ra, Reason_t rr)
    {
        EXPECT_CALL(rules, ArbiterRules_DecideDoor(_, Eq(DOOR_LEFT), _))
            .WillOnce(DoAll(SetArgPointee<2>(DoorDecision_t{la, lr}), Return(E_OK)));
        EXPECT_CALL(rules, ArbiterRules_DecideDoor(_, Eq(DOOR_RIGHT), _))
            .WillOnce(DoAll(SetArgPointee<2>(DoorDecision_t{ra, rr}), Return(E_OK)));
    }
    FakeArbiterRules rules;
    ValidInput_t in{};
    ValidCommand_t cmd{};
    Decision_t d{};
};
} // namespace

/**
 * @test UT-Arbiter-001
 * @brief Purpose: after Init, HOLD on both doors keeps RELEASE with NO_CHANGE, NORMAL, NONE.
 * @par Input
 *   rules HOLD/NO_CHANGE both; valid input; no command
 * @par Procedure
 *   1. Call Arbiter_Evaluate.
 * @par Expected
 *   E_OK; RELEASE/RELEASE; NO_CHANGE; NORMAL; VALID; NONE
 * @par Technique
 *   State "start" (SWR-026), decision HOLD (SWR-030)
 * @trace SWR-026, SWR-030, MOD-Arbiter
 */
TEST_F(Arbiter, Ut001_HoldAfterInit)
{
    Rules(DOOR_ACT_HOLD, REASON_NO_CHANGE, DOOR_ACT_HOLD, REASON_NO_CHANGE);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(VALIDITY_VALID, d.input_validity);
    EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
}

/**
 * @test UT-Arbiter-002
 * @brief Purpose: LOCK is applied and then held over the next cycle (previous output kept).
 * @par Input
 *   cycle 1: LOCK/LOCK by AUTO_LOCK_SPEED; cycle 2: HOLD/HOLD NO_CHANGE
 * @par Procedure
 *   1. Evaluate cycle 1. 2. Evaluate cycle 2.
 * @par Expected
 *   cycle 1 LOCK/LOCK AUTO_LOCK_SPEED; cycle 2 LOCK/LOCK NO_CHANGE
 * @par Technique
 *   State transition RELEASE -> LOCK -> held; action classes LOCK and HOLD
 * @trace SWR-003, SWR-030, MOD-Arbiter
 */
TEST_F(Arbiter, Ut002_LockThenHold)
{
    Rules(DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED, DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
    Rules(DOOR_ACT_HOLD, REASON_NO_CHANGE, DOOR_ACT_HOLD, REASON_NO_CHANGE);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
}

/**
 * @test UT-Arbiter-003
 * @brief Purpose: RELEASE on one door changes only that door; the reason is the higher-priority one.
 * @par Input
 *   cycle 1 LOCK/LOCK; cycle 2 HOLD NO_CHANGE left, RELEASE IGNITION_OFF right
 * @par Procedure
 *   1. Evaluate both cycles.
 * @par Expected
 *   cycle 2 LOCK/RELEASE; reason IGNITION_OFF (right door, priority 7 > 12)
 * @par Technique
 *   Action class RELEASE; reason minimum where the second door wins (MC/DC "reason <" TRUE on RIGHT)
 * @trace SWR-020, SWR-025, MOD-Arbiter
 */
TEST_F(Arbiter, Ut003_ReleaseOneDoorReasonFromRight)
{
    Rules(DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED, DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED);
    ASSERT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    Rules(DOOR_ACT_HOLD, REASON_NO_CHANGE, DOOR_ACT_RELEASE, REASON_IGNITION_OFF);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_IGNITION_OFF, d.reason);
}

/**
 * @test UT-Arbiter-004
 * @brief Purpose: the reason is the left door's when it has the higher priority.
 * @par Input
 *   left LOCK APPROACH_RISK, right RELEASE FIRE (SWR-025 example)
 * @par Procedure
 *   1. Evaluate.
 * @par Expected
 *   LOCK/RELEASE; reason APPROACH_RISK
 * @par Technique
 *   Reason minimum where the first door wins (MC/DC "reason <" FALSE on RIGHT)
 * @trace SWR-025, MOD-Arbiter
 */
TEST_F(Arbiter, Ut004_ReasonFromLeft)
{
    Rules(DOOR_ACT_LOCK, REASON_APPROACH_RISK, DOOR_ACT_RELEASE, REASON_FIRE);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_APPROACH_RISK, d.reason);
}

/**
 * @test UT-Arbiter-005
 * @brief Purpose: a valid command applied to every addressed door gives APPLIED.
 * @par Input
 *   command all LOCK; rules LOCK DRIVER_COMMAND both
 * @par Procedure
 *   1. Evaluate.
 * @par Expected
 *   LOCK/LOCK; DRIVER_COMMAND; APPLIED
 * @par Technique
 *   Decision table command result (applied == addressed)
 * @trace SWR-001, MOD-Arbiter
 */
TEST_F(Arbiter, Ut005_CommandApplied)
{
    cmd = ValidCommand_t{true, true, {true, true}, ACTION_LOCK};
    Rules(DOOR_ACT_LOCK, REASON_DRIVER_COMMAND, DOOR_ACT_LOCK, REASON_DRIVER_COMMAND);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
}

/**
 * @test UT-Arbiter-006
 * @brief Purpose: a one-door command applied to its door gives APPLIED; the other door's decision is not counted.
 * @par Input
 *   command right UNLOCK; rules left HOLD NO_CHANGE, right RELEASE DRIVER_COMMAND
 * @par Procedure
 *   1. Evaluate.
 * @par Expected
 *   APPLIED; reason DRIVER_COMMAND
 * @par Technique
 *   Decision table command result (one addressed door); unaddressed door branch
 * @trace SWR-002, MOD-Arbiter
 */
TEST_F(Arbiter, Ut006_OneDoorCommandApplied)
{
    cmd = ValidCommand_t{true, true, {false, true}, ACTION_UNLOCK};
    Rules(DOOR_ACT_HOLD, REASON_NO_CHANGE, DOOR_ACT_RELEASE, REASON_DRIVER_COMMAND);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
    EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
}

/**
 * @test UT-Arbiter-007
 * @brief Purpose: a valid command applied to no door gives REJECTED.
 * @par Input
 *   command all UNLOCK; rules LOCK AUTO_LOCK_SPEED both (SWR-004 example)
 * @par Procedure
 *   1. Evaluate.
 * @par Expected
 *   LOCK/LOCK; AUTO_LOCK_SPEED; REJECTED
 * @par Technique
 *   Decision table command result (applied == 0)
 * @trace SWR-004, MOD-Arbiter
 */
TEST_F(Arbiter, Ut007_CommandRejected)
{
    cmd = ValidCommand_t{true, true, {true, true}, ACTION_UNLOCK};
    Rules(DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED, DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
}

/**
 * @test UT-Arbiter-008
 * @brief Purpose: side=all applied to one door only gives PARTIAL with the higher-priority reason.
 * @par Input
 *   command all UNLOCK; previous LOCK/LOCK; left LOCK ISOFIX, right RELEASE DRIVER_COMMAND
 * @par Procedure
 *   1. Evaluate a LOCK/LOCK cycle. 2. Evaluate the command cycle.
 * @par Expected
 *   LOCK/RELEASE; reason ISOFIX; PARTIAL (SWR-004 example)
 * @par Technique
 *   Decision table command result (0 < applied < addressed)
 * @trace SWR-004, MOD-Arbiter
 */
TEST_F(Arbiter, Ut008_CommandPartial)
{
    Rules(DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED, DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED);
    ASSERT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    cmd = ValidCommand_t{true, true, {true, true}, ACTION_UNLOCK};
    Rules(DOOR_ACT_LOCK, REASON_ISOFIX, DOOR_ACT_RELEASE, REASON_DRIVER_COMMAND);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_ISOFIX, d.reason);
    EXPECT_EQ(CMD_RESULT_PARTIAL, d.cmd_result);
}

/**
 * @test UT-Arbiter-009
 * @brief Purpose: an invalid command gives INVALID regardless of the door decisions.
 * @par Input
 *   command present, invalid; rules HOLD NO_CHANGE both
 * @par Procedure
 *   1. Evaluate.
 * @par Expected
 *   RELEASE/RELEASE; NO_CHANGE; INVALID
 * @par Technique
 *   Decision table command result (present, not valid)
 * @trace SWR-023, MOD-Arbiter
 */
TEST_F(Arbiter, Ut009_CommandInvalid)
{
    cmd = ValidCommand_t{true, false, {false, false}, ACTION_LOCK};
    Rules(DOOR_ACT_HOLD, REASON_NO_CHANGE, DOOR_ACT_HOLD, REASON_NO_CHANGE);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(CMD_RESULT_INVALID, d.cmd_result);
}

/**
 * @test UT-Arbiter-010
 * @brief Purpose: state follows SRS 3.3 order: INIT before FAULT before DEGRADED before OFF before NORMAL.
 * @par Input
 *   (a) init_window + sensor fault; (b) sensor fault valid TRUE + INVALID; (c) sensor fault value TRUE but field invalid + STALE;
 *   (d) VALID + ignition off + sensor fault valid FALSE; (e) INVALID + ignition off
 * @par Procedure
 *   1. Evaluate each input (rules HOLD NO_CHANGE).
 * @par Expected
 *   (a) INIT (b) FAULT (c) DEGRADED (d) OFF (e) DEGRADED; input_validity copied
 * @par Technique
 *   Decision table SRS 3.3 adjacent pairs; MC/DC of "sensor_fault.valid AND value"
 * @trace SWR-013, SWR-022, SWR-033, MOD-Arbiter
 */
TEST_F(Arbiter, Ut010_StateOrder)
{
    struct Case {
        bool window;
        bool sfValid;
        bool sfValue;
        InputValidity_t validity;
        bool ignition;
        State_t expected;
    };
    const Case cases[] = {
        {true, true, true, VALIDITY_NONE, true, STATE_INIT},
        {false, true, true, VALIDITY_INVALID, true, STATE_FAULT},
        {false, false, true, VALIDITY_STALE, true, STATE_DEGRADED},
        {false, true, false, VALIDITY_VALID, false, STATE_OFF},
        {false, false, false, VALIDITY_INVALID, false, STATE_DEGRADED},
    };
    for (const Case &c : cases) {
        in.init_window = c.window;
        in.sensor_fault = ValidBool_t{c.sfValid, c.sfValue};
        in.validity = c.validity;
        in.ignition_on = c.ignition;
        Rules(DOOR_ACT_HOLD, REASON_NO_CHANGE, DOOR_ACT_HOLD, REASON_NO_CHANGE);
        EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
        EXPECT_EQ(c.expected, d.state);
        EXPECT_EQ(c.validity, d.input_validity);
    }
}

/**
 * @test UT-Arbiter-011
 * @brief Purpose: NULL arguments are rejected and the previous outputs are not changed.
 * @par Input
 *   previous LOCK/LOCK; input NULL; command NULL; decision NULL
 * @par Procedure
 *   1. Evaluate a LOCK/LOCK cycle. 2. Call Evaluate with each NULL (rules not called).
 *   3. Evaluate a HOLD cycle.
 * @par Expected
 *   E_NOT_OK each; final cycle still LOCK/LOCK
 * @par Technique
 *   EC NULL pointer per argument; MC/DC of the guard
 * @trace SWR-025, MOD-Arbiter
 */
TEST_F(Arbiter, Ut011_NullArguments)
{
    Rules(DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED, DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED);
    ASSERT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(E_NOT_OK, Arbiter_Evaluate(nullptr, &cmd, &d));
    EXPECT_EQ(E_NOT_OK, Arbiter_Evaluate(&in, nullptr, &d));
    EXPECT_EQ(E_NOT_OK, Arbiter_Evaluate(&in, &cmd, nullptr));
    Rules(DOOR_ACT_HOLD, REASON_NO_CHANGE, DOOR_ACT_HOLD, REASON_NO_CHANGE);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
}

/**
 * @test UT-Arbiter-012
 * @brief Purpose: Init resets previous outputs to RELEASE.
 * @par Input
 *   previous LOCK/LOCK; Arbiter_Init; HOLD cycle
 * @par Procedure
 *   1. Evaluate LOCK cycle. 2. Arbiter_Init. 3. Evaluate HOLD cycle.
 * @par Expected
 *   Init E_OK; RELEASE/RELEASE
 * @par Technique
 *   State transition (restart, SWR-026)
 * @trace SWR-026, MOD-Arbiter
 */
TEST_F(Arbiter, Ut012_InitResetsOutputs)
{
    Rules(DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED, DOOR_ACT_LOCK, REASON_AUTO_LOCK_SPEED);
    ASSERT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(E_OK, Arbiter_Init());
    Rules(DOOR_ACT_HOLD, REASON_NO_CHANGE, DOOR_ACT_HOLD, REASON_NO_CHANGE);
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &cmd, &d));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
}
