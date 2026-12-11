/**
 * @file freshness.h
 * @brief MOD-Freshness: tracks the last valid snapshot time and classifies input validity
 *        (internal to COMP-InputValidator).
 *
 * State: start time, whether a valid snapshot was ever accepted, and the time
 * of the last valid snapshot. All times are ms on the fixed clock (DEC-017).
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-013, SWR-024, SWR-026, SWR-032, SWR-033, MOD-Freshness
 */
#ifndef FRESHNESS_H
#define FRESHNESS_H

#include "ChildLock_Types.h"

/** @brief Length of the start window and the stale limit (ms, inclusive) (SWR-013, SRS 3.3). */
#define FRESHNESS_LIMIT_MS (200u)

/**
 * @brief Forgets every accepted snapshot and records the start time.
 * @param[in] now_ms Start time (ms).
 * @return E_OK always.
 * @trace SWR-026
 */
Std_ReturnType Freshness_Init(uint32_t now_ms);

/**
 * @brief Tells whether a snapshot time is acceptable (not before the last valid time, not after now).
 * @param[in]  time_ms    Snapshot time (ms).
 * @param[in]  now_ms     Evaluation time (ms).
 * @param[out] acceptable TRUE if acceptable. Must not be NULL.
 * @return E_OK / E_NOT_OK acceptable is NULL.
 * @trace SWR-032
 */
Std_ReturnType Freshness_IsTimeAcceptable(uint32_t time_ms, uint32_t now_ms, bool *acceptable);

/**
 * @brief Records time_ms as the time of the last valid snapshot.
 * @param[in] time_ms Snapshot time already checked by Freshness_IsTimeAcceptable().
 * @return E_OK always.
 * @trace SWR-013, SWR-024
 */
Std_ReturnType Freshness_Accept(uint32_t time_ms);

/**
 * @brief Classifies input validity for this cycle (SRS 3.6) and the start window (SRS 3.3).
 * @param[in]  now_ms           Evaluation time (ms), not earlier than the start time.
 * @param[in]  snapshot_invalid TRUE if this cycle's snapshot had an invalid field or time.
 * @param[out] validity         NONE, STALE, INVALID or VALID (first match in this order). Must not be NULL.
 * @param[out] init_window      TRUE if no valid snapshot yet and now - start <= 200 ms. Must not be NULL.
 * @return E_OK / E_NOT_OK an output is NULL (outputs unchanged).
 * @trace SWR-013, SWR-022, SWR-026, SWR-033
 */
Std_ReturnType Freshness_Classify(uint32_t now_ms, bool snapshot_invalid,
                                  InputValidity_t *validity, bool *init_window);

#endif /* FRESHNESS_H */
