/**
 * @file test_tdd_arbiter.cpp
 * @brief TDD tests written while implementing MOD-Arbiter and MOD-ArbiterRules.
 * @trace MOD-Arbiter, MOD-ArbiterRules
 */
#include <gtest/gtest.h>
extern "C" {
#include "arbiter_if.h"
}

namespace {
ValidInput_t ValidIn()
{
    ValidInput_t in{};
    in.validity = VALIDITY_VALID;
    in.ignition_on = true;
    in.crash_valid = true;
    in.sensor_fault.valid = true;
    return in;
}
ValidCommand_t Cmd(bool left, bool right, Action_t a)
{
    ValidCommand_t c{};
    c.present = true;
    c.valid = true;
    c.door[DOOR_LEFT] = left;
    c.door[DOOR_RIGHT] = right;
    c.action = a;
    return c;
}
} // namespace

/** @test TDD-Arbiter-001 @brief No condition: outputs held, NO_CHANGE, NORMAL. @trace SWR-030, SWR-033 */
TEST(TddArbiter, Tdd001_NoChange)
{
    ValidInput_t in = ValidIn();
    ValidCommand_t c{};
    Decision_t d{};
    ASSERT_EQ(E_OK, Arbiter_Init());
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &c, &d));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(REASON_NO_CHANGE, d.reason);
    EXPECT_EQ(STATE_NORMAL, d.state);
    EXPECT_EQ(CMD_RESULT_NONE, d.cmd_result);
}

/** @test TDD-Arbiter-002 @brief Speed 3.0 km/h locks both doors and rejects a release. @trace SWR-003, SWR-004 */
TEST(TddArbiter, Tdd002_AutoLockRejectsRelease)
{
    ValidInput_t in = ValidIn();
    in.speed_x10 = 30u;
    ValidCommand_t c = Cmd(true, true, ACTION_UNLOCK);
    Decision_t d{};
    ASSERT_EQ(E_OK, Arbiter_Init());
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &c, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, d.reason);
    EXPECT_EQ(CMD_RESULT_REJECTED, d.cmd_result);
}

/** @test TDD-Arbiter-003 @brief Driver lock on the left only. @trace SWR-001 */
TEST(TddArbiter, Tdd003_DriverLockLeft)
{
    ValidInput_t in = ValidIn();
    ValidCommand_t c = Cmd(true, false, ACTION_LOCK);
    Decision_t d{};
    ASSERT_EQ(E_OK, Arbiter_Init());
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &c, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
}

/** @test TDD-Arbiter-004 @brief Ignition off releases, state OFF; stale input holds, DEGRADED. @trace SWR-020, SWR-013 */
TEST(TddArbiter, Tdd004_IgnitionOffAndStale)
{
    ValidInput_t in = ValidIn();
    ValidCommand_t c = Cmd(true, true, ACTION_LOCK);
    ValidCommand_t none{};
    Decision_t d{};
    ASSERT_EQ(E_OK, Arbiter_Init());
    ASSERT_EQ(E_OK, Arbiter_Evaluate(&in, &c, &d));
    in.ignition_on = false;
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &none, &d));
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(STATE_OFF, d.state);
    EXPECT_EQ(REASON_IGNITION_OFF, d.reason);
    in.ignition_on = true;
    ASSERT_EQ(E_OK, Arbiter_Evaluate(&in, &c, &d));
    in.validity = VALIDITY_STALE;
    in.speed_x10 = 0u;
    EXPECT_EQ(E_OK, Arbiter_Evaluate(&in, &none, &d));
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(STATE_DEGRADED, d.state);
    EXPECT_EQ(REASON_INPUT_STALE, d.reason);
}
