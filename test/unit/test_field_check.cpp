/**
 * @file test_field_check.cpp
 * @brief SWE.4 unit tests of MOD-FieldCheck (test basis: SWD-InputValidator 2, UTS-FieldCheck).
 * @trace MOD-FieldCheck
 */
#include <gtest/gtest.h>
#include "raw_builder.hpp"
extern "C" {
#include "field_check.h"
}

/**
 * @test UT-FieldCheck-001
 * @brief Purpose: boolean codes 0 and 1 are valid and map to FALSE and TRUE.
 * @par Input
 *   field PRESENT 0, then PRESENT 1; value preset to the opposite
 * @par Procedure
 *   1. Call FieldCheck_Bool for each value.
 * @par Expected
 *   E_OK; value FALSE for 0, TRUE for 1
 * @par Technique
 *   Equivalence partitioning (EC1 valid 0, EC2 valid 1), boundary 0 and max
 * @trace SWR-022, MOD-FieldCheck
 */
TEST(FieldCheck, Ut001_BoolValidValues)
{
    bool v = true;
    RawField_t f = rb::Present(0);
    EXPECT_EQ(E_OK, FieldCheck_Bool(&f, &v));
    EXPECT_FALSE(v);
    f = rb::Present(1);
    EXPECT_EQ(E_OK, FieldCheck_Bool(&f, &v));
    EXPECT_TRUE(v);
}

/**
 * @test UT-FieldCheck-002
 * @brief Purpose: a boolean code above 1 is invalid and the output is not written.
 * @par Input
 *   field PRESENT 2; value preset TRUE
 * @par Procedure
 *   1. Call FieldCheck_Bool.
 * @par Expected
 *   E_NOT_OK; value still TRUE
 * @par Technique
 *   Boundary value (max + 1), EC3 invalid above range
 * @trace SWR-022, MOD-FieldCheck
 */
TEST(FieldCheck, Ut002_BoolAboveRange)
{
    bool v = true;
    RawField_t f = rb::Present(2);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Bool(&f, &v));
    EXPECT_TRUE(v);
}

/**
 * @test UT-FieldCheck-003
 * @brief Purpose: a negative boolean code is invalid.
 * @par Input
 *   field PRESENT -1; value preset FALSE
 * @par Procedure
 *   1. Call FieldCheck_Bool.
 * @par Expected
 *   E_NOT_OK; value still FALSE
 * @par Technique
 *   Boundary value (min - 1), EC4 invalid below range
 * @trace SWR-022, MOD-FieldCheck
 */
TEST(FieldCheck, Ut003_BoolBelowRange)
{
    bool v = false;
    RawField_t f = rb::Present(-1);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Bool(&f, &v));
    EXPECT_FALSE(v);
}

/**
 * @test UT-FieldCheck-004
 * @brief Purpose: a missing boolean field is invalid.
 * @par Input
 *   field MISSING (value 1 ignored)
 * @par Procedure
 *   1. Call FieldCheck_Bool.
 * @par Expected
 *   E_NOT_OK; value unchanged
 * @par Technique
 *   EC5 missing field
 * @trace SWR-022, MOD-FieldCheck
 */
TEST(FieldCheck, Ut004_BoolMissing)
{
    bool v = false;
    RawField_t f{FIELD_MISSING, 1};
    EXPECT_EQ(E_NOT_OK, FieldCheck_Bool(&f, &v));
    EXPECT_FALSE(v);
}

/**
 * @test UT-FieldCheck-005
 * @brief Purpose: a boolean field of the wrong type is invalid.
 * @par Input
 *   field BAD_FORMAT (value 1 ignored)
 * @par Procedure
 *   1. Call FieldCheck_Bool.
 * @par Expected
 *   E_NOT_OK; value unchanged
 * @par Technique
 *   EC6 bad format
 * @trace SWR-022, MOD-FieldCheck
 */
TEST(FieldCheck, Ut005_BoolBadFormat)
{
    bool v = false;
    RawField_t f{FIELD_BAD_FORMAT, 1};
    EXPECT_EQ(E_NOT_OK, FieldCheck_Bool(&f, &v));
    EXPECT_FALSE(v);
}

/**
 * @test UT-FieldCheck-006
 * @brief Purpose: NULL field or NULL output is rejected.
 * @par Input
 *   (NULL, &v) and (&f valid, NULL)
 * @par Procedure
 *   1. Call FieldCheck_Bool with each NULL argument.
 * @par Expected
 *   E_NOT_OK both; v unchanged
 * @par Technique
 *   EC7 NULL pointer (each pointer separately)
 * @trace SWR-022, MOD-FieldCheck
 */
