/**
 * @file test_tdd_freshness.cpp
 * @brief TDD tests written while implementing MOD-Freshness.
 * @trace MOD-Freshness
 */
#include <gtest/gtest.h>
extern "C" {
#include "freshness.h"
}

/** @test TDD-Freshness-001 @brief Before any valid snapshot: NONE, init window up to 200 ms. @trace SWR-026, SWR-033 */
TEST(TddFreshness, Tdd001_NoneAndInitWindow)
{
    InputValidity_t v = VALIDITY_VALID;
    bool w = false;
    ASSERT_EQ(E_OK, Freshness_Init(1000u));
    EXPECT_EQ(E_OK, Freshness_Classify(1200u, false, &v, &w));
    EXPECT_EQ(VALIDITY_NONE, v);
    EXPECT_TRUE(w);
    EXPECT_EQ(E_OK, Freshness_Classify(1201u, false, &v, &w));
    EXPECT_FALSE(w);
}

/** @test TDD-Freshness-002 @brief Stale only after more than 200 ms. @trace SWR-013 */
TEST(TddFreshness, Tdd002_Stale)
{
    InputValidity_t v = VALIDITY_NONE;
    bool w = true;
    ASSERT_EQ(E_OK, Freshness_Init(0u));
    ASSERT_EQ(E_OK, Freshness_Accept(100u));
    EXPECT_EQ(E_OK, Freshness_Classify(300u, false, &v, &w));
    EXPECT_EQ(VALIDITY_VALID, v);
    EXPECT_EQ(E_OK, Freshness_Classify(301u, false, &v, &w));
    EXPECT_EQ(VALIDITY_STALE, v);
    EXPECT_EQ(E_OK, Freshness_Classify(300u, true, &v, &w));
    EXPECT_EQ(VALIDITY_INVALID, v);
}

/** @test TDD-Freshness-003 @brief Time older than last valid or later than now is not acceptable. @trace SWR-032 */
TEST(TddFreshness, Tdd003_TimeAcceptable)
{
    bool ok = false;
    ASSERT_EQ(E_OK, Freshness_Init(0u));
    ASSERT_EQ(E_OK, Freshness_Accept(1000u));
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(1000u, 2000u, &ok));
    EXPECT_TRUE(ok);
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(999u, 2000u, &ok));
    EXPECT_FALSE(ok);
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(2001u, 2000u, &ok));
    EXPECT_FALSE(ok);
}
