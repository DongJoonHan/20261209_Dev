/**
 * @file childlock_if.h
 * @brief IF-ChildLock: public API of the child lock SW (COMP-ChildLock, ASIL B).
 *
 * The only interface used by the PC/SIL harness and the Web wrapper. One call
 * of ChildLock_Step() is one evaluation cycle (20 ms): validate input, decide
 * by priority, record the decision. Status and history are read back here.
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-014, SWR-015, SWR-016, SWR-025, SWR-026, NFR-C-006, NFR-C-007
 */
#ifndef CHILDLOCK_IF_H
#define CHILDLOCK_IF_H

#include "ChildLock_Types.h"
#include "decision_log_if.h"

/** @brief Status reported to the display (OEM-IF-006 + DEC-022 fields). */
typedef struct
{
    Decision_t decision;          /**< Last decision (outputs, state, reason, validity, cmd_result) */
    const char *priority_reason;  /**< Name matching decision.reason 1:1 (SWR-015) */
} Status_t;

/**
 * @brief Starts the SW: outputs RELEASE, state INIT, empty history.
 * @param[in] now_ms Start time (ms, fixed clock).
 * @return E_OK started / E_NOT_OK a component failed to start.
 * @post Status: RELEASE/RELEASE, INIT, reason INIT, validity NONE, cmd_result NONE (SWR-026).
 * @par Timing O(1).
 * @trace SWR-012, SWR-026
 */
Std_ReturnType ChildLock_Init(uint32_t now_ms);

/**
 * @brief Runs one evaluation cycle.
 * @param[in]  now_ms   Evaluation time (ms). Not earlier than the previous call.
 * @param[in]  snapshot Raw vehicle snapshot, or NULL if none arrived this cycle.
 * @param[in]  command  Raw driver command, or NULL if none (at most one per cycle, DEC-018).
 * @param[out] decision Decision of this cycle. Must not be NULL.
 * @return E_OK decided and recorded / E_NOT_OK decision is NULL or a component failed.
 * @pre ChildLock_Init() was called.
 * @par Timing O(1); must finish well within the 20 ms cycle.
 * @trace SWR-010, SWR-016, SWR-025, SWR-033, SWR-034
 */
Std_ReturnType ChildLock_Step(uint32_t now_ms, const RawSnapshot_t *snapshot,
                              const RawCommand_t *command, Decision_t *decision);

/**
 * @brief Returns the status of the last cycle (or the start status).
 * @param[out] status Status. Must not be NULL.
 * @return E_OK / E_NOT_OK status is NULL.
 * @par Timing O(1).
 * @trace SWR-014, SWR-015
 */
Std_ReturnType ChildLock_GetStatus(Status_t *status);

/**
 * @brief Returns the number of history entries (0..100).
 * @param[out] count Number of entries. Must not be NULL.
 * @return E_OK / E_NOT_OK count is NULL.
 * @par Timing O(1).
 * @trace SWR-028
 */
Std_ReturnType ChildLock_GetHistoryCount(uint8_t *count);

/**
 * @brief Returns one history entry, oldest first.
 * @param[in]  index 0 = oldest.
 * @param[out] entry Entry copy. Must not be NULL.
 * @return E_OK / E_NOT_OK index out of range or entry is NULL.
 * @par Timing O(1).
 * @trace SWR-010, SWR-011, SWR-028
 */
Std_ReturnType ChildLock_GetHistoryEntry(uint8_t index, LogEntry_t *entry);

/**
 * @brief Maps a reason code to its priority_reason name (SRS-ECL 3.4).
 * @param[in]  reason Reason code.
 * @param[out] name   Name string (static storage). Must not be NULL.
 * @return E_OK / E_NOT_OK reason out of range or name is NULL (name unchanged).
 * @par Timing O(1), table lookup.
 * @trace SWR-015
 */
Std_ReturnType ChildLock_GetPriorityReason(Reason_t reason, const char **name);

#endif /* CHILDLOCK_IF_H */
