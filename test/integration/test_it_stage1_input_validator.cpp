/**
 * @file test_it_stage1_input_validator.cpp
 * @brief SWE.5 integration stage 1: COMP-InputValidator (MOD-InputValidator + MOD-FieldCheck + MOD-Freshness).
 *
 * Test basis: SWA-ECL 3 (IF-InputValidator), SWD-InputValidator 5 (module interplay), ITS 3.
 * Inputs enter through IF-InputValidator; results are observed in its outputs only.
 * @trace IF-InputValidator
 */
#include <gtest/gtest.h>
#include "raw_builder.hpp"
extern "C" {
#include "input_validator_if.h"
}

namespace {
/** @brief Fixture: component started at 0 ms. */
class ItStage1 : public ::testing::Test {
protected:
    void SetUp() override { ASSERT_EQ(E_OK, InputValidator_Init(0u)); }
    ValidInput_t in{};
};
} // namespace

/**
 * @test IT-001
 * @brief Purpose: raw speed and time are delivered through the component converted to the internal units.
 * @par Interface
 *   IF-InputValidator::InputValidator_CheckSnapshot (MOD-FieldCheck -> MOD-InputValidator -> caller)
 * @par Input
 *   speed 2999 (2.999 km/h) at ts 20.999 ms; then speed 3000 (3.0 km/h) at ts 40.000 ms
 * @par Procedure
 *   1. Init(0). 2. CheckSnapshot(21, s1). 3. CheckSnapshot(40, s2).
 * @par Expected
 *   VALID; speed_x10 29 then 30; timestamp_ms 20 then 40
 * @par Technique
 *   Interface test + boundary value (auto-lock threshold - 0.001, threshold), floor conversion
 * @trace IF-InputValidator, SWR-003, SWR-022, DEC-021
 */
TEST_F(ItStage1, It001_ConvertedDataDelivered)
{
    RawSnapshot_t s = rb::Snapshot(0u);
    s.speed_mkph = rb::Present(2999);
    s.timestamp.value_us = 20999;
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(21u, &s, &in));
    EXPECT_EQ(VALIDITY_VALID, in.validity);
    EXPECT_EQ(29u, in.speed_x10);
    EXPECT_EQ(20u, in.timestamp_ms);
    s = rb::Snapshot(40u);
    s.speed_mkph = rb::Present(3000);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(40u, &s, &in));
    EXPECT_EQ(30u, in.speed_x10);
    EXPECT_EQ(40u, in.timestamp_ms);
}

/**
 * @test IT-002
 * @brief Purpose: an out-of-order snapshot time is refused by MOD-Freshness and reported as INVALID without moving the last valid time.
 * @par Interface
 *   IF-InputValidator::InputValidator_CheckSnapshot (MOD-Freshness -> MOD-InputValidator)
 * @par Input
 *   valid snapshot at 1000 ms; then at now 1100: ts 999, ts 1101, ts 1000 with speed 3.0 km/h
 * @par Procedure
 *   1. CheckSnapshot(1000, ts 1000). 2. CheckSnapshot(1100, ts 999). 3. CheckSnapshot(1100, ts 1101).
 *   4. CheckSnapshot(1100, ts 1000, speed 3000).
 * @par Expected
 *   2 and 3: INVALID, timestamp_ms stays 1000. 4: same time accepted, VALID, speed_x10 30
 * @par Technique
 *   Interface test + boundary value (last valid - 1, now + 1, same time), state interplay
 * @trace IF-InputValidator, SWR-032, SWR-013
 */
TEST_F(ItStage1, It002_TimeOrderAcrossModules)
{
    RawSnapshot_t s = rb::Snapshot(1000u);
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(1000u, &s, &in));
    s = rb::Snapshot(999u);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(1100u, &s, &in));
    EXPECT_EQ(VALIDITY_INVALID, in.validity);
    EXPECT_EQ(1000u, in.timestamp_ms);
    s = rb::Snapshot(1101u);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(1100u, &s, &in));
    EXPECT_EQ(VALIDITY_INVALID, in.validity);
    EXPECT_EQ(1000u, in.timestamp_ms);
    s = rb::Snapshot(1000u);
    s.speed_mkph = rb::Present(3000);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(1100u, &s, &in));
    EXPECT_EQ(VALIDITY_VALID, in.validity);
    EXPECT_EQ(30u, in.speed_x10);
}

