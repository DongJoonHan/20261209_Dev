/**
 * @file childlock.c
 * @brief MOD-ChildLock: implements IF-ChildLock (SPRINT-01: Init and Step).
 *
 * One ChildLock_Step() call is one evaluation cycle: validate the input,
 * decide by priority, stamp the evaluation time. Time comes only from the
 * caller (deterministic, SWR-016).
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-016, SWR-025, SWR-026, SWR-034, MOD-ChildLock
 */
#include "childlock_if.h"
#include "input_validator_if.h"
#include "arbiter_if.h"

/**
 * @brief Starts the SW: input validator and arbiter to their start state.
 * @param[in] now_ms Start time (ms).
 * @return E_OK started / E_NOT_OK a component failed to start.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-026, MOD-ChildLock
 */
Std_ReturnType ChildLock_Init(uint32_t now_ms)
{
    Std_ReturnType result = E_NOT_OK;
    const Std_ReturnType iv = InputValidator_Init(now_ms);
    const Std_ReturnType ar = Arbiter_Init();

    if ((iv == E_OK) && (ar == E_OK)) {
        result = E_OK;
    }

    return result;
}

/**
 * @brief Runs one evaluation cycle.
 * @param[in]  now_ms   Evaluation time (ms), not earlier than the previous call.
 * @param[in]  snapshot Raw snapshot, or NULL if none arrived.
 * @param[in]  command  Raw driver command, or NULL if none.
 * @param[out] decision Decision of this cycle. Must not be NULL.
 * @return E_OK decided / E_NOT_OK decision is NULL or a component failed.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-016, SWR-025, SWR-034, MOD-ChildLock
 */
Std_ReturnType ChildLock_Step(uint32_t now_ms, const RawSnapshot_t *snapshot,
                              const RawCommand_t *command, Decision_t *decision)
{
    Std_ReturnType result = E_NOT_OK;
    ValidInput_t input = {0};
    ValidCommand_t cmd = {0};

    if ((decision != NULL) &&
        (InputValidator_CheckSnapshot(now_ms, snapshot, &input) == E_OK) &&
        (InputValidator_CheckCommand(command, &cmd) == E_OK) &&
        (Arbiter_Evaluate(&input, &cmd, decision) == E_OK)) {
        decision->eval_time_ms = now_ms;
        result = E_OK;
    }

    return result;
}
