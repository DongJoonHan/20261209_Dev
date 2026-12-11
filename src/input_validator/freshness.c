/**
 * @file freshness.c
 * @brief MOD-Freshness: last valid snapshot time and input validity classification.
 *
 * Keeps the start time, whether a valid snapshot was ever accepted and the
 * time of the last valid snapshot (fixed clock, ms, DEC-017).
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-013, SWR-024, SWR-026, SWR-032, SWR-033, MOD-Freshness
 */
#include "freshness.h"

/** @brief Start time of the run (ms). */
static uint32_t s_start_ms = 0u;
/** @brief TRUE once a valid snapshot has been accepted. */
static bool s_has_valid = false;
/** @brief Time of the last valid snapshot (ms), meaningful if s_has_valid. */
static uint32_t s_last_valid_ms = 0u;

/**
 * @brief Forgets every accepted snapshot and records the start time.
 * @param[in] now_ms Start time (ms).
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-026, MOD-Freshness
 */
Std_ReturnType Freshness_Init(uint32_t now_ms)
{
    s_start_ms = now_ms;
    s_has_valid = false;
    s_last_valid_ms = 0u;

    return E_OK;
}

/**
 * @brief Tells whether a snapshot time is not before the last valid time and not after now.
 * @param[in]  time_ms    Snapshot time (ms).
 * @param[in]  now_ms     Evaluation time (ms).
 * @param[out] acceptable TRUE if acceptable. Must not be NULL.
 * @return E_OK / E_NOT_OK acceptable is NULL.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-032, MOD-Freshness
 */
Std_ReturnType Freshness_IsTimeAcceptable(uint32_t time_ms, uint32_t now_ms, bool *acceptable)
{
    Std_ReturnType result = E_NOT_OK;

    if (acceptable != NULL) {
        *acceptable = (time_ms <= now_ms) && ((!s_has_valid) || (time_ms >= s_last_valid_ms));
        result = E_OK;
    }

    return result;
}

/**
 * @brief Records time_ms as the time of the last valid snapshot.
 * @param[in] time_ms Snapshot time already found acceptable.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-013, SWR-024, MOD-Freshness
 */
Std_ReturnType Freshness_Accept(uint32_t time_ms)
{
    s_has_valid = true;
    s_last_valid_ms = time_ms;

    return E_OK;
}

/**
 * @brief Classifies input validity (SRS 3.6, first match: NONE, STALE, INVALID, VALID)
 *        and the start window (SRS 3.3 INIT).
 * @param[in]  now_ms           Evaluation time (ms), not earlier than start or last valid time.
 * @param[in]  snapshot_invalid TRUE if this cycle's snapshot had an invalid field or time.
 * @param[out] validity         Input validity. Must not be NULL.
 * @param[out] init_window      TRUE if no valid snapshot yet and now - start <= 200 ms. Must not be NULL.
 * @return E_OK / E_NOT_OK an output is NULL (outputs unchanged).
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-013, SWR-022, SWR-026, SWR-033, MOD-Freshness
 */
Std_ReturnType Freshness_Classify(uint32_t now_ms, bool snapshot_invalid,
                                  InputValidity_t *validity, bool *init_window)
{
    Std_ReturnType result = E_NOT_OK;

    if ((validity != NULL) && (init_window != NULL)) {
        if (!s_has_valid) {
            *validity = VALIDITY_NONE;
        } else if ((now_ms - s_last_valid_ms) > FRESHNESS_LIMIT_MS) {
            *validity = VALIDITY_STALE;
        } else if (snapshot_invalid) {
            *validity = VALIDITY_INVALID;
        } else {
            *validity = VALIDITY_VALID;
        }
        *init_window = (!s_has_valid) && ((now_ms - s_start_ms) <= FRESHNESS_LIMIT_MS);
        result = E_OK;
    }

    return result;
}
