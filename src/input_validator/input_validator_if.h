/**
 * @file input_validator_if.h
 * @brief IF-InputValidator: validates and converts raw inputs (COMP-InputValidator, ASIL B).
 *
 * Checks each raw snapshot field (presence, format, range on the raw value),
 * converts valid values to the internal integer units (0.1 km/h, ms, floor),
 * checks the snapshot time (order, future), and tracks freshness against the
 * evaluation time. Driver commands are checked for missing or unknown values.
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-013, SWR-022, SWR-023, SWR-024, SWR-032, DEC-017, DEC-019, DEC-021
 */
#ifndef INPUT_VALIDATOR_IF_H
#define INPUT_VALIDATOR_IF_H

#include "ChildLock_Types.h"

/** @brief Freshness limit: more than this since the last valid snapshot is stale (ms). */
#define INPUT_STALE_LIMIT_MS (200u)

/** @brief Crash status after validation (OEM-IF-002). */
typedef enum
{
    CRASH_NONE = 0,      /**< No crash */
    CRASH_PENDING = 1,   /**< Crash suspected */
    CRASH_CONFIRMED = 2  /**< Crash confirmed */
} CrashStatus_t;

/** @brief A validated boolean: valid is false when the raw field was missing or malformed. */
typedef struct
{
    bool valid; /**< Field present, boolean, in range */
    bool value; /**< Field value (meaningful only if valid) */
} ValidBool_t;

/**
 * @brief Vehicle input after validation (one evaluation cycle).
 *
 * crash and sensor_fault keep their own validity so they can be used even
 * when another field is invalid (DEC-019). The remaining fields are usable
 * only when validity is VALIDITY_VALID.
 */
typedef struct
{
    bool crash_valid;               /**< crash_status present and known */
    CrashStatus_t crash;            /**< crash_status (if crash_valid) */
    ValidBool_t sensor_fault;       /**< sensor_fault */
    InputValidity_t validity;       /**< NONE, VALID, INVALID or STALE (SRS 3.6) */
    bool init_window;               /**< No valid snapshot yet and now - start <= 200 ms */
    uint32_t timestamp_ms;          /**< Time of the last valid snapshot (command time) */
    uint16_t speed_x10;             /**< Speed in 0.1 km/h, 0..3000 */
    bool approach_risk[DOOR_COUNT]; /**< Per door */
    bool fire;                      /**< fire_detected */
    bool overtemp;                  /**< overtemperature_detected */
    bool adult;                     /**< adult_present */
    bool isofix[DOOR_COUNT];        /**< Per door */
    bool ignition_on;               /**< ignition_on */
} ValidInput_t;

/** @brief Driver command action. */
typedef enum
{
    ACTION_LOCK = 0,   /**< lock */
    ACTION_UNLOCK = 1  /**< unlock */
} Action_t;

/** @brief Driver command after validation. */
typedef struct
{
    bool present;                /**< A command was given this cycle */
    bool valid;                  /**< All fields present and known */
    bool door[DOOR_COUNT];       /**< Doors addressed by side (all -> both) */
    Action_t action;             /**< lock or unlock */
} ValidCommand_t;

/**
 * @brief Starts a new run: forgets every earlier snapshot and records the start time.
 * @param[in] now_ms Start time (ms, fixed clock), 0..UINT32_MAX.
 * @return E_OK always.
 * @post No valid snapshot is known; ValidInput_t.validity is VALIDITY_NONE until one arrives.
 * @par Timing O(1).
 * @trace SWR-026, DEC-017
 */
Std_ReturnType InputValidator_Init(uint32_t now_ms);

/**
 * @brief Validates the snapshot of one evaluation cycle and reports freshness.
 * @param[in]  now_ms   Evaluation time (ms). Must not be earlier than the previous call.
 * @param[in]  raw      Raw snapshot, or NULL when no snapshot arrived this cycle.
 * @param[out] out      Validated input. Must not be NULL.
 * @return E_OK validation done (out written) / E_NOT_OK out is NULL (nothing changed).
 * @pre InputValidator_Init() was called.
 * @post If the snapshot is valid, its time becomes the last valid snapshot time.
 *       A snapshot with an invalid time changes nothing but sets validity INVALID.
 * @par Timing O(1), called once per 20 ms cycle.
 * @trace SWR-013, SWR-022, SWR-024, SWR-032, SWR-007 (crash field validity), SWR-021
 */
Std_ReturnType InputValidator_CheckSnapshot(uint32_t now_ms, const RawSnapshot_t *raw,
                                            ValidInput_t *out);

/**
 * @brief Validates a driver command.
 * @param[in]  raw Raw command, or NULL when no command was given this cycle.
 * @param[out] out Validated command. Must not be NULL.
 * @return E_OK validation done / E_NOT_OK out is NULL.
 * @post out->present is false for NULL raw; out->valid is false for a missing or unknown field.
 * @par Timing O(1).
 * @trace SWR-023, SWR-034
 */
Std_ReturnType InputValidator_CheckCommand(const RawCommand_t *raw, ValidCommand_t *out);

#endif /* INPUT_VALIDATOR_IF_H */
