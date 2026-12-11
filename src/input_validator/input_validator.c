/**
 * @file input_validator.c
 * @brief MOD-InputValidator: implements IF-InputValidator.
 *
 * Validates every snapshot field and the snapshot time, keeps the values of
 * the last valid snapshot, and reports validity through MOD-Freshness.
 * crash_status and sensor_fault keep their own field validity (DEC-019).
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-013, SWR-022, SWR-023, SWR-024, SWR-032, SWR-034, MOD-InputValidator
 */
#include "input_validator_if.h"
#include "field_check.h"
#include "freshness.h"

/** @brief Largest gear code (P, N, D, R). */
#define IV_GEAR_MAX ((uint8_t)3u)
/** @brief Largest crash_status code (NONE, PENDING, CONFIRMED). */
#define IV_CRASH_MAX ((uint8_t)2u)
/** @brief side codes (left, right, all). */
#define IV_SIDE_LEFT ((uint8_t)0u)
#define IV_SIDE_RIGHT ((uint8_t)1u)
#define IV_SIDE_MAX ((uint8_t)2u)
/** @brief Largest action code (lock, unlock). */
#define IV_ACTION_MAX ((uint8_t)1u)
/** @brief Largest source code (physical_button, avn, voice, mobile_app). */
#define IV_SOURCE_MAX ((uint8_t)3u)
/** @brief Number of plain boolean snapshot fields checked by IV_CheckBools(). */
#define IV_BOOL_FIELD_COUNT (8u)

/** @brief A plain boolean field: raw source and converted destination. */
typedef struct
{
    const RawField_t *raw; /**< Raw field */
    bool *value;           /**< Destination in the candidate input */
} IV_BoolField_t;

/** @brief Values of the last valid snapshot (all zero before the first one). */
static ValidInput_t s_last;

/**
 * @brief Checks the eight plain boolean fields and counts invalid ones.
 * @param[in]     raw  Raw snapshot (not NULL, checked by the caller).
 * @param[out]    cand Candidate input receiving the values.
 * @param[in,out] bad  Invalid field counter, increased per invalid field.
 * @return E_OK always.
 * @par Complexity
 *   Time O(N), N = IV_BOOL_FIELD_COUNT = 8 (constant); space O(N).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-022, MOD-InputValidator
 */
static Std_ReturnType IV_CheckBools(const RawSnapshot_t *raw, ValidInput_t *cand, uint8_t *bad)
{
    const IV_BoolField_t fields[IV_BOOL_FIELD_COUNT] = {
        {&raw->approach_risk[DOOR_LEFT], &cand->approach_risk[DOOR_LEFT]},
        {&raw->approach_risk[DOOR_RIGHT], &cand->approach_risk[DOOR_RIGHT]},
        {&raw->fire, &cand->fire},
        {&raw->overtemp, &cand->overtemp},
        {&raw->adult, &cand->adult},
        {&raw->isofix[DOOR_LEFT], &cand->isofix[DOOR_LEFT]},
        {&raw->isofix[DOOR_RIGHT], &cand->isofix[DOOR_RIGHT]},
        {&raw->ignition_on, &cand->ignition_on},
    };
    uint32_t i;

    for (i = 0u; i < IV_BOOL_FIELD_COUNT; i++) {
        if (FieldCheck_Bool(fields[i].raw, fields[i].value) != E_OK) {
            (*bad)++;
        }
    }

    return E_OK;
}

/**
 * @brief Checks the snapshot time: format and range, then order against the fixed clock.
 * @param[in]  now_ms  Evaluation time (ms).
 * @param[in]  field   Raw time field.
 * @param[out] time_ms Converted time (written if the field itself is valid).
 * @param[out] ok      TRUE if the time is valid and acceptable (SWR-032).
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-032, MOD-InputValidator
 */
static Std_ReturnType IV_CheckTime(uint32_t now_ms, const RawTime_t *field, uint32_t *time_ms, bool *ok)
{
    bool acceptable = false;

    if (FieldCheck_Time(field, time_ms) == E_OK) {
        /* cannot fail: the output pointer is a local variable */
        (void)Freshness_IsTimeAcceptable(*time_ms, now_ms, &acceptable);
    }
    *ok = acceptable;

    return E_OK;
}

/**
 * @brief Validates every field of a raw snapshot into a candidate input.
 * @param[in]  now_ms    Evaluation time (ms).
 * @param[in]  raw       Raw snapshot (not NULL, checked by the caller).
 * @param[out] cand      Candidate input; crash_valid and sensor_fault.valid hold the
 *                       validity of those fields (DEC-019).
 * @param[out] all_valid TRUE if every field and the time are valid.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1) (fixed number of fields), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-022, SWR-032, MOD-InputValidator
 */
