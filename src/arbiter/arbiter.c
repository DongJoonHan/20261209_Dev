/**
 * @file arbiter.c
 * @brief MOD-Arbiter: implements IF-Arbiter.
 *
 * Collects the rule decision of both doors, applies it to the previous
 * outputs, and reports reason code, state and command result.
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-004, SWR-025, SWR-026, SWR-030, SWR-033, SWR-034, MOD-Arbiter
 */
#include "arbiter_if.h"
#include "arbiter_rules.h"

/** @brief Last decided outputs (RELEASE at start, SWR-026). */
static Lock_t s_prev[DOOR_COUNT] = {LOCK_RELEASE, LOCK_RELEASE};

/**
 * @brief Applies a door action to an output (HOLD keeps it).
 * @param[in]     action Door action.
 * @param[in,out] lock   Output to update.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-030, MOD-Arbiter
 */
static Std_ReturnType Arbiter_ApplyAction(DoorAction_t action, Lock_t *lock)
{
    if (action == DOOR_ACT_LOCK) {
        *lock = LOCK_LOCK;
    } else if (action == DOOR_ACT_RELEASE) {
        *lock = LOCK_RELEASE;
    } else {
        /* DOOR_ACT_HOLD: keep the previous output */
    }

    return E_OK;
}

/**
 * @brief Decides the state by SRS 3.3 (first match).
 * @param[in]  input Validated input.
 * @param[out] state State.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-013, SWR-022, SWR-033, MOD-Arbiter
 */
static Std_ReturnType Arbiter_DecideState(const ValidInput_t *input, State_t *state)
{
    if (input->init_window) {
        *state = STATE_INIT;
    } else if (input->sensor_fault.valid && input->sensor_fault.value) {
        *state = STATE_FAULT;
    } else if (input->validity != VALIDITY_VALID) {
        *state = STATE_DEGRADED;
    } else if (!input->ignition_on) {
        *state = STATE_OFF;
    } else {
        /* OVERRIDE is added in SPRINT-02 */
        *state = STATE_NORMAL;
    }

    return E_OK;
}

/**
 * @brief Counts the doors a valid command addresses and those it was applied to.
 * @param[in]  command   Valid command.
 * @param[in]  dd        Decisions of both doors.
 * @param[out] addressed Number of addressed doors.
 * @param[out] applied   Number of addressed doors decided by DRIVER_COMMAND.
 * @return E_OK always.
 * @par Complexity
 *   Time O(D), D = DOOR_COUNT = 2; space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-004, MOD-Arbiter
 */
static Std_ReturnType Arbiter_CountApplied(const ValidCommand_t *command, const DoorDecision_t dd[],
                                           uint8_t *addressed, uint8_t *applied)
{
    uint32_t door;

    *addressed = 0u;
    *applied = 0u;
    for (door = 0u; door < (uint32_t)DOOR_COUNT; door++) {
        if (command->door[door]) {
            (*addressed)++;
            if (dd[door].reason == REASON_DRIVER_COMMAND) {
                (*applied)++;
            }
        }
    }

    return E_OK;
}

/**
 * @brief Decides the command result (SRS 3.5).
 * @param[in]  command Validated command of this cycle.
 * @param[in]  dd      Decisions of both doors.
 * @param[out] cmd_result Command result.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-001, SWR-002, SWR-004, SWR-023, SWR-034, MOD-Arbiter
 */
static Std_ReturnType Arbiter_DecideCmdResult(const ValidCommand_t *command, const DoorDecision_t dd[],
                                              CmdResult_t *cmd_result)
{
    uint8_t addressed = 0u;
    uint8_t applied = 0u;

    if (!command->present) {
        *cmd_result = CMD_RESULT_NONE;
    } else if (!command->valid) {
        *cmd_result = CMD_RESULT_INVALID;
    } else {
        (void)Arbiter_CountApplied(command, dd, &addressed, &applied); /* always E_OK */
        if (applied == 0u) {
            *cmd_result = CMD_RESULT_REJECTED;
        } else if (applied == addressed) {
            *cmd_result = CMD_RESULT_APPLIED;
        } else {
            *cmd_result = CMD_RESULT_PARTIAL;
        }
    }

    return E_OK;
}

/**
 * @brief Resets the previous outputs to RELEASE.
 * @return E_OK always.
 * @par Complexity
 *   Time O(D), D = DOOR_COUNT = 2; space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-026, MOD-Arbiter
 */
Std_ReturnType Arbiter_Init(void)
{
    uint32_t door;

    for (door = 0u; door < (uint32_t)DOOR_COUNT; door++) {
        s_prev[door] = LOCK_RELEASE;
    }

    return E_OK;
}

/**
 * @brief Decides outputs, reason code, state and command result of one cycle.
 * @param[in]  input    Validated input. Must not be NULL.
 * @param[in]  command  Validated command (present = false if none). Must not be NULL.
 * @param[out] decision Result (eval_time_ms left to the caller). Must not be NULL.
 * @return E_OK decided / E_NOT_OK a pointer is NULL (nothing changed).
 * @par Complexity
 *   Time O(D x R), D = 2 doors, R = 5 rules (constants); space O(D).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-025, SWR-030, SWR-033, SWR-034, MOD-Arbiter
 */
Std_ReturnType Arbiter_Evaluate(const ValidInput_t *input, const ValidCommand_t *command,
                                Decision_t *decision)
{
    Std_ReturnType result = E_NOT_OK;

    if ((input != NULL) && (command != NULL) && (decision != NULL)) {
        const RuleContext_t ctx = {input, command};
        DoorDecision_t dd[DOOR_COUNT] = {{DOOR_ACT_HOLD, REASON_NO_CHANGE}, {DOOR_ACT_HOLD, REASON_NO_CHANGE}};
        Reason_t reason = REASON_COUNT;
        uint32_t door;

        for (door = 0u; door < (uint32_t)DOOR_COUNT; door++) {
            /* cannot fail: arguments are valid by construction */
            (void)ArbiterRules_DecideDoor(&ctx, (Door_t)door, &dd[door]);
            (void)Arbiter_ApplyAction(dd[door].action, &s_prev[door]);
            decision->lock[door] = s_prev[door];
            if (dd[door].reason < reason) {
                reason = dd[door].reason; /* enum order = priority order (SWR-025) */
            }
        }
        decision->reason = reason;
        decision->input_validity = input->validity;
        (void)Arbiter_DecideState(input, &decision->state);
        (void)Arbiter_DecideCmdResult(command, dd, &decision->cmd_result);
        result = E_OK;
    }

    return result;
}
