/**
 * @file test_speed_lock.c
 * @brief Unit tests for MOD-SpeedLock (Unity).
 *
 * Template test file: tests the module in aspice-sw-implementation/templates.
 * Input classes of SpeedLock_Evaluate(speed_x10, lock_req):
 *   speed_x10: EC1 0..29 (below threshold), EC2 30..3000 (lock), EC3 3001..65535 (invalid)
 *   lock_req : EC4 valid pointer, EC5 NULL
 * Boundaries: 0, 29, 30, 3000, 3001.
 * @trace MOD-SpeedLock, SWR-003
 */
#include "unity.h"
#include "speed_lock.h"

/** @brief Unity per-test setup (no shared state in this module). */
void setUp(void) {}

/** @brief Unity per-test teardown. */
void tearDown(void) {}

/**
 * @test UT-SpeedLock-001
 * @brief Purpose: speed just below the threshold does not request locking.
 * @par Input
 *   speed_x10 = 29 (2.9 km/h), lock_req = valid pointer preset to true
 * @par Procedure
 *   1. Preset the output to true so that a missing write is detected.
 *   2. Call SpeedLock_Evaluate(29, &lock).
 * @par Expected
 *   returns E_OK; lock == false
 * @par Technique
 *   Boundary value analysis (upper edge of EC1)
 * @trace SWR-003
 */
void test_UT_SpeedLock_001_below_threshold_no_lock(void)
{
    bool lock = true;
    TEST_ASSERT_EQUAL_UINT8(E_OK, SpeedLock_Evaluate(29u, &lock));
    TEST_ASSERT_FALSE(lock);
}

/**
 * @test UT-SpeedLock-002
 * @brief Purpose: speed exactly at the threshold requests locking.
 * @par Input
 *   speed_x10 = 30 (3.0 km/h), lock_req = valid pointer preset to false
 * @par Procedure
 *   1. Call SpeedLock_Evaluate(30, &lock).
 * @par Expected
 *   returns E_OK; lock == true
 * @par Technique
 *   Boundary value analysis (lower edge of EC2)
 * @trace SWR-003
 */
void test_UT_SpeedLock_002_at_threshold_lock(void)
{
    bool lock = false;
    TEST_ASSERT_EQUAL_UINT8(E_OK, SpeedLock_Evaluate(30u, &lock));
    TEST_ASSERT_TRUE(lock);
}

/**
 * @test UT-SpeedLock-003
 * @brief Purpose: the highest valid speed is accepted and requests locking.
 * @par Input
 *   speed_x10 = 3000 (300.0 km/h), lock_req = valid pointer preset to false
 * @par Procedure
 *   1. Call SpeedLock_Evaluate(3000, &lock).
 * @par Expected
 *   returns E_OK; lock == true
 * @par Technique
 *   Boundary value analysis (upper edge of EC2)
 * @trace SWR-003, OEM-IF-001
 */
void test_UT_SpeedLock_003_max_valid_speed_lock(void)
{
    bool lock = false;
    TEST_ASSERT_EQUAL_UINT8(E_OK, SpeedLock_Evaluate(3000u, &lock));
    TEST_ASSERT_TRUE(lock);
}

/**
 * @test UT-SpeedLock-004
 * @brief Purpose: an out-of-range speed is rejected and the output is left unchanged.
 * @par Input
 *   speed_x10 = 3001, lock_req = valid pointer preset to false
 * @par Procedure
 *   1. Call SpeedLock_Evaluate(3001, &lock).
 * @par Expected
 *   returns E_NOT_OK; lock still false
 * @par Technique
 *   Boundary value analysis (lower edge of EC3), equivalence class EC3;
 *   MC/DC: independence pair of condition (speed_x10 <= SPEED_MAX_X10) with UT-SpeedLock-003
 * @trace SWR-003, OEM-IF-001
 */
void test_UT_SpeedLock_004_out_of_range_rejected(void)
{
    bool lock = false;
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, SpeedLock_Evaluate(3001u, &lock));
    TEST_ASSERT_FALSE(lock);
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
 *   Equivalence class EC5 (invalid pointer);
 *   MC/DC: independence pair of condition (lock_req != NULL) with UT-SpeedLock-002
 * @trace SWR-003
 */
void test_UT_SpeedLock_005_null_output_rejected(void)
{
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, SpeedLock_Evaluate(30u, NULL));
}

/** @brief Test runner. @return number of failed tests (0 = all passed). */
int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_UT_SpeedLock_001_below_threshold_no_lock);
    RUN_TEST(test_UT_SpeedLock_002_at_threshold_lock);
    RUN_TEST(test_UT_SpeedLock_003_max_valid_speed_lock);
    RUN_TEST(test_UT_SpeedLock_004_out_of_range_rejected);
    RUN_TEST(test_UT_SpeedLock_005_null_output_rejected);
    return UNITY_END();
}
