/**
 * @file speed_lock.h
 * @brief MOD-SpeedLock interface: decides automatic locking from vehicle speed.
 *
 * Template module header. Replace names, keep the comment structure.
 * @trace SWR-003, MOD-SpeedLock
 */
#ifndef SPEED_LOCK_H
#define SPEED_LOCK_H

#include "Std_Types.h"

/**
 * @brief Speed at or above which both rear doors are locked, in 0.1 km/h.
 * @trace SWR-003 (3.0 km/h)
 */
#define SPEED_LOCK_THRESHOLD_X10  ((uint16_t)30u)

/**
 * @brief Decide whether the vehicle speed requires automatic locking.
 * @param[in]  speed_x10 Validated vehicle speed in 0.1 km/h, range 0..3000.
 * @param[out] lock_req  Set to true when locking is required. Must not be NULL.
 * @return E_OK when *lock_req was written; E_NOT_OK when lock_req is NULL
 *         or speed_x10 is out of range (*lock_req unchanged).
 * @trace SWR-003
 */
Std_ReturnType SpeedLock_Evaluate(uint16_t speed_x10, bool *lock_req);

#endif /* SPEED_LOCK_H */