static Std_ReturnType IV_CheckRaw(uint32_t now_ms, const RawSnapshot_t *raw, ValidInput_t *cand,
                                  bool *all_valid)
{
    uint8_t bad = 0u;
    uint8_t gear = 0u;
    uint8_t crash = 0u;
    bool time_ok = false;

    (void)IV_CheckBools(raw, cand, &bad); /* always E_OK */
    if (FieldCheck_Speed(&raw->speed_mkph, &cand->speed_x10) != E_OK) {
        bad++;
    }
    if (FieldCheck_Code(&raw->gear, IV_GEAR_MAX, &gear) != E_OK) {
        bad++;
    }
    cand->crash_valid = (FieldCheck_Code(&raw->crash_status, IV_CRASH_MAX, &crash) == E_OK);
    cand->crash = (CrashStatus_t)crash;
    cand->sensor_fault.valid = (FieldCheck_Bool(&raw->sensor_fault, &cand->sensor_fault.value) == E_OK);
    (void)IV_CheckTime(now_ms, &raw->timestamp, &cand->timestamp_ms, &time_ok); /* always E_OK */
    *all_valid = (bad == 0u) && cand->crash_valid && cand->sensor_fault.valid && time_ok;

    return E_OK;
}

/**
 * @brief Selects crash_status and sensor_fault for this cycle (DEC-019).
 * @param[in]     raw_present TRUE if a snapshot arrived this cycle.
 * @param[in]     cand        Candidate input of this cycle's snapshot.
 * @param[in,out] out         Result already holding the last valid values and validity.
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-007, SWR-021, DEC-019, MOD-InputValidator
 */
static Std_ReturnType IV_SelectSafetyFields(bool raw_present, const ValidInput_t *cand, ValidInput_t *out)
{
    if (raw_present) {
        /* this snapshot's own field validity, even if other fields are invalid */
        out->crash_valid = cand->crash_valid;
        out->crash = cand->crash;
        out->sensor_fault = cand->sensor_fault;
    } else if (out->validity != VALIDITY_VALID) {
        /* no fresh source: do not judge crash or fault from old values */
        out->crash_valid = false;
        out->sensor_fault.valid = false;
    } else {
        /* fresh last valid snapshot: its values are already in out */
    }

    return E_OK;
}

/**
 * @brief Starts a new run: forgets every snapshot and records the start time.
 * @param[in] now_ms Start time (ms).
 * @return E_OK always.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-026, MOD-InputValidator
 */
Std_ReturnType InputValidator_Init(uint32_t now_ms)
{
    const ValidInput_t empty = {0};

    s_last = empty;

    return Freshness_Init(now_ms);
}

/**
 * @brief Validates the snapshot of one evaluation cycle and reports validity.
 * @param[in]  now_ms Evaluation time (ms), not earlier than the previous call.
 * @param[in]  raw    Raw snapshot, or NULL when none arrived this cycle.
 * @param[out] out    Validated input. Must not be NULL.
 * @return E_OK out written / E_NOT_OK out is NULL (nothing changed).
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-013, SWR-022, SWR-024, SWR-032, MOD-InputValidator
 */
Std_ReturnType InputValidator_CheckSnapshot(uint32_t now_ms, const RawSnapshot_t *raw, ValidInput_t *out)
{
    Std_ReturnType result = E_NOT_OK;

    if (out != NULL) {
        ValidInput_t cand = {0};
        bool snapshot_invalid = false;
        InputValidity_t validity = VALIDITY_NONE;
        bool init_window = false;

        if (raw != NULL) {
            bool all_valid = false;
            (void)IV_CheckRaw(now_ms, raw, &cand, &all_valid); /* always E_OK */
            if (all_valid) {
                s_last = cand;
                (void)Freshness_Accept(cand.timestamp_ms); /* always E_OK */
            } else {
                snapshot_invalid = true;
            }
        }
        result = Freshness_Classify(now_ms, snapshot_invalid, &validity, &init_window);
        *out = s_last;
        out->validity = validity;
        out->init_window = init_window;
        (void)IV_SelectSafetyFields(raw != NULL, &cand, out); /* always E_OK */
    }

    return result;
}

/**
 * @brief Validates a driver command.
 * @param[in]  raw Raw command, or NULL when none was given this cycle.
 * @param[out] out Validated command. Must not be NULL.
 * @return E_OK out written / E_NOT_OK out is NULL.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-001, SWR-002, SWR-023, SWR-034, MOD-InputValidator
 */
Std_ReturnType InputValidator_CheckCommand(const RawCommand_t *raw, ValidCommand_t *out)
{
    Std_ReturnType result = E_NOT_OK;
    uint8_t side = 0u;
    uint8_t action = 0u;
    uint8_t source = 0u;

    if (out != NULL) {
        out->present = (raw != NULL);
        out->valid = false;
        out->door[DOOR_LEFT] = false;
        out->door[DOOR_RIGHT] = false;
        out->action = ACTION_LOCK;
        /* source is only validated: every path is handled the same (SWR-001) */
        if ((raw != NULL) && (FieldCheck_Code(&raw->side, IV_SIDE_MAX, &side) == E_OK) &&
            (FieldCheck_Code(&raw->action, IV_ACTION_MAX, &action) == E_OK) &&
            (FieldCheck_Code(&raw->source, IV_SOURCE_MAX, &source) == E_OK)) {
            out->valid = true;
            out->door[DOOR_LEFT] = (side != IV_SIDE_RIGHT);
            out->door[DOOR_RIGHT] = (side != IV_SIDE_LEFT);
            out->action = (Action_t)action;
        }
        result = E_OK;
    }

    return result;
}
