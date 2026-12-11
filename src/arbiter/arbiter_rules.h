/**
 * @file arbiter_rules.h
 * @brief MOD-ArbiterRules: priority rule table deciding one door (internal to COMP-Arbiter).
 *
 * Stateless. Rules are checked in priority order (SRS 4.1); the first rule
 * that applies decides the door. Adding a priority condition means adding a
 * rule function to the table, not changing the callers (open-closed).
 * Sprint 1 table: priority 4 (input unusable), 7 (ignition off),
 * 10 (auto-lock speed), 11 (driver command), 12 (no change).
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-001~004, SWR-013, SWR-020, SWR-022, SWR-025, SWR-030, MOD-ArbiterRules
 */
#ifndef ARBITER_RULES_H
#define ARBITER_RULES_H

#include "ChildLock_Types.h"
#include "input_validator_if.h"

/** @brief What a rule does to a door output. */
typedef enum
{
    DOOR_ACT_HOLD = 0,    /**< Keep the previous output */
    DOOR_ACT_LOCK = 1,    /**< Output LOCK */
    DOOR_ACT_RELEASE = 2  /**< Output RELEASE */
} DoorAction_t;

/** @brief Decision for one door: action and the reason code of the deciding rule. */
typedef struct
{
    DoorAction_t action; /**< Action on the door output */
    Reason_t reason;     /**< Reason code of the deciding rule (enum order = priority order) */
} DoorDecision_t;

/** @brief Inputs every rule may read. */
typedef struct
{
    const ValidInput_t *input;     /**< Validated vehicle input */
    const ValidCommand_t *command; /**< Validated driver command */
} RuleContext_t;

/**
 * @brief Decides one door by the highest-priority applicable rule.
 * @param[in]  ctx  Rule inputs; ctx, ctx->input and ctx->command must not be NULL.
 * @param[in]  door DOOR_LEFT or DOOR_RIGHT.
 * @param[out] out  Decision. Must not be NULL.
 * @return E_OK decided / E_NOT_OK NULL argument or door out of range (out unchanged).
 * @trace SWR-025, SWR-030
 */
Std_ReturnType ArbiterRules_DecideDoor(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out);

#endif /* ARBITER_RULES_H */