TEST(FieldCheck, Ut006_BoolNullArguments)
{
    bool v = false;
    RawField_t f = rb::Present(1);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Bool(nullptr, &v));
    EXPECT_FALSE(v);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Bool(&f, nullptr));
}

/**
 * @test UT-FieldCheck-007
 * @brief Purpose: codes 0 and max_code are valid; max_code + 1 and -1 are not.
 * @par Input
 *   max_code 3; values 0, 3, 4, -1; code preset 9
 * @par Procedure
 *   1. Call FieldCheck_Code for each value.
 * @par Expected
 *   0 -> E_OK 0; 3 -> E_OK 3; 4 -> E_NOT_OK; -1 -> E_NOT_OK (code stays 3)
 * @par Technique
 *   Boundary value analysis (min, max, max + 1, min - 1)
 * @trace SWR-022, SWR-023, MOD-FieldCheck
 */
TEST(FieldCheck, Ut007_CodeBoundaries)
{
    uint8_t c = 9u;
    RawField_t f = rb::Present(0);
    EXPECT_EQ(E_OK, FieldCheck_Code(&f, 3u, &c));
    EXPECT_EQ(0u, c);
    f = rb::Present(3);
    EXPECT_EQ(E_OK, FieldCheck_Code(&f, 3u, &c));
    EXPECT_EQ(3u, c);
    f = rb::Present(4);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Code(&f, 3u, &c));
    f = rb::Present(-1);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Code(&f, 3u, &c));
    EXPECT_EQ(3u, c);
}

/**
 * @test UT-FieldCheck-008
 * @brief Purpose: missing code field and NULL output are rejected.
 * @par Input
 *   field MISSING; then valid field with code NULL
 * @par Procedure
 *   1. Call FieldCheck_Code for each.
 * @par Expected
 *   E_NOT_OK both; code unchanged
 * @par Technique
 *   EC missing field, EC NULL output
 * @trace SWR-023, MOD-FieldCheck
 */
TEST(FieldCheck, Ut008_CodeMissingAndNull)
{
    uint8_t c = 9u;
    RawField_t f = rb::Missing();
    EXPECT_EQ(E_NOT_OK, FieldCheck_Code(&f, 2u, &c));
    EXPECT_EQ(9u, c);
    f = rb::Present(1);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Code(&f, 2u, nullptr));
}

/**
 * @test UT-FieldCheck-009
 * @brief Purpose: speed is floored to 0.1 km/h inside 0.0..300.0 km/h.
 * @par Input
 *   raw 0, 2960 (2.96 km/h), 2999, 3000, 300000
 * @par Procedure
 *   1. Call FieldCheck_Speed for each.
 * @par Expected
 *   E_OK; 0, 29, 29, 30, 3000
 * @par Technique
 *   Boundary value (min, max, 3.0 km/h threshold - 0.001, threshold), floor conversion (DEC-021)
 * @trace SWR-003, SWR-022, MOD-FieldCheck
 */
TEST(FieldCheck, Ut009_SpeedConversion)
{
    const int32_t raw[] = {0, 2960, 2999, 3000, 300000};
    const uint16_t expected[] = {0u, 29u, 29u, 30u, 3000u};
    for (size_t i = 0; i < sizeof(raw) / sizeof(raw[0]); i++) {
        uint16_t s = 0xFFFFu;
        RawField_t f = rb::Present(raw[i]);
        EXPECT_EQ(E_OK, FieldCheck_Speed(&f, &s)) << raw[i];
        EXPECT_EQ(expected[i], s) << raw[i];
    }
}

/**
 * @test UT-FieldCheck-010
 * @brief Purpose: speed above 300.0 km/h or below 0 is invalid, before conversion.
 * @par Input
 *   raw 300001 (300.001 km/h), 300040 (300.04 km/h), -1, -40 (-0.04 km/h)
 * @par Procedure
 *   1. Call FieldCheck_Speed for each.
 * @par Expected
 *   E_NOT_OK; output unchanged (0xFFFF)
 * @par Technique
 *   Boundary value (max + 1, min - 1), SRS SWR-022 examples
 * @trace SWR-022, DEC-021, MOD-FieldCheck
 */
