/**
 * @file test_speed_lock.cpp
 * @brief SWE.4 unit tests for MOD-SpeedLock (Google Test).
 *
 * Test basis: SWD (detailed design) of MOD-SpeedLock.
 * Input classes of SpeedLock_Evaluate(speed_x10, lock_req):
 *   speed_x10: EC1 0..29 (no lock), EC2 30..3000 (lock), EC3 3001..65535 (invalid)
 *   lock_req : EC4 valid pointer, EC5 NULL
 * Boundaries: 0, 29, 30, 31, 3000, 3001, 65535
 * @trace MOD-SpeedLock, SWR-003
 */
#include <gtest/gtest.h>

extern "C" {
#include "speed_lock.h"
}

/**
 * @test UT-SpeedLock-001
 * @brief Purpose: the lowest valid speed does not request locking.
 * @par Input
 *   speed_x10 = 0, lock_req = valid pointer preset to true
 * @par Procedure
 *   1. Preset the output to true so a missing write is detected.
 *   2. Call SpeedLock_Evaluate(0, &lock).
 * @par Expected
 *   returns E_OK; lock == false
 * @par Technique
 *   Boundary value analysis (lower edge of EC1, type minimum)
 * @trace SWR-003
 */
TEST(SpeedLock, Ut001_MinSpeedNoLock)
{
    bool lock = true;
    EXPECT_EQ(E_OK, SpeedLock_Evaluate(0u, &lock));
    EXPECT_FALSE(lock);
}

/**
 * @test UT-SpeedLock-002
 * @brief Purpose: speed just below the threshold does not request locking.
 * @par Input
 *   speed_x10 = 29 (2.9 km/h), lock_req = valid pointer preset to true
 * @par Procedure
 *   1. Call SpeedLock_Evaluate(29, &lock).
 * @par Expected
 *   returns E_OK; lock == false
 * @par Technique
 *   Boundary value analysis (upper edge of EC1)
 * @trace SWR-003
 */
TEST(SpeedLock, Ut002_BelowThresholdNoLock)
{
    bool lock = true;
    EXPECT_EQ(E_OK, SpeedLock_Evaluate(29u, &lock));
    EXPECT_FALSE(lock);
}

/**
 * @test UT-SpeedLock-003
 * @brief Purpose: speeds at, just above and at the top of the valid range request locking.
 * @par Input
 *   speed_x10 = 30, 31, 3000; lock_req = valid pointer preset to false
 * @par Procedure
 *   1. For each speed, call SpeedLock_Evaluate(speed, &lock).
 * @par Expected
 *   returns E_OK; lock == true for every speed
 * @par Technique
 *   Boundary value analysis (lower edge, lower edge + 1, upper edge of EC2)
 * @trace SWR-003, OEM-IF-001
 */
TEST(SpeedLock, Ut003_ThresholdAndAboveLock)
{
    for (uint16_t speed : {uint16_t{30u}, uint16_t{31u}, uint16_t{3000u}}) {
        bool lock = false;
        EXPECT_EQ(E_OK, SpeedLock_Evaluate(speed, &lock)) << "speed_x10=" << speed;
        EXPECT_TRUE(lock) << "speed_x10=" << speed;
    }
}

/**
 * @test UT-SpeedLock-004
 * @brief Purpose: an out-of-range speed is rejected and the output is left unchanged.
 * @par Input
 *   speed_x10 = 3001 and 65535, lock_req = valid pointer preset to false
 * @par Procedure
 *   1. For each speed, call SpeedLock_Evaluate(speed, &lock).
 * @par Expected
 *   returns E_NOT_OK; lock stays false
 * @par Technique
 *   Boundary value analysis (lower edge of EC3, type maximum), equivalence class EC3;
 *   MC/DC: independence pair of (speed_x10 <= SPEED_MAX_X10) with UT-SpeedLock-003
 * @trace SWR-003, OEM-IF-001
 */
TEST(SpeedLock, Ut004_OutOfRangeRejected)
{
    for (uint16_t speed : {uint16_t{3001u}, uint16_t{65535u}}) {
        bool lock = false;
        EXPECT_EQ(E_NOT_OK, SpeedLock_Evaluate(speed, &lock)) << "speed_x10=" << speed;
        EXPECT_FALSE(lock) << "speed_x10=" << speed;
    }
}

/**
 * @test UT-SpeedLock-005
 * @brief Purpose: a NULL output pointer is rejected without a crash.
 * @par Input
 *   speed_x10 = 30, lock_req = NULL
 * @par Procedure
 *   1. Call SpeedLock_Evaluate(30, NULL).
 * @par Expected
 *   returns E_NOT_OK
 * @par Technique
 *   Equivalence class EC5; MC/DC: independence pair of (lock_req != NULL) with UT-SpeedLock-003
 * @trace SWR-003
 */
TEST(SpeedLock, Ut005_NullOutputRejected)
{
    EXPECT_EQ(E_NOT_OK, SpeedLock_Evaluate(30u, nullptr));
}
