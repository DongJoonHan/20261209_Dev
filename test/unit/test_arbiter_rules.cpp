/**
 * @file test_arbiter_rules.cpp
 * @brief SWE.4 unit tests of MOD-ArbiterRules (test basis: SWD-Arbiter 2, UTS-ArbiterRules).
 * @trace MOD-ArbiterRules
 */
#include <gtest/gtest.h>
extern "C" {
#include "arbiter_rules.h"
}

namespace {
/** @brief Fixture: valid input with no condition, no command. */
class ArbiterRules : public ::testing::Test {
protected:
    void SetUp() override
    {
        in = ValidInput_t{};
        in.validity = VALIDITY_VALID;
        in.ignition_on = true;
        cmd = ValidCommand_t{};
        ctx = RuleContext_t{&in, &cmd};
        out = DoorDecision_t{static_cast<DoorAction_t>(9), REASON_COUNT};
    }
    /** @brief Valid command addressing the given doors. */
    void Command(bool left, bool right, Action_t a)
    {
        cmd = ValidCommand_t{true, true, {left, right}, a};
    }
    ValidInput_t in{};
    ValidCommand_t cmd{};
    RuleContext_t ctx{};
    DoorDecision_t out{};
};
} // namespace

/**
 * @test UT-ArbiterRules-001
 * @brief Purpose: with no condition the door is held with NO_CHANGE (priority 12).
 * @par Input
 *   valid input, ignition on, speed 0, no command; door LEFT and RIGHT
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor for each door.
 * @par Expected
 *   E_OK; HOLD, NO_CHANGE
 * @par Technique
 *   Decision table SRS 4.1 rule 12
 * @trace SWR-030, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut001_NoCondition)
{
    for (Door_t d : {DOOR_LEFT, DOOR_RIGHT}) {
        out = DoorDecision_t{DOOR_ACT_LOCK, REASON_COUNT};
        EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, d, &out));
        EXPECT_EQ(DOOR_ACT_HOLD, out.action);
        EXPECT_EQ(REASON_NO_CHANGE, out.reason);
    }
}

/**
 * @test UT-ArbiterRules-002
 * @brief Purpose: invalid input holds the door with INPUT_INVALID, above ignition off, speed and command.
 * @par Input
 *   validity INVALID, ignition off, speed 30, valid unlock command on the door
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor(LEFT).
 * @par Expected
 *   HOLD, INPUT_INVALID
 * @par Technique
 *   Decision table rule 4 vs 7, 10, 11 (priority)
 * @trace SWR-022, SWR-025, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut002_InvalidInputHolds)
{
    in.validity = VALIDITY_INVALID;
    in.ignition_on = false;
    in.speed_x10 = 30u;
    Command(true, true, ACTION_UNLOCK);
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(DOOR_ACT_HOLD, out.action);
    EXPECT_EQ(REASON_INPUT_INVALID, out.reason);
}

/**
 * @test UT-ArbiterRules-003
 * @brief Purpose: stale input holds the door with INPUT_STALE.
 * @par Input
 *   validity STALE, speed 30
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor(RIGHT).
 * @par Expected
 *   HOLD, INPUT_STALE
 * @par Technique
 *   Decision table rule 4 (stale class)
 * @trace SWR-013, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut003_StaleInputHolds)
{
    in.validity = VALIDITY_STALE;
    in.speed_x10 = 30u;
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_RIGHT, &out));
    EXPECT_EQ(DOOR_ACT_HOLD, out.action);
    EXPECT_EQ(REASON_INPUT_STALE, out.reason);
}

/**
 * @test UT-ArbiterRules-004
 * @brief Purpose: in the start window the door is held with INIT.
 * @par Input
 *   validity NONE, init_window TRUE
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor(LEFT).
 * @par Expected
 *   HOLD, INIT
 * @par Technique
 *   Decision table rule 4 (start window class)
 * @trace SWR-026, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut004_StartWindowInit)
{
    in.validity = VALIDITY_NONE;
    in.init_window = true;
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(DOOR_ACT_HOLD, out.action);
    EXPECT_EQ(REASON_INIT, out.reason);
}

/**
 * @test UT-ArbiterRules-005
 * @brief Purpose: no valid snapshot after the start window is reported as INPUT_STALE (D-ARB-01).
 * @par Input
 *   validity NONE, init_window FALSE
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor(LEFT).
 * @par Expected
 *   HOLD, INPUT_STALE
 * @par Technique
 *   Decision table rule 4 (no snapshot after window), design decision D-ARB-01
 * @trace SWR-026, SWR-033, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut005_NoSnapshotAfterWindow)
{
    in.validity = VALIDITY_NONE;
    in.init_window = false;
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(DOOR_ACT_HOLD, out.action);
    EXPECT_EQ(REASON_INPUT_STALE, out.reason);
}

/**
 * @test UT-ArbiterRules-006
 * @brief Purpose: ignition off releases the door, above auto-lock speed and driver lock.
 * @par Input
 *   valid input, ignition off, speed 30, valid lock command on the door
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor(RIGHT).
 * @par Expected
 *   RELEASE, IGNITION_OFF
 * @par Technique
 *   Decision table rule 7 vs 10, 11 (priority)
 * @trace SWR-020, SWR-025, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut006_IgnitionOffReleases)
{
    in.ignition_on = false;
    in.speed_x10 = 30u;
    Command(true, true, ACTION_LOCK);
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_RIGHT, &out));
    EXPECT_EQ(DOOR_ACT_RELEASE, out.action);
    EXPECT_EQ(REASON_IGNITION_OFF, out.reason);
}

/**
 * @test UT-ArbiterRules-007
 * @brief Purpose: the auto-lock threshold is 3.0 km/h inclusive.
 * @par Input
 *   speed_x10 29, 30, 3000
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor(LEFT) for each speed.
 * @par Expected
 *   29: HOLD NO_CHANGE; 30 and 3000: LOCK AUTO_LOCK_SPEED
 * @par Technique
 *   Boundary value analysis (threshold - 1, threshold, max)
 * @trace SWR-003, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut007_AutoLockThreshold)
{
    in.speed_x10 = 29u;
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(DOOR_ACT_HOLD, out.action);
    EXPECT_EQ(REASON_NO_CHANGE, out.reason);
    for (uint16_t s : {static_cast<uint16_t>(30u), static_cast<uint16_t>(3000u)}) {
        in.speed_x10 = s;
        EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
        EXPECT_EQ(DOOR_ACT_LOCK, out.action) << s;
        EXPECT_EQ(REASON_AUTO_LOCK_SPEED, out.reason) << s;
    }
}

/**
 * @test UT-ArbiterRules-008
 * @brief Purpose: auto-lock speed overrides a driver release on the door.
 * @par Input
 *   speed 30, valid unlock command on both doors
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor(LEFT).
 * @par Expected
 *   LOCK, AUTO_LOCK_SPEED
 * @par Technique
 *   Decision table rule 10 vs 11 (priority)
 * @trace SWR-003, SWR-004, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut008_SpeedOverridesRelease)
{
    in.speed_x10 = 30u;
    Command(true, true, ACTION_UNLOCK);
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(DOOR_ACT_LOCK, out.action);
    EXPECT_EQ(REASON_AUTO_LOCK_SPEED, out.reason);
}

/**
 * @test UT-ArbiterRules-009
 * @brief Purpose: a valid driver command sets the addressed door (lock -> LOCK, unlock -> RELEASE).
 * @par Input
 *   valid command on LEFT only; action LOCK, then UNLOCK
 * @par Procedure
 *   1. Decide LEFT with LOCK. 2. Decide LEFT with UNLOCK.
 * @par Expected
 *   LOCK DRIVER_COMMAND; RELEASE DRIVER_COMMAND
 * @par Technique
 *   Decision table rule 11, EC per action
 * @trace SWR-001, SWR-002, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut009_DriverCommandActions)
{
    Command(true, false, ACTION_LOCK);
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(DOOR_ACT_LOCK, out.action);
    EXPECT_EQ(REASON_DRIVER_COMMAND, out.reason);
    Command(true, false, ACTION_UNLOCK);
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(DOOR_ACT_RELEASE, out.action);
    EXPECT_EQ(REASON_DRIVER_COMMAND, out.reason);
}

/**
 * @test UT-ArbiterRules-010
 * @brief Purpose: a command that does not address the door, is invalid, or is absent does not decide it.
 * @par Input
 *   (a) valid lock on LEFT only, decide RIGHT; (b) present, invalid, both doors; (c) not present, valid flag, both doors
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor for each case.
 * @par Expected
 *   HOLD, NO_CHANGE each
 * @par Technique
 *   MC/DC of "present AND valid AND door": each condition FALSE with the others TRUE (pair: UT-ArbiterRules-009)
 * @trace SWR-001, SWR-023, SWR-034, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut010_CommandNotApplicable)
{
    Command(true, false, ACTION_LOCK);
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_RIGHT, &out));
    EXPECT_EQ(REASON_NO_CHANGE, out.reason);
    cmd = ValidCommand_t{true, false, {true, true}, ACTION_LOCK};
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(REASON_NO_CHANGE, out.reason);
    cmd = ValidCommand_t{false, true, {true, true}, ACTION_LOCK};
    EXPECT_EQ(E_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, &out));
    EXPECT_EQ(DOOR_ACT_HOLD, out.action);
    EXPECT_EQ(REASON_NO_CHANGE, out.reason);
}

/**
 * @test UT-ArbiterRules-011
 * @brief Purpose: NULL arguments and an out-of-range door are rejected without writing the output.
 * @par Input
 *   ctx NULL; ctx->input NULL; ctx->command NULL; out NULL; door DOOR_COUNT
 * @par Procedure
 *   1. Call ArbiterRules_DecideDoor for each case.
 * @par Expected
 *   E_NOT_OK each; out unchanged (reason REASON_COUNT)
 * @par Technique
 *   EC NULL pointer per pointer, boundary door = DOOR_COUNT (max + 1); MC/DC of the guard
 * @trace SWR-025, MOD-ArbiterRules
 */
TEST_F(ArbiterRules, Ut011_InvalidArguments)
{
    RuleContext_t noInput{nullptr, &cmd};
    RuleContext_t noCommand{&in, nullptr};
    EXPECT_EQ(E_NOT_OK, ArbiterRules_DecideDoor(nullptr, DOOR_LEFT, &out));
    EXPECT_EQ(E_NOT_OK, ArbiterRules_DecideDoor(&noInput, DOOR_LEFT, &out));
    EXPECT_EQ(E_NOT_OK, ArbiterRules_DecideDoor(&noCommand, DOOR_LEFT, &out));
    EXPECT_EQ(E_NOT_OK, ArbiterRules_DecideDoor(&ctx, DOOR_LEFT, nullptr));
    EXPECT_EQ(E_NOT_OK, ArbiterRules_DecideDoor(&ctx, DOOR_COUNT, &out));
    EXPECT_EQ(REASON_COUNT, out.reason);
}