TEST(FieldCheck, Ut010_SpeedOutOfRange)
{
    const int32_t raw[] = {300001, 300040, -1, -40};
    for (int32_t r : raw) {
        uint16_t s = 0xFFFFu;
        RawField_t f = rb::Present(r);
        EXPECT_EQ(E_NOT_OK, FieldCheck_Speed(&f, &s)) << r;
        EXPECT_EQ(0xFFFFu, s) << r;
    }
}

/**
 * @test UT-FieldCheck-011
 * @brief Purpose: non-numeric speed and NULL output are rejected.
 * @par Input
 *   field BAD_FORMAT; valid field with NULL output
 * @par Procedure
 *   1. Call FieldCheck_Speed for each.
 * @par Expected
 *   E_NOT_OK both
 * @par Technique
 *   EC bad format, EC NULL output
 * @trace SWR-022, MOD-FieldCheck
 */
TEST(FieldCheck, Ut011_SpeedBadFormatAndNull)
{
    uint16_t s = 7u;
    RawField_t f = rb::BadFormat();
    EXPECT_EQ(E_NOT_OK, FieldCheck_Speed(&f, &s));
    EXPECT_EQ(7u, s);
    f = rb::Present(100);
    EXPECT_EQ(E_NOT_OK, FieldCheck_Speed(&f, nullptr));
}

/**
 * @test UT-FieldCheck-012
 * @brief Purpose: time is floored to ms inside 0..4,294,967.295 s.
 * @par Input
 *   raw us 0, 999, 1000, 4,294,967,295,000
 * @par Procedure
 *   1. Call FieldCheck_Time for each.
 * @par Expected
 *   E_OK; 0, 0, 1, 4,294,967,295 ms
 * @par Technique
 *   Boundary value (min, sub-ms floor, max)
 * @trace SWR-032, DEC-021, MOD-FieldCheck
 */
TEST(FieldCheck, Ut012_TimeConversion)
{
    const int64_t raw[] = {0, 999, 1000, 4294967295000LL};
    const uint32_t expected[] = {0u, 0u, 1u, 4294967295u};
    for (size_t i = 0; i < sizeof(raw) / sizeof(raw[0]); i++) {
        uint32_t t = 12345u;
        RawTime_t f{FIELD_PRESENT, raw[i]};
        EXPECT_EQ(E_OK, FieldCheck_Time(&f, &t)) << raw[i];
        EXPECT_EQ(expected[i], t) << raw[i];
    }
}

/**
 * @test UT-FieldCheck-013
 * @brief Purpose: time above the maximum or negative is invalid.
 * @par Input
 *   raw us 4,294,967,295,001 and -1000 (-0.001 s)
 * @par Procedure
 *   1. Call FieldCheck_Time for each.
 * @par Expected
 *   E_NOT_OK; output unchanged
 * @par Technique
 *   Boundary value (max + 1), EC negative (SWR-032 example -0.001 s)
 * @trace SWR-032, MOD-FieldCheck
 */
TEST(FieldCheck, Ut013_TimeOutOfRange)
{
    uint32_t t = 12345u;
    RawTime_t f{FIELD_PRESENT, 4294967295001LL};
    EXPECT_EQ(E_NOT_OK, FieldCheck_Time(&f, &t));
    f.value_us = -1000;
    EXPECT_EQ(E_NOT_OK, FieldCheck_Time(&f, &t));
    EXPECT_EQ(12345u, t);
}

/**
 * @test UT-FieldCheck-014
 * @brief Purpose: missing time, NULL field and NULL output are rejected.
 * @par Input
 *   MISSING field; NULL field; valid field with NULL output
 * @par Procedure
 *   1. Call FieldCheck_Time for each.
 * @par Expected
 *   E_NOT_OK; output unchanged
 * @par Technique
 *   EC missing (SWR-032 example), EC NULL pointers (MC/DC: each pointer condition)
 * @trace SWR-032, MOD-FieldCheck
 */
TEST(FieldCheck, Ut014_TimeMissingAndNull)
{
    uint32_t t = 12345u;
    RawTime_t f{FIELD_MISSING, 1000};
    EXPECT_EQ(E_NOT_OK, FieldCheck_Time(&f, &t));
    EXPECT_EQ(E_NOT_OK, FieldCheck_Time(nullptr, &t));
    f.status = FIELD_PRESENT;
    EXPECT_EQ(E_NOT_OK, FieldCheck_Time(&f, nullptr));
    EXPECT_EQ(12345u, t);
}
