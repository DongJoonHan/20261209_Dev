/**
 * @file ChildLock_Types.h
 * @brief Data types shared by every child lock component (src/common/).
 *
 * The values below are the observable vocabulary of the SW: outputs,
 * states, reason codes, input validity and command results (SRS-ECL 3.3~3.6).
 * Raw input types carry the external values before validation; each field
 * has a presence status so a missing or malformed field can be told apart
 * from a valid value (SWR-022, DEC-019).
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-011, SWR-014, SWR-015, SWR-022, SWR-023, SWR-033, SWR-034
 */
#ifndef CHILDLOCK_TYPES_H
#define CHILDLOCK_TYPES_H

#include "Std_Types.h"

/** @brief Index of a rear door. Used to address per-door arrays. */
typedef enum
{
    DOOR_LEFT = 0,   /**< Rear left door */
    DOOR_RIGHT = 1,  /**< Rear right door */
    DOOR_COUNT = 2   /**< Number of controlled doors (array size) */
} Door_t;

/** @brief Logical child lock output of one door (OEM-IF-005). */
typedef enum
{
    LOCK_RELEASE = 0, /**< Child lock released */
    LOCK_LOCK = 1     /**< Child lock engaged */
} Lock_t;

/** @brief SW state reported to the display (SRS-ECL 3.3, SWR-033). */
typedef enum
{
    STATE_INIT = 0,      /**< No valid snapshot yet, within 200 ms of start */
    STATE_FAULT = 1,     /**< sensor_fault is valid and TRUE */
    STATE_DEGRADED = 2,  /**< Stale, invalid field, or no snapshot after 200 ms */
    STATE_OFF = 3,       /**< ignition_on is valid and FALSE */
    STATE_OVERRIDE = 4,  /**< An approach-risk override was recorded this cycle */
    STATE_NORMAL = 5     /**< None of the above */
} State_t;

/** @brief Reason code: the highest-priority condition that set the outputs (SRS-ECL 3.4). */
typedef enum
{
    REASON_CRASH_RELEASE = 0,     /**< Priority 1 */
    REASON_CRASH_PENDING = 1,     /**< Priority 2 */
    REASON_SENSOR_FAULT = 2,      /**< Priority 3 */
    REASON_INIT = 3,              /**< Priority 4, before the first valid snapshot */
    REASON_INPUT_STALE = 4,       /**< Priority 4 */
    REASON_INPUT_INVALID = 5,     /**< Priority 4 */
    REASON_APPROACH_OVERRIDE = 6, /**< Priority 5, override recorded */
    REASON_APPROACH_RISK = 7,     /**< Priority 5 */
    REASON_FIRE = 8,              /**< Priority 6 */
    REASON_OVERTEMP = 9,          /**< Priority 6 */
    REASON_IGNITION_OFF = 10,     /**< Priority 7 */
    REASON_ADULT_PRESENT = 11,    /**< Priority 8 */
    REASON_ISOFIX = 12,           /**< Priority 9 */
    REASON_AUTO_LOCK_SPEED = 13,  /**< Priority 10 */
    REASON_DRIVER_COMMAND = 14,   /**< Priority 11 */
    REASON_NO_CHANGE = 15,        /**< Priority 12 */
    REASON_COUNT = 16             /**< Number of reason codes */
} Reason_t;

/** @brief Validity of the vehicle input (SRS-ECL 3.6). */
typedef enum
{
    VALIDITY_NONE = 0,    /**< No valid snapshot since start */
    VALIDITY_VALID = 1,   /**< Latest snapshot valid and fresh */
    VALIDITY_INVALID = 2, /**< Latest snapshot has an invalid field */
    VALIDITY_STALE = 3    /**< More than 200 ms since the last valid snapshot */
} InputValidity_t;

/** @brief Result of the driver command of one cycle (SRS-ECL 3.5, DEC-015). */
typedef enum
{
    CMD_RESULT_NONE = 0,     /**< No command this cycle */
    CMD_RESULT_APPLIED = 1,  /**< Applied to every addressed door */
    CMD_RESULT_PARTIAL = 2,  /**< side=all applied to one door only */
    CMD_RESULT_REJECTED = 3, /**< Applied to no door (higher priority condition) */
    CMD_RESULT_INVALID = 4   /**< Missing field or unknown value */
} CmdResult_t;

/** @brief Presence status of a raw input field, set by the input adapter. */
typedef enum
{
    FIELD_MISSING = 0,    /**< Field absent */
    FIELD_BAD_FORMAT = 1, /**< Present but not of the expected type */
    FIELD_PRESENT = 2     /**< Present with a value of the expected type */
} FieldStatus_t;

/** @brief One raw integer field: status plus value (value meaningful only if FIELD_PRESENT). */
typedef struct
{
    FieldStatus_t status; /**< Presence status */
    int32_t value;        /**< Raw value in the unit given by the owning field */
} RawField_t;

/** @brief Raw time field in microseconds (s x 1,000,000, exact for 6 decimals). */
typedef struct
{
    FieldStatus_t status; /**< Presence status */
    int64_t value_us;     /**< source_timestamp_s in microseconds */
} RawTime_t;

/**
 * @brief Raw vehicle snapshot (OEM-IF-001, 002, 003, 007, 008, 009) before validation.
 *
 * Units chosen so the adapter needs no rounding: speed in 0.001 km/h,
 * time in microseconds. Enumerations use the codes documented per field;
 * booleans use 0 (FALSE) and 1 (TRUE). Range checks happen in
 * COMP-InputValidator on these values (DEC-021).
 */
typedef struct
{
    RawField_t speed_mkph;     /**< vehicle_speed_kph x 1000, valid 0..300000 */
    RawField_t gear;           /**< 0 P, 1 N, 2 D, 3 R */
    RawTime_t timestamp;       /**< source_timestamp_s */
    RawField_t crash_status;   /**< 0 NONE, 1 PENDING, 2 CONFIRMED */
    RawField_t approach_risk[DOOR_COUNT]; /**< rear_left/right_approach_risk */
    RawField_t fire;           /**< fire_detected */
    RawField_t overtemp;       /**< overtemperature_detected */
    RawField_t adult;          /**< adult_present */
    RawField_t isofix[DOOR_COUNT]; /**< isofix_left/right */
    RawField_t ignition_on;    /**< ignition_on */
    RawField_t sensor_fault;   /**< sensor_fault */
} RawSnapshot_t;

/** @brief Raw driver command (OEM-IF-004) before validation. */
typedef struct
{
    RawField_t side;   /**< 0 left, 1 right, 2 all */
    RawField_t action; /**< 0 lock, 1 unlock */
    RawField_t source; /**< 0 physical_button, 1 avn, 2 voice, 3 mobile_app */
} RawCommand_t;

/** @brief Result of one evaluation cycle (outputs, state and reasons). */
typedef struct
{
    uint32_t eval_time_ms;          /**< now_ms of the cycle */
    Lock_t lock[DOOR_COUNT];        /**< lock_left, lock_right */
    State_t state;                  /**< SW state */
    Reason_t reason;                /**< reason_code */
    InputValidity_t input_validity; /**< Vehicle input validity */
    CmdResult_t cmd_result;         /**< Driver command result */
} Decision_t;

#endif /* CHILDLOCK_TYPES_H */
