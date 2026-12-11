/**
 * @file field_check.h
 * @brief MOD-FieldCheck: range check and conversion of one raw field (internal to COMP-InputValidator).
 *
 * Stateless. Every check uses the raw (pre-conversion) value (DEC-021) and
 * converts by floor division. A function returns E_NOT_OK when the field is
 * missing, malformed or out of range; the output is then left unchanged.
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-022, SWR-023, SWR-032, MOD-FieldCheck
 */
#ifndef FIELD_CHECK_H
#define FIELD_CHECK_H

#include "ChildLock_Types.h"

/** @brief Largest valid raw speed: 300.0 km/h in 0.001 km/h (SRS 3.1). */
#define FIELD_SPEED_MAX_MKPH (300000)
/** @brief Raw speed units per internal unit: 0.001 km/h -> 0.1 km/h. */
#define FIELD_SPEED_MKPH_PER_X10 (100)
/** @brief Largest valid raw time: 4,294,967.295 s in microseconds (SWR-032). */
#define FIELD_TIME_MAX_US (4294967295000LL)
/** @brief Raw time units per internal unit: microseconds -> milliseconds. */
#define FIELD_TIME_US_PER_MS (1000LL)
/** @brief Largest boolean code (0 FALSE, 1 TRUE). */
#define FIELD_BOOL_MAX (1)

/**
 * @brief Checks a boolean field.
 * @param[in]  field Raw field. NULL is treated as missing.
 * @param[out] value TRUE for 1, FALSE for 0. Must not be NULL.
 * @return E_OK valid (value written) / E_NOT_OK missing, bad format, not 0 or 1, or NULL argument.
 * @trace SWR-022
 */
Std_ReturnType FieldCheck_Bool(const RawField_t *field, bool *value);

/**
 * @brief Checks an enumeration code field against 0..max_code.
 * @param[in]  field    Raw field. NULL is treated as missing.
 * @param[in]  max_code Largest registered code (0..255).
 * @param[out] code     Code. Must not be NULL.
 * @return E_OK valid / E_NOT_OK missing, bad format, outside 0..max_code, or NULL argument.
 * @trace SWR-022, SWR-023
 */
Std_ReturnType FieldCheck_Code(const RawField_t *field, uint8_t max_code, uint8_t *code);

/**
 * @brief Checks the speed field and converts it to 0.1 km/h (floor).
 * @param[in]  field     Raw speed in 0.001 km/h, valid 0..300000.
 * @param[out] speed_x10 Speed 0..3000. Must not be NULL.
 * @return E_OK valid / E_NOT_OK missing, bad format, out of range, or NULL argument.
 * @trace SWR-022, DEC-021
 */
Std_ReturnType FieldCheck_Speed(const RawField_t *field, uint16_t *speed_x10);

/**
 * @brief Checks the snapshot time field and converts it to ms (floor).
 * @param[in]  field   Raw time in microseconds, valid 0..4,294,967,295,000.
 * @param[out] time_ms Time 0..4,294,967,295 ms. Must not be NULL.
 * @return E_OK valid / E_NOT_OK missing, bad format, out of range, or NULL argument.
 * @trace SWR-032, DEC-021
 */
Std_ReturnType FieldCheck_Time(const RawTime_t *field, uint32_t *time_ms);

#endif /* FIELD_CHECK_H */