/**
 * @test IT-003
 * @brief Purpose: freshness kept in MOD-Freshness is reflected in the component output: VALID up to 200 ms, STALE after.
 * @par Interface
 *   IF-InputValidator::InputValidator_CheckSnapshot (state of MOD-Freshness -> caller)
 * @par Input
 *   valid snapshot at 20 ms; no snapshot at now 220 and 221
 * @par Procedure
 *   1. CheckSnapshot(20, s). 2. CheckSnapshot(220, NULL). 3. CheckSnapshot(221, NULL).
 * @par Expected
 *   220 VALID; 221 STALE
 * @par Technique
 *   Interface test + boundary value (stale limit, + 1), state interplay
 * @trace IF-InputValidator, SWR-013
 */
TEST_F(ItStage1, It003_StaleThroughComponent)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(220u, nullptr, &in));
    EXPECT_EQ(VALIDITY_VALID, in.validity);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(221u, nullptr, &in));
    EXPECT_EQ(VALIDITY_STALE, in.validity);
}

/**
 * @test IT-004
 * @brief Purpose: command codes are checked by MOD-FieldCheck through the component; error returns reach the caller.
 * @par Interface
 *   IF-InputValidator::InputValidator_CheckCommand, InputValidator_CheckSnapshot (E_NOT_OK paths)
 * @par Input
 *   side all (2) and side 3; NULL outputs
 * @par Procedure
 *   1. CheckCommand(side 2). 2. CheckCommand(side 3). 3. CheckCommand(&r, NULL). 4. CheckSnapshot(0, &s, NULL).
 * @par Expected
 *   1 valid, both doors; 2 present, invalid; 3 and 4 E_NOT_OK
 * @par Technique
 *   Interface test + boundary value (side max, max + 1), error propagation
 * @trace IF-InputValidator, SWR-001, SWR-023
 */
TEST_F(ItStage1, It004_CommandAndErrors)
{
    ValidCommand_t c{};
    RawCommand_t r = rb::Command(2, rb::LOCK);
    EXPECT_EQ(E_OK, InputValidator_CheckCommand(&r, &c));
    EXPECT_TRUE(c.valid && c.door[DOOR_LEFT] && c.door[DOOR_RIGHT]);
    r = rb::Command(3, rb::LOCK);
    EXPECT_EQ(E_OK, InputValidator_CheckCommand(&r, &c));
    EXPECT_TRUE(c.present);
    EXPECT_FALSE(c.valid);
    EXPECT_EQ(E_NOT_OK, InputValidator_CheckCommand(&r, nullptr));
    RawSnapshot_t s = rb::Snapshot(0u);
    EXPECT_EQ(E_NOT_OK, InputValidator_CheckSnapshot(0u, &s, nullptr));
}

/**
 * @test IT-005
 * @brief Purpose: Init restarts the component (MOD-Freshness state included).
 * @par Interface
 *   IF-InputValidator::InputValidator_Init (call order: Init before checks)
 * @par Input
 *   valid snapshot at 20; Init(500); no snapshot at 700 and 701
 * @par Procedure
 *   1. CheckSnapshot(20, s). 2. Init(500). 3. CheckSnapshot(700, NULL). 4. CheckSnapshot(701, NULL).
 * @par Expected
 *   NONE; init_window TRUE at 700, FALSE at 701
 * @par Technique
 *   Interface test + state transition (restart), boundary value of the start window
 * @trace IF-InputValidator, SWR-026, SWR-033
 */
TEST_F(ItStage1, It005_InitRestarts)
{
    RawSnapshot_t s = rb::Snapshot(20u);
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    EXPECT_EQ(E_OK, InputValidator_Init(500u));
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(700u, nullptr, &in));
    EXPECT_EQ(VALIDITY_NONE, in.validity);
    EXPECT_TRUE(in.init_window);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(701u, nullptr, &in));
    EXPECT_FALSE(in.init_window);
}
