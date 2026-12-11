/**
 * @file arbiter_if.h
 * @brief IF-Arbiter: decides the door outputs by priority (COMP-Arbiter, ASIL B).
 *
 * Applies the priority table (SRS-ECL 4.1) to the validated input and the
 * validated command, keeps the previous outputs, the crash latch and the
 * approach-risk override window, and reports state, reason code and command
 * result. It does not read clocks: all times come from ValidInput_t.
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-001~009, SWR-017, SWR-018, SWR-020, SWR-021, SWR-025~027, SWR-030, SWR-031, SWR-033, SWR-034
 */
#ifndef ARBITER_IF_H
#define ARBITER_IF_H

#include "ChildLock_Types.h"
#include "input_validator_if.h"

/** @brief Auto-lock threshold: 3.0 km/h in 0.1 km/h (SWR-003). */
#define ARBITER_AUTO_LOCK_SPEED_X10 (30u)

/** @brief Override window after the first suppressed release (ms, inclusive) (SWR-006). */
#define ARBITER_OVERRIDE_WINDOW_MS (10000u)

/**
 * @brief Resets the arbiter to the start state.
 * @return E_OK always.
 * @post Both previous outputs RELEASE, crash latch cleared, override windows cleared (SWR-026).
 * @par Timing O(1).
 * @trace SWR-026, SWR-031
 */
Std_ReturnType Arbiter_Init(void);

/**
 * @brief Decides outputs, state, reason code and command result of one cycle.
 * @param[in]  input    Validated vehicle input of this cycle. Must not be NULL.
 * @param[in]  command  Validated driver command of this cycle. Must not be NULL
 *                      (present = false when there is no command).
 * @param[out] decision Result. eval_time_ms is left for the caller. Must not be NULL.
 * @return E_OK decided / E_NOT_OK a pointer is NULL (nothing changed).
 * @pre Arbiter_Init() was called.
 * @post The decided outputs become the previous outputs of the next cycle.
 * @par Timing O(1), once per 20 ms cycle.
 * @trace SWR-025, SWR-030, SWR-033
 */
Std_ReturnType Arbiter_Evaluate(const ValidInput_t *input, const ValidCommand_t *command,
                                Decision_t *decision);

#endif /* ARBITER_IF_H */
