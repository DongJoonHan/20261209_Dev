/**
 * @file test_tdd_speed_lock.cpp
 * @brief TDD tests written while implementing MOD-SpeedLock (Google Test).
 *
 * TDD tests live in test/tdd/ and are measured separately (build/tdd/).
 * They record the RED -> GREEN steps; the SWE.4 unit tests in test/unit/
 * are designed separately from the detailed design.
 * @trace MOD-SpeedLock
 */
#include <gtest/gtest.h>

extern "C" {
#include "speed_lock.h"
}

/**
 * @test TDD-SpeedLock-001
 * @brief Purpose: the first behaviour driven by TDD — locking at the threshold.
 * @par Input
 *   speed_x10 = 30, lock_req = valid pointer preset to false
 * @par Procedure
 *   1. Call SpeedLock_Evaluate(30, &lock).
 * @par Expected
 *   returns E_OK; lock == true
 * @par Technique
 *   TDD (RED: failed before SpeedLock_Evaluate existed)
 * @trace SWR-003
 */
TEST(TddSpeedLock, Tdd001_LocksAtThreshold)
{
    bool lock = false;
    EXPECT_EQ(E_OK, SpeedLock_Evaluate(30u, &lock));
    EXPECT_TRUE(lock);
}
