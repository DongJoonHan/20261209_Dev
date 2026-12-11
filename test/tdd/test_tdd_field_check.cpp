/**
 * @file test_tdd_field_check.cpp
 * @brief TDD tests written while implementing MOD-FieldCheck.
 * @trace MOD-FieldCheck
 */
#include <gtest/gtest.h>
#include "raw_builder.hpp"
extern "C" {
#include "field_check.h"
}

/** @test TDD-FieldCheck-001 @brief Boolean 0/1 accepted, 2 and missing rejected. @trace SWR-022 */
TEST(TddFieldCheck, Tdd001_Bool)
{
    bool v = false;
    RawField_t f = rb::Present(1);
    EXPECT_EQ(E_OK, FieldCheck_Bool(&f, &v));
    EXPECT_TRUE(v);
    f = rb::Present(2);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Bool(&f, &v));
    f = rb::Missing();
    EXPECT_EQ(E_NOT_OK, FieldCheck_Bool(&f, &v));
}

/** @test TDD-FieldCheck-002 @brief Speed is floored to 0.1 km/h; 300.0 valid, 300.001 invalid. @trace SWR-022, DEC-021 */
TEST(TddFieldCheck, Tdd002_Speed)
{
    uint16_t s = 0;
    RawField_t f = rb::Present(2960);
    EXPECT_EQ(E_OK, FieldCheck_Speed(&f, &s));
    EXPECT_EQ(29u, s);
    f = rb::Present(300000);
    EXPECT_EQ(E_OK, FieldCheck_Speed(&f, &s));
    EXPECT_EQ(3000u, s);
    f = rb::Present(300001);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Speed(&f, &s));
    f = rb::Present(-1);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Speed(&f, &s));
}

/** @test TDD-FieldCheck-003 @brief Code checked against its maximum. @trace SWR-023 */
TEST(TddFieldCheck, Tdd003_Code)
{
    uint8_t c = 9u;
    RawField_t f = rb::Present(3);
    EXPECT_EQ(E_OK, FieldCheck_Code(&f, 3u, &c));
    EXPECT_EQ(3u, c);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Code(&f, 2u, &c));
}

/** @test TDD-FieldCheck-004 @brief Time floored to ms with the upper limit. @trace SWR-032 */
TEST(TddFieldCheck, Tdd004_Time)
{
    uint32_t t = 0u;
    RawTime_t f{FIELD_PRESENT, 1999};
    EXPECT_EQ(E_OK, FieldCheck_Time(&f, &t));
    EXPECT_EQ(1u, t);
    f.value_us = 4294967295000LL;
    EXPECT_EQ(E_OK, FieldCheck_Time(&f, &t));
    EXPECT_EQ(4294967295u, t);
    f.value_us = 4294967295001LL;
    EXPECT_EQ(E_NOT_OK, FieldCheck_Time(&f, &t));
}
