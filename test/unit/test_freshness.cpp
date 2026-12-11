/**
 * @file test_freshness.cpp
 * @brief SWE.4 unit tests of MOD-Freshness (test basis: SWD-InputValidator 3, UTS-Freshness).
 * @trace MOD-Freshness
 */
#include <gtest/gtest.h>
extern "C" {
#include "freshness.h"
}

namespace {
/** @brief Fixture: run started at 1000 ms with no valid snapshot. */
class Freshness : public ::testing::Test {
protected:
    void SetUp() override { ASSERT_EQ(E_OK, Freshness_Init(1000u)); }
    InputValidity_t v = VALIDITY_VALID;
    bool w = false;
};
} // namespace

/**
 * @test UT-Freshness-001
 * @brief Purpose: before any valid snapshot validity is NONE and the start window lasts 200 ms.
 * @par Input
 *   start 1000; now 1000, 1200, 1201; snapshot_invalid FALSE
 * @par Procedure
 *   1. Call Freshness_Classify at each now.
 * @par Expected
 *   NONE each time; init_window TRUE at 1000 and 1200, FALSE at 1201
 * @par Technique
 *   Boundary value (window limit 200 ms and + 1), state "no valid snapshot"
 * @trace SWR-026, SWR-033, MOD-Freshness
 */
TEST_F(Freshness, Ut001_StartWindow)
{
    EXPECT_EQ(E_OK, Freshness_Classify(1000u, false, &v, &w));
    EXPECT_EQ(VALIDITY_NONE, v);
    EXPECT_TRUE(w);
    EXPECT_EQ(E_OK, Freshness_Classify(1200u, false, &v, &w));
    EXPECT_TRUE(w);
    EXPECT_EQ(E_OK, Freshness_Classify(1201u, false, &v, &w));
    EXPECT_EQ(VALIDITY_NONE, v);
    EXPECT_FALSE(w);
}

/**
 * @test UT-Freshness-002
 * @brief Purpose: an invalid snapshot before any valid one still gives NONE (NONE has precedence).
 * @par Input
 *   no snapshot accepted; now 1100; snapshot_invalid TRUE
 * @par Procedure
 *   1. Call Freshness_Classify.
 * @par Expected
 *   NONE, init_window TRUE
 * @par Technique
 *   Decision table SRS 3.6 (NONE before INVALID)
 * @trace SWR-022, MOD-Freshness
 */
TEST_F(Freshness, Ut002_NoneBeforeInvalid)
{
    EXPECT_EQ(E_OK, Freshness_Classify(1100u, true, &v, &w));
    EXPECT_EQ(VALIDITY_NONE, v);
    EXPECT_TRUE(w);
}

/**
 * @test UT-Freshness-003
 * @brief Purpose: input is VALID up to 200 ms after the last valid snapshot and STALE after.
 * @par Input
 *   accepted 1100; now 1300 and 1301
 * @par Procedure
 *   1. Accept 1100. 2. Classify at 1300, then 1301.
 * @par Expected
 *   1300 VALID, 1301 STALE; init_window FALSE both
 * @par Technique
 *   Boundary value (stale limit, limit + 1)
 * @trace SWR-013, MOD-Freshness
 */
TEST_F(Freshness, Ut003_StaleBoundary)
{
    ASSERT_EQ(E_OK, Freshness_Accept(1100u));
    EXPECT_EQ(E_OK, Freshness_Classify(1300u, false, &v, &w));
    EXPECT_EQ(VALIDITY_VALID, v);
    EXPECT_FALSE(w);
    EXPECT_EQ(E_OK, Freshness_Classify(1301u, false, &v, &w));
    EXPECT_EQ(VALIDITY_STALE, v);
}

/**
 * @test UT-Freshness-004
 * @brief Purpose: an invalid snapshot gives INVALID while fresh, and STALE has precedence over INVALID.
 * @par Input
 *   accepted 1100; snapshot_invalid TRUE at now 1150 and 1400
 * @par Procedure
 *   1. Accept 1100. 2. Classify at 1150 and 1400 with snapshot_invalid TRUE.
 * @par Expected
 *   1150 INVALID, 1400 STALE
 * @par Technique
 *   Decision table SRS 3.6 (rules STALE and INVALID)
 * @trace SWR-013, SWR-022, MOD-Freshness
 */
TEST_F(Freshness, Ut004_InvalidAndStalePrecedence)
{
    ASSERT_EQ(E_OK, Freshness_Accept(1100u));
    EXPECT_EQ(E_OK, Freshness_Classify(1150u, true, &v, &w));
    EXPECT_EQ(VALIDITY_INVALID, v);
    EXPECT_EQ(E_OK, Freshness_Classify(1400u, true, &v, &w));
    EXPECT_EQ(VALIDITY_STALE, v);
}

/**
 * @test UT-Freshness-005
 * @brief Purpose: after a valid snapshot the start window is closed even within 200 ms of start.
 * @par Input
 *   accepted 1050; now 1100
 * @par Procedure
 *   1. Accept 1050. 2. Classify at 1100.
 * @par Expected
 *   VALID, init_window FALSE
 * @par Technique
 *   MC/DC: init_window condition "no valid snapshot" independent pair with UT-Freshness-001
 * @trace SWR-033, MOD-Freshness
 */
