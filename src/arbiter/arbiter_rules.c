/**
 * @file arbiter_rules.c
 * @brief MOD-ArbiterRules: priority rule table for one door (SRS 4.1).
 *
 * Rules are listed in priority order; the first rule that applies decides
 * the door. SPRINT-01 rules: 4 input unusable, 7 ignition off, 10 auto-lock
 * speed, 11 driver command, 12 no change.
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-001~003, SWR-013, SWR-020, SWR-022, SWR-025, SWR-030, MOD-ArbiterRules
 */
#include "arbiter_rules.h"
#include "arbiter_if.h"

/** @brief Rule function: sets *applies and, if it applies, *out. Returns E_OK. */
typedef Std_ReturnType (*Rule_t)(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out, bool *applies);

/**
 * @brief Priority 4: input not usable (start window, stale, invalid, none) -> hold.
 * @param[in]  ctx     Rule inputs.
 * @param[in]  door    Door (unused: applies to both doors).
 * @param[out] out     Decision if the rule applies.
 * @param[out] applies TRUE if validity is not VALID.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-013, SWR-022, SWR-026, D-ARB-01, MOD-ArbiterRules
 */
static Std_ReturnType Rule_InputUnusable(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out,
                                         bool *applies)
{
    (void)door;
    *applies = (ctx->input->validity != VALIDITY_VALID);
    out->action = DOOR_ACT_HOLD;
    if (ctx->input->init_window) {
        out->reason = REASON_INIT;
    } else if (ctx->input->validity == VALIDITY_INVALID) {
        out->reason = REASON_INPUT_INVALID;
    } else {
        /* STALE, or no valid snapshot after the start window (D-ARB-01) */
        out->reason = REASON_INPUT_STALE;
    }

    return E_OK;
}

/**
 * @brief Priority 7: ignition off -> release.
 * @param[in]  ctx     Rule inputs.
 * @param[in]  door    Door (unused: applies to both doors).
 * @param[out] out     Decision if the rule applies.
 * @param[out] applies TRUE if ignition_on is FALSE.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-020, MOD-ArbiterRules
 */
static Std_ReturnType Rule_IgnitionOff(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out,
                                       bool *applies)
{
    (void)door;
    *applies = !ctx->input->ignition_on;
    out->action = DOOR_ACT_RELEASE;
    out->reason = REASON_IGNITION_OFF;

    return E_OK;
}

/**
 * @brief Priority 10: speed at or above 3.0 km/h -> lock.
 * @param[in]  ctx     Rule inputs.
 * @param[in]  door    Door (unused: applies to both doors).
 * @param[out] out     Decision if the rule applies.
 * @param[out] applies TRUE if speed_x10 >= 30.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-003, MOD-ArbiterRules
 */
static Std_ReturnType Rule_AutoLockSpeed(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out,
                                         bool *applies)
{
    (void)door;
    *applies = (ctx->input->speed_x10 >= ARBITER_AUTO_LOCK_SPEED_X10);
    out->action = DOOR_ACT_LOCK;
    out->reason = REASON_AUTO_LOCK_SPEED;

    return E_OK;
}

/**
 * @brief Priority 11: valid driver command addressing this door -> commanded output.
 * @param[in]  ctx     Rule inputs.
 * @param[in]  door    Door to decide.
 * @param[out] out     Decision if the rule applies.
 * @param[out] applies TRUE if a valid command addresses the door.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-001, SWR-002, MOD-ArbiterRules
 */
static Std_ReturnType Rule_DriverCommand(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out,
                                         bool *applies)
{
    const ValidCommand_t *cmd = ctx->command;

    *applies = cmd->present && cmd->valid && cmd->door[door];
    out->action = (cmd->action == ACTION_LOCK) ? DOOR_ACT_LOCK : DOOR_ACT_RELEASE;
    out->reason = REASON_DRIVER_COMMAND;

    return E_OK;
}

/**
 * @brief Priority 12: no condition -> hold (always applies).
 * @param[in]  ctx     Rule inputs (unused).
 * @param[in]  door    Door (unused).
 * @param[out] out     Decision.
 * @param[out] applies Always TRUE.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-030, MOD-ArbiterRules
 */
static Std_ReturnType Rule_NoChange(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out,
                                    bool *applies)
{
    (void)ctx;
    (void)door;
    *applies = true;
    out->action = DOOR_ACT_HOLD;
    out->reason = REASON_NO_CHANGE;

    return E_OK;
}

/** @brief Rule table in priority order (SRS 4.1). The last rule always applies. */
static const Rule_t s_rules[] = {
    Rule_InputUnusable, /* 4 */
    Rule_IgnitionOff,   /* 7 */
    Rule_AutoLockSpeed, /* 10 */
    Rule_DriverCommand, /* 11 */
    Rule_NoChange,      /* 12 */
};

/** @brief Number of rules in s_rules. */
#define RULE_COUNT (sizeof(s_rules) / sizeof(s_rules[0]))

/**
 * @brief Decides one door by the highest-priority applicable rule.
 * @param[in]  ctx  Rule inputs; ctx, ctx->input and ctx->command must not be NULL.
 * @param[in]  door DOOR_LEFT or DOOR_RIGHT.
 * @param[out] out  Decision. Must not be NULL.
 * @return E_OK decided / E_NOT_OK NULL argument or door out of range (out unchanged).
 * @par Complexity
 *   Time O(R), R = RULE_COUNT (constant 5); space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-025, SWR-030, MOD-ArbiterRules
 */
Std_ReturnType ArbiterRules_DecideDoor(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out)
{
    Std_ReturnType result = E_NOT_OK;
    DoorDecision_t cand = {DOOR_ACT_HOLD, REASON_NO_CHANGE};
    bool applies = false;

    if ((ctx != NULL) && (ctx->input != NULL) && (ctx->command != NULL) && (out != NULL) &&
        ((uint32_t)door < (uint32_t)DOOR_COUNT)) {
        uint32_t i;

        for (i = 0u; (i < RULE_COUNT) && (!applies); i++) {
            (void)s_rules[i](ctx, door, &cand, &applies); /* rules always return E_OK */
        }
        *out = cand;
        result = E_OK;
    }

    return result;
}
