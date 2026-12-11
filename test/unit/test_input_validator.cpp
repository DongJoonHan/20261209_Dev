/**
 * @file test_input_validator.cpp
 * @brief SWE.4 unit tests of MOD-InputValidator (test basis: SWD-InputValidator 4, UTS-InputValidator).
 *
 * MOD-FieldCheck and MOD-Freshness (same component, already unit tested) are
 * linked uninstrumented as collaborators.
 * @trace MOD-InputValidator
 */
#include <gtest/gtest.h>
#include <functional>
#include "raw_builder.hpp"
extern "C" {
#include "input_validator_if.h"
}

namespace {
/** @brief Fixture: run started at 0 ms. */
class InputValidator : public ::testing::Test {
protected:
    void SetUp() override { ASSERT_EQ(E_OK, InputValidator_Init(0u)); }
    /** @brief Output preset to values no check would produce. */
    ValidInput_t Garbage()
    {
        ValidInput_t g{};
        g.validity = static_cast<InputValidity_t>(99);
        g.speed_x10 = 9999u;
        g.timestamp_ms = 0xDEADu;
        return g;
    }
};
} // namespace

/**
 * @test UT-InputValidator-001
 * @brief Purpose: a fully valid snapshot is converted field by field and reported VALID.
 * @par Input
 *   ts 20 ms, speed 2960 (2.96 km/h), gear 3, crash 2, left risk 1, fire 1, overtemp 1,
 *   adult 1, right ISOFIX 1, ignition 0, sensor_fault 1; now 20
 * @par Procedure
 *   1. Call InputValidator_CheckSnapshot.
 * @par Expected
 *   E_OK; VALID, speed_x10 29, timestamp 20, crash_valid TRUE CONFIRMED, flags as given,
 *   sensor_fault valid TRUE, init_window FALSE
 * @par Technique
 *   Equivalence partitioning (all fields valid, non-default values)
 * @trace SWR-022, SWR-024, MOD-InputValidator
 */
TEST_F(InputValidator, Ut001_ValidSnapshotConverted)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(2960);
    s.gear = rb::Present(3);
    s.crash_status = rb::Present(2);
    s.approach_risk[DOOR_LEFT] = rb::Present(1);
    s.fire = rb::Present(1);
    s.overtemp = rb::Present(1);
    s.adult = rb::Present(1);
    s.isofix[DOOR_RIGHT] = rb::Present(1);
    s.ignition_on = rb::Present(0);
    s.sensor_fault = rb::Present(1);
    ValidInput_t in = Garbage();
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    EXPECT_EQ(VALIDITY_VALID, in.validity);
    EXPECT_FALSE(in.init_window);
    EXPECT_EQ(29u, in.speed_x10);
    EXPECT_EQ(20u, in.timestamp_ms);
    EXPECT_TRUE(in.crash_valid);
    EXPECT_EQ(CRASH_CONFIRMED, in.crash);
    EXPECT_TRUE(in.approach_risk[DOOR_LEFT]);
    EXPECT_FALSE(in.approach_risk[DOOR_RIGHT]);
    EXPECT_TRUE(in.fire && in.overtemp && in.adult);
    EXPECT_FALSE(in.isofix[DOOR_LEFT]);
    EXPECT_TRUE(in.isofix[DOOR_RIGHT]);
    EXPECT_FALSE(in.ignition_on);
    EXPECT_TRUE(in.sensor_fault.valid);
    EXPECT_TRUE(in.sensor_fault.value);
}

/** @brief One invalid-field case: name and how to break the snapshot. */
struct InvalidField {
    const char *name;
    std::function<void(RawSnapshot_t &)> breakIt;
};

/** @brief Parameterised fixture for invalid fields other than crash_status and sensor_fault. */
class InputValidatorInvalidField : public ::testing::TestWithParam<InvalidField> {
protected:
    void SetUp() override { ASSERT_EQ(E_OK, InputValidator_Init(0u)); }
};

