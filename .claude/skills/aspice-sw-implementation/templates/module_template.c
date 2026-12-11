/**
 * @file speed_lock.c
 * @brief MOD-SpeedLock implementation.
 *
 * Template module source. It shows the rules from CLAUDE.md:
 * a return value for every function, a single return at the end,
 * named constants instead of magic numbers, and the Doxygen function
 * header with complexity, author model, date and user review status.
 * @trace SWR-003, MOD-SpeedLock
 */
#include "speed_lock.h"

/** @brief Highest valid speed in 0.1 km/h (300.0 km/h, OEM-IF-001). */
#define SPEED_MAX_X10  ((uint16_t)3000u)

/**
 * @brief Decide whether the vehicle speed requires automatic locking.
 *
 * The result is written only when both arguments are valid, so a
 * caller that ignores E_NOT_OK still keeps its previous decision.
 *
 * @param[in]  speed_x10 Validated vehicle speed in 0.1 km/h, range 0..3000.
 * @param[out] lock_req  Set to true when locking is required. Must not be NULL.
 * @return E_OK when *lock_req was written; E_NOT_OK otherwise.
 * @par Complexity
 *   Time O(1), space O(1): two comparisons, no loop.
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-003
 */
Std_ReturnType SpeedLock_Evaluate(uint16_t speed_x10, bool *lock_req)
{
    Std_ReturnType result = E_NOT_OK;   /* pessimistic default */

    if ((lock_req != NULL) && (speed_x10 <= SPEED_MAX_X10)) {
        /* SWR-003: lock from the first cycle at or above 3.0 km/h */
        *lock_req = (speed_x10 >= SPEED_LOCK_THRESHOLD_X10);
        result = E_OK;
    }

    return result;                      /* single exit (CR-02) */
}