TEST_F(Freshness, Ut005_WindowClosedByValidSnapshot)
{
    ASSERT_EQ(E_OK, Freshness_Accept(1050u));
    EXPECT_EQ(E_OK, Freshness_Classify(1100u, false, &v, &w));
    EXPECT_EQ(VALIDITY_VALID, v);
    EXPECT_FALSE(w);
}

/**
 * @test UT-Freshness-006
 * @brief Purpose: NULL outputs are rejected and the other output is not written.
 * @par Input
 *   (validity NULL) and (init_window NULL)
 * @par Procedure
 *   1. Call Freshness_Classify with each NULL.
 * @par Expected
 *   E_NOT_OK; non-NULL output unchanged
 * @par Technique
 *   EC NULL pointer (each pointer separately)
 * @trace SWR-013, MOD-Freshness
 */
TEST_F(Freshness, Ut006_ClassifyNullOutputs)
{
    v = VALIDITY_STALE;
    w = true;
    EXPECT_EQ(E_NOT_OK, Freshness_Classify(1100u, false, nullptr, &w));
    EXPECT_TRUE(w);
    EXPECT_EQ(E_NOT_OK, Freshness_Classify(1100u, false, &v, nullptr));
    EXPECT_EQ(VALIDITY_STALE, v);
}

/**
 * @test UT-Freshness-007
 * @brief Purpose: before any valid snapshot a time is acceptable unless it is later than now.
 * @par Input
 *   no snapshot accepted; (time 500, now 1100) and (time 1101, now 1100)
 * @par Procedure
 *   1. Call Freshness_IsTimeAcceptable for each.
 * @par Expected
 *   TRUE, FALSE
 * @par Technique
 *   Boundary value (now + 1); MC/DC "time <= now" pair
 * @trace SWR-032, MOD-Freshness
 */
TEST_F(Freshness, Ut007_TimeBeforeFirstSnapshot)
{
    bool ok = false;
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(500u, 1100u, &ok));
    EXPECT_TRUE(ok);
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(1101u, 1100u, &ok));
    EXPECT_FALSE(ok);
}

/**
 * @test UT-Freshness-008
 * @brief Purpose: after a valid snapshot at 1000 ms, an earlier time is refused, the same time and now are accepted.
 * @par Input
 *   accepted 1000; now 2000; times 999, 1000, 2000, 2001
 * @par Procedure
 *   1. Accept 1000. 2. Call Freshness_IsTimeAcceptable for each time.
 * @par Expected
 *   999 FALSE, 1000 TRUE, 2000 TRUE, 2001 FALSE (SWR-032 examples)
 * @par Technique
 *   Boundary value (last valid - 1, last valid, now, now + 1); MC/DC "time >= last" pair
 * @trace SWR-032, MOD-Freshness
 */
TEST_F(Freshness, Ut008_TimeOrder)
{
    bool ok = true;
    ASSERT_EQ(E_OK, Freshness_Accept(1000u));
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(999u, 2000u, &ok));
    EXPECT_FALSE(ok);
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(1000u, 2000u, &ok));
    EXPECT_TRUE(ok);
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(2000u, 2000u, &ok));
    EXPECT_TRUE(ok);
    EXPECT_EQ(E_OK, Freshness_IsTimeAcceptable(2001u, 2000u, &ok));
    EXPECT_FALSE(ok);
}

/**
 * @test UT-Freshness-009
 * @brief Purpose: NULL output of the time check is rejected.
 * @par Input
 *   acceptable NULL
 * @par Procedure
 *   1. Call Freshness_IsTimeAcceptable(1000, 2000, NULL).
 * @par Expected
 *   E_NOT_OK
 * @par Technique
 *   EC NULL pointer
 * @trace SWR-032, MOD-Freshness
 */
TEST_F(Freshness, Ut009_TimeNullOutput)
{
    EXPECT_EQ(E_NOT_OK, Freshness_IsTimeAcceptable(1000u, 2000u, nullptr));
}

/**
 * @test UT-Freshness-010
 * @brief Purpose: Init forgets an accepted snapshot (restart gives NONE and a new window).
 * @par Input
 *   accepted 1100; Init(5000); now 5100
 * @par Procedure
 *   1. Accept 1100. 2. Init(5000). 3. Classify at 5100.
 * @par Expected
 *   NONE, init_window TRUE
 * @par Technique
 *   State transition (valid -> restart)
 * @trace SWR-026, MOD-Freshness
 */
TEST_F(Freshness, Ut010_InitForgets)
{
    ASSERT_EQ(E_OK, Freshness_Accept(1100u));
    EXPECT_EQ(E_OK, Freshness_Init(5000u));
    EXPECT_EQ(E_OK, Freshness_Classify(5100u, false, &v, &w));
    EXPECT_EQ(VALIDITY_NONE, v);
    EXPECT_TRUE(w);
}