/**
 * @test UT-InputValidator-002
 * @brief Purpose: one invalid data field or time makes the snapshot INVALID; last valid values and time are kept.
 * @par Input
 *   valid snapshot at 20 ms (speed 0); then snapshot at 40 ms with speed 3000 (3.0 km/h)
 *   and exactly one field broken (parameter)
 * @par Procedure
 *   1. Check the valid snapshot at now 20. 2. Check the broken snapshot at now 40.
 * @par Expected
 *   E_OK; INVALID; speed_x10 0 and timestamp 20 from the last valid snapshot
 * @par Technique
 *   Equivalence partitioning: one invalid class per case (missing, bad format, out of range per field)
 * @trace SWR-022, SWR-032, MOD-InputValidator
 */
TEST_P(InputValidatorInvalidField, Ut002_OneInvalidFieldKeepsLastValid)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    ValidInput_t in{};
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    s = rb::Snapshot(40u);
    s.speed_mkph = rb::Present(3000);
    GetParam().breakIt(s);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(40u, &s, &in));
    EXPECT_EQ(VALIDITY_INVALID, in.validity);
    EXPECT_EQ(0u, in.speed_x10);
    EXPECT_EQ(20u, in.timestamp_ms);
}

INSTANTIATE_TEST_SUITE_P(
    Fields, InputValidatorInvalidField,
    ::testing::Values(
        InvalidField{"SpeedAboveMax", [](RawSnapshot_t &s) { s.speed_mkph = rb::Present(300040); }},
        InvalidField{"SpeedNegative", [](RawSnapshot_t &s) { s.speed_mkph = rb::Present(-40); }},
        InvalidField{"SpeedBadFormat", [](RawSnapshot_t &s) { s.speed_mkph = rb::BadFormat(); }},
        InvalidField{"GearUnknown", [](RawSnapshot_t &s) { s.gear = rb::Present(4); }},
        InvalidField{"GearMissing", [](RawSnapshot_t &s) { s.gear = rb::Missing(); }},
        InvalidField{"RiskLeftBadFormat", [](RawSnapshot_t &s) { s.approach_risk[DOOR_LEFT] = rb::BadFormat(); }},
        InvalidField{"RiskRightMissing", [](RawSnapshot_t &s) { s.approach_risk[DOOR_RIGHT] = rb::Missing(); }},
        InvalidField{"FireMissing", [](RawSnapshot_t &s) { s.fire = rb::Missing(); }},
        InvalidField{"OvertempMissing", [](RawSnapshot_t &s) { s.overtemp = rb::Missing(); }},
        InvalidField{"AdultMissing", [](RawSnapshot_t &s) { s.adult = rb::Missing(); }},
        InvalidField{"IsofixLeftMissing", [](RawSnapshot_t &s) { s.isofix[DOOR_LEFT] = rb::Missing(); }},
        InvalidField{"IsofixRightMissing", [](RawSnapshot_t &s) { s.isofix[DOOR_RIGHT] = rb::Missing(); }},
        InvalidField{"IgnitionMissing", [](RawSnapshot_t &s) { s.ignition_on = rb::Missing(); }},
        InvalidField{"TimeMissing", [](RawSnapshot_t &s) { s.timestamp.status = FIELD_MISSING; }},
        InvalidField{"TimeNegative", [](RawSnapshot_t &s) { s.timestamp.value_us = -1000; }},
        InvalidField{"TimeOlderThanLast", [](RawSnapshot_t &s) { s.timestamp.value_us = 19000; }},
        InvalidField{"TimeInFuture", [](RawSnapshot_t &s) { s.timestamp.value_us = 41000; }}),
    [](const ::testing::TestParamInfo<InvalidField> &i) { return std::string(i.param.name); });

/**
 * @test UT-InputValidator-003
 * @brief Purpose: an unknown crash_status makes the snapshot INVALID and crash unusable; sensor_fault stays usable.
 * @par Input
 *   snapshot at 20 ms with crash_status 3 and sensor_fault 1
 * @par Procedure
 *   1. Call InputValidator_CheckSnapshot at now 20.
 * @par Expected
 *   validity NONE (no valid snapshot yet), crash_valid FALSE, sensor_fault valid TRUE value TRUE
 * @par Technique
 *   EC invalid crash_status; field-level validity (DEC-019); MC/DC all_valid "crash_valid" condition
 * @trace SWR-022, DEC-019, MOD-InputValidator
 */
