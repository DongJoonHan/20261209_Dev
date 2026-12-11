/**
 * @file decision_log_if.h
 * @brief IF-DecisionLog: keeps the latest decisions in memory (COMP-DecisionLog, QM).
 *
 * A fixed ring of 100 entries in process memory only. Each entry holds the
 * eight allowed fields (DEC-022) and nothing else: no images, audio or
 * personal identifiers (NFR-C-003).
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-010, SWR-011, SWR-012, SWR-028, NFR-Q-004, NFR-Q-007
 */
#ifndef DECISION_LOG_IF_H
#define DECISION_LOG_IF_H

#include "ChildLock_Types.h"

/** @brief Number of entries kept (SWR-028). */
#define DECISION_LOG_CAPACITY (100u)

/** @brief One history entry: event ID plus the decision (8 allowed fields, SWR-011). */
typedef struct
{
    uint32_t event_id;   /**< 1, 2, 3, ... from the start (SWR-010) */
    Decision_t decision; /**< eval_time_ms, lock_left/right, state, reason, validity, cmd_result */
} LogEntry_t;

/**
 * @brief Empties the log and restarts event IDs at 1.
 * @return E_OK always.
 * @par Timing O(1).
 * @trace SWR-012
 */
Std_ReturnType DecisionLog_Init(void);

/**
 * @brief Appends one decision with the next event ID; drops the oldest entry when full.
 * @param[in] decision Decision to store. Must not be NULL.
 * @return E_OK stored / E_NOT_OK decision is NULL (nothing changed).
 * @par Timing O(1).
 * @trace SWR-010, SWR-028
 */
Std_ReturnType DecisionLog_Append(const Decision_t *decision);

/**
 * @brief Reports how many entries are stored (0..100).
 * @param[out] count Number of entries. Must not be NULL.
 * @return E_OK / E_NOT_OK count is NULL.
 * @par Timing O(1).
 * @trace SWR-028
 */
Std_ReturnType DecisionLog_GetCount(uint8_t *count);

/**
 * @brief Reads one entry, oldest first.
 * @param[in]  index 0 = oldest .. count-1 = newest.
 * @param[out] entry Copy of the entry. Must not be NULL.
 * @return E_OK copied / E_NOT_OK index out of range or entry is NULL (entry unchanged).
 * @par Timing O(1).
 * @trace SWR-010, SWR-028
 */
Std_ReturnType DecisionLog_GetEntry(uint8_t index, LogEntry_t *entry);

#endif /* DECISION_LOG_IF_H */
