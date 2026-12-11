/**
 * @file test_tdd_input_validator.cpp
 * @brief TDD tests written while implementing MOD-InputValidator.
 * @trace MOD-InputValidator
 */
#include <gtest/gtest.h>
#include "raw_builder.hpp"
extern "C" {
#include "input_validator_if.h"
}

/** @test TDD-InputValidator-001 @brief Valid snapshot is converted and VALID. @trace SWR-022, SWR-024 */
TEST(TddInputValidator, Tdd001_ValidSnapshot)
{
    ValidInput_t in{};
    RawSnapshot_t s = rb::Snapshot(20u);
    s.speed_mkph = rb::Present(3000);
    ASSERT_EQ(E_OK, InputValidator_Init(0u));
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    EXPECT_EQ(VALIDITY_VALID, in.validity);
    EXPECT_EQ(30u, in.speed_x10);
    EXPECT_TRUE(in.ignition_on);
    EXPECT_EQ(20u, in.timestamp_ms);
}

/** @test TDD-InputValidator-002 @brief Invalid field gives INVALID and keeps the last valid values. @trace SWR-022 */
TEST(TddInputValidator, Tdd002_InvalidKeepsLast)
{
    ValidInput_t in{};
    RawSnapshot_t s = rb::Snapshot(20u);
    ASSERT_EQ(E_OK, InputValidator_Init(0u));
    ASSERT_EQ(E_OK, InputValidator_CheckSnapshot(20u, &s, &in));
    s = rb::Snapshot(40u);
    s.speed_mkph = rb::Present(3000);
    s.gear = rb::Present(4);
    EXPECT_EQ(E_OK, InputValidator_CheckSnapshot(40u, &s, &in));
    EXPECT_EQ(VALIDITY_INVALID, in.validity);
    EXPECT_EQ(0u, in.speed_x10);
}

/** @test TDD-InputValidator-003 @brief Command side=all addresses both doors; unknown side is invalid. @trace SWR-001, SWR-023 */
TEST(TddInputValidator, Tdd003_Command)
{
    ValidCommand_t c{};
    RawCommand_t r = rb::Command(rb::ALL, rb::UNLOCK, 3);
    EXPECT_EQ(E_OK, InputValidator_CheckCommand(&r, &c));
    EXPECT_TRUE(c.present && c.valid && c.door[DOOR_LEFT] && c.door[DOOR_RIGHT]);
    EXPECT_EQ(ACTION_UNLOCK, c.action);
    r = rb::Command(3, rb::LOCK);
    EXPECT_EQ(E_OK, InputValidator_CheckCommand(&r, &c));
    EXPECT_TRUE(c.present);
    EXPECT_FALSE(c.valid);
    EXPECT_EQ(E_OK, InputValidator_CheckCommand(nullptr, &c));
    EXPECT_FALSE(c.present);
}