TEST_F(InputValidator, Ut003_CrashInvalidSensorFaultUsable)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.crash_status = rb::Present(3);
    s.sensor_fault = rb::Present(1);
    ValidInput_t in = Garbage();
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    EXPECT_EQ(VALIDITY_NONE, in.validity);
    EXPECT_TRUE(in.init_window);
    EXPECT_FALSE(in.crash_valid);
    EXPECT_TRUE(in.sensor_fault.valid);
    EXPECT_TRUE(in.sensor_fault.value);
}

/**
 * @test UT-InputValidator-004
 * @brief Purpose: a missing sensor_fault makes the snapshot INVALID; a valid crash CONFIRMED stays usable.
 * @par Input
 *   valid snapshot at 20 ms; snapshot at 40 ms with sensor_fault missing and crash_status 2
 * @par Procedure
 *   1. Check valid snapshot at 20. 2. Check the second at 40.
 * @par Expected
 *   INVALID; sensor_fault.valid FALSE; crash_valid TRUE, CONFIRMED
 * @par Technique
 *   EC missing sensor_fault; field-level validity (DEC-019); MC/DC all_valid "sensor_fault valid" condition
 * @trace SWR-022, DEC-019, MOD-InputValidator
 */
TEST_F(InputValidator, Ut004_SensorFaultInvalidCrashUsable)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    ValidInput_t in{};
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    s = rb::Snapshot(40u);
    s.sensor_fault = rb::Missing();
    s.crash_status = rb::Present(2);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(40u, &s, &in));
    EXPECT_EQ(VALIDITY_INVALID, in.validity);
    EXPECT_FALSE(in.sensor_fault.valid);
    EXPECT_TRUE(in.crash_valid);
    EXPECT_EQ(CRASH_CONFIRMED, in.crash);
}

/**
 * @test UT-InputValidator-005
 * @brief Purpose: without a new snapshot, the last valid values (including crash and sensor_fault) are used while fresh.
 * @par Input
 *   valid snapshot at 20 ms with speed 3000 and crash 1; then no snapshot at now 220
 * @par Procedure
 *   1. Check the snapshot at 20. 2. Check NULL at 220.
 * @par Expected
 *   VALID; speed_x10 30; crash_valid TRUE PENDING; sensor_fault valid
 * @par Technique
 *   State "fresh, no new snapshot"; boundary stale limit (220 - 20 = 200)
 * @trace SWR-013, DEC-019, MOD-InputValidator
 */
TEST_F(InputValidator, Ut005_NoSnapshotWhileFresh)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(3000);
    s.crash_status = rb::Present(1);
    ValidInput_t in{};
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    in = Garbage();
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(220u, nullptr, &in));
    EXPECT_EQ(VALIDITY_VALID, in.validity);
    EXPECT_EQ(30u, in.speed_x10);
    EXPECT_TRUE(in.crash_valid);
    EXPECT_EQ(CRASH_PENDING, in.crash);
    EXPECT_TRUE(in.sensor_fault.valid);
}

/**
 * @test UT-InputValidator-006
 * @brief Purpose: without a new snapshot after the stale limit, input is STALE and crash and sensor_fault are unusable.
 * @par Input
 *   valid snapshot at 20 ms; no snapshot at now 221
 * @par Procedure
 *   1. Check the snapshot at 20. 2. Check NULL at 221.
 * @par Expected
 *   STALE; crash_valid FALSE; sensor_fault.valid FALSE
 * @par Technique
 *   Boundary stale limit + 1; decision table of IV_SelectSafetyFields (no snapshot, not VALID)
 * @trace SWR-013, DEC-019, MOD-InputValidator
 */
TEST_F(InputValidator, Ut006_NoSnapshotStale)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    ValidInput_t in{};
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(221u, nullptr, &in));
    EXPECT_EQ(VALIDITY_STALE, in.validity);
    EXPECT_FALSE(in.crash_valid);
    EXPECT_FALSE(in.sensor_fault.valid);
}

/**
 * @test UT-InputValidator-007
 * @brief Purpose: with no snapshot at all, validity is NONE and the start window ends after 200 ms.
 * @par Input
 *   no snapshot; now 200 and 201 (start 0)
 * @par Procedure
 *   1. Check NULL at 200. 2. Check NULL at 201.
 * @par Expected
 *   NONE both; init_window TRUE then FALSE; crash_valid FALSE
 * @par Technique
 *   Boundary value of the start window (SWR-026: DEGRADED after 220 ms without a snapshot)
 * @trace SWR-026, SWR-033, MOD-InputValidator
 */
TEST_F(InputValidator, Ut007_NoSnapshotEver)
{
    ValidInput_t in = Garbage();
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(200u, nullptr, &in));
    EXPECT_EQ(VALIDITY_NONE, in.validity);
    EXPECT_TRUE(in.init_window);
    EXPECT_FALSE(in.crash_valid);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(201u, nullptr, &in));
    EXPECT_FALSE(in.init_window);
}

/**
 * @test UT-InputValidator-008
 * @brief Purpose: a valid snapshot after an invalid one restores VALID in the same cycle.
 * @par Input
 *   valid at 20; gear 9 at 40; valid with speed 3000 at 60
 * @par Procedure
 *   1. Check the three snapshots in order.
 * @par Expected
 *   INVALID at 40; VALID at 60 with speed_x10 30 and timestamp 60
 * @par Technique
 *   State transition INVALID -> VALID (SWR-024)
 * @trace SWR-024, MOD-InputValidator
 */
TEST_F(InputValidator, Ut008_RecoveryAfterInvalid)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    ValidInput_t in{};
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    s = rb::Snapshot(40u);
    s.gear = rb::Present(9);
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(40u, &s, &in));
    EXPECT_EQ(VALIDITY_INVALID, in.validity);
    s = rb::Snapshot(60u);
    s.speed_mkph = rb::Present(3000);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(60u, &s, &in));
    EXPECT_EQ(VALIDITY_VALID, in.validity);
    EXPECT_EQ(30u, in.speed_x10);
    EXPECT_EQ(60u, in.timestamp_ms);
}

/**
 * @test UT-InputValidator-009
 * @brief Purpose: a NULL output is rejected and the snapshot is not accepted.
 * @par Input
 *   valid snapshot at 20 with out NULL; then NULL snapshot at 20
 * @par Procedure
 *   1. Call CheckSnapshot(20, &s, NULL). 2. Call CheckSnapshot(20, NULL, &in).
 * @par Expected
 *   E_NOT_OK; then NONE (nothing was accepted)
 * @par Technique
 *   EC NULL pointer
 * @trace SWR-022, MOD-InputValidator
 */
TEST_F(InputValidator, Ut009_NullOutput)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    ValidInput_t in{};
    EXPECT_EQ(E_NOT_OK, InputValidator_CheckSnapshot(20u, &s, nullptr));
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(20u, nullptr, &in));
    EXPECT_EQ(VALIDITY_NONE, in.validity);
}

/**
 * @test UT-InputValidator-010
 * @brief Purpose: Init forgets the last valid snapshot.
 * @par Input
 *   valid snapshot at 20; Init(1000); no snapshot at 1100
 * @par Procedure
 *   1. Check snapshot. 2. Init(1000). 3. Check NULL at 1100.
 * @par Expected
 *   NONE, init_window TRUE, speed_x10 0
 * @par Technique
 *   State transition (restart)
 * @trace SWR-026, MOD-InputValidator
 */
TEST_F(InputValidator, Ut010_InitForgets)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(5000);
    ValidInput_t in{};
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    EXPECT_EQ(E_OK, InputValidator_Init(1000u));
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(1100u, nullptr, &in));
    EXPECT_EQ(VALIDITY_NONE, in.validity);
    EXPECT_TRUE(in.init_window);
    EXPECT_EQ(0u, in.speed_x10);
}

/**
 * @test UT-InputValidator-011
 * @brief Purpose: no command gives present FALSE and no addressed door.
 * @par Input
 *   raw NULL; out preset present/valid/doors TRUE
 * @par Procedure
 *   1. Call InputValidator_CheckCommand(NULL, &c).
 * @par Expected
 *   E_OK; present FALSE, valid FALSE, both doors FALSE
 * @par Technique
 *   EC no command (SWR-034 command_result NONE)
 * @trace SWR-034, MOD-InputValidator
 */
TEST_F(InputValidator, Ut011_NoCommand)
{
    ValidCommand_t c{true, true, {true, true}, ACTION_UNLOCK};
    EXPECT_EQ(E_OK, InputValidator_CheckCommand(nullptr, &c));
    EXPECT_FALSE(c.present);
    EXPECT_FALSE(c.valid);
    EXPECT_FALSE(c.door[DOOR_LEFT]);
    EXPECT_FALSE(c.door[DOOR_RIGHT]);
}

/**
 * @test UT-InputValidator-012
 * @brief Purpose: side left, right and all address the right doors for every source and both actions.
 * @par Input
 *   side 0..2 x action 0..1 x source 0..3 (24 commands)
 * @par Procedure
 *   1. Call InputValidator_CheckCommand for each.
 * @par Expected
 *   present and valid TRUE; left door for side 0 and 2; right door for side 1 and 2; action as given
 * @par Technique
 *   Equivalence partitioning over all valid codes (SWR-001 12 combinations per action)
 * @trace SWR-001, SWR-002, MOD-InputValidator
 */
TEST_F(InputValidator, Ut012_ValidCommands)
{
    for (int32_t side = 0; side <= 2; side++) {
        for (int32_t action = 0; action <= 1; action++) {
            for (int32_t source = 0; source <= 3; source++) {
                RawCommand_t r = rb::Command(side, action, source);
                ValidCommand_t c{};
                EXPECT_EQ(E_OK, InputValidator_CheckCommand(&r, &c));
                EXPECT_TRUE(c.present && c.valid);
                EXPECT_EQ(side != 1, c.door[DOOR_LEFT]) << side;
                EXPECT_EQ(side != 0, c.door[DOOR_RIGHT]) << side;
                EXPECT_EQ(static_cast<Action_t>(action), c.action);
            }
        }
    }
}

/**
 * @test UT-InputValidator-013
 * @brief Purpose: an unknown or missing command field makes the command invalid with no door addressed.
 * @par Input
 *   side 3 ("middle"); action 2 ("toggle"); source 4 ("sms"); side missing
 * @par Procedure
 *   1. Call InputValidator_CheckCommand for each.
 * @par Expected
 *   E_OK; present TRUE, valid FALSE, both doors FALSE
 * @par Technique
 *   EC one invalid class per case (SWR-023 examples); MC/DC of the three field conditions
 * @trace SWR-023, MOD-InputValidator
 */
TEST_F(InputValidator, Ut013_InvalidCommands)
{
    RawCommand_t cases[] = {rb::Command(3, 0), rb::Command(0, 2), rb::Command(0, 0, 4),
                            RawCommand_t{rb::Missing(), rb::Present(0), rb::Present(0)}};
    for (const RawCommand_t &r : cases) {
        ValidCommand_t c{false, true, {true, true}, ACTION_UNLOCK};
        EXPECT_EQ(E_OK, InputValidator_CheckCommand(&r, &c));
        EXPECT_TRUE(c.present);
        EXPECT_FALSE(c.valid);
        EXPECT_FALSE(c.door[DOOR_LEFT] || c.door[DOOR_RIGHT]);
    }
}

/**
 * @test UT-InputValidator-014
 * @brief Purpose: a NULL command output is rejected.
 * @par Input
 *   valid raw command, out NULL
 * @par Procedure
 *   1. Call InputValidator_CheckCommand(&r, NULL).
 * @par Expected
 *   E_NOT_OK
 * @par Technique
 *   EC NULL pointer
 * @trace SWR-023, MOD-InputValidator
 */
TEST_F(InputValidator, Ut014_CommandNullOutput)
{
    RawCommand_t r = rb::Command(rb::ALL, rb::LOCK);
    EXPECT_EQ(E_NOT_OK, InputValidator_CheckCommand(&r, nullptr));
}
