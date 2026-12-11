/**
 * @file field_check.c
 * @brief MOD-FieldCheck: range check and floor conversion of one raw field.
 *
 * Every check uses the raw value before conversion (DEC-021). A missing or
 * malformed field, a value out of range or a NULL argument gives E_NOT_OK
 * and leaves the output unchanged.
 *
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @trace SWR-022, SWR-023, SWR-032, MOD-FieldCheck
 */
#include "field_check.h"

/**
 * @brief Tells whether a raw integer field is present and inside 0..max.
 * @param[in] field Raw field (may be NULL).
 * @param[in] max   Largest valid raw value.
 * @return true if field is not NULL, FIELD_PRESENT and 0 <= value <= max.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-022, MOD-FieldCheck
 */
static bool FieldCheck_InRange(const RawField_t *field, int32_t max)
{
    bool ok = false;

    if ((field != NULL) && (field->status == FIELD_PRESENT) &&
        (field->value >= 0) && (field->value <= max)) {
        ok = true;
    }

    return ok;
}

/**
 * @brief Checks a boolean field (0 FALSE, 1 TRUE).
 * @param[in]  field Raw field. NULL is treated as missing.
 * @param[out] value Field value. Must not be NULL.
 * @return E_OK valid (value written) / E_NOT_OK invalid field or NULL value.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-022, MOD-FieldCheck
 */
Std_ReturnType FieldCheck_Bool(const RawField_t *field, bool *value)
{
    Std_ReturnType result = E_NOT_OK;

    if ((value != NULL) && FieldCheck_InRange(field, FIELD_BOOL_MAX)) {
        *value = (field->value == FIELD_BOOL_MAX);
        result = E_OK;
    }

    return result;
}

/**
 * @brief Checks an enumeration code field against 0..max_code.
 * @param[in]  field    Raw field. NULL is treated as missing.
 * @param[in]  max_code Largest registered code.
 * @param[out] code     Code. Must not be NULL.
 * @return E_OK valid (code written) / E_NOT_OK invalid field or NULL code.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-022, SWR-023, MOD-FieldCheck
 */
Std_ReturnType FieldCheck_Code(const RawField_t *field, uint8_t max_code, uint8_t *code)
{
    Std_ReturnType result = E_NOT_OK;

    if ((code != NULL) && FieldCheck_InRange(field, (int32_t)max_code)) {
        *code = (uint8_t)field->value;
        result = E_OK;
    }

    return result;
}

/**
 * @brief Checks the speed field (0.001 km/h, 0..300000) and floors it to 0.1 km/h.
 * @param[in]  field     Raw speed field. NULL is treated as missing.
 * @param[out] speed_x10 Speed in 0.1 km/h (0..3000). Must not be NULL.
 * @return E_OK valid (speed written) / E_NOT_OK invalid field or NULL output.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-022, DEC-021, MOD-FieldCheck
 */
Std_ReturnType FieldCheck_Speed(const RawField_t *field, uint16_t *speed_x10)
{
    Std_ReturnType result = E_NOT_OK;

    if ((speed_x10 != NULL) && FieldCheck_InRange(field, FIELD_SPEED_MAX_MKPH)) {
        /* non-negative integer division = floor (DEC-021) */
        *speed_x10 = (uint16_t)(field->value / FIELD_SPEED_MKPH_PER_X10);
        result = E_OK;
    }

    return result;
}

/**
 * @brief Checks the time field (microseconds, 0..4,294,967,295,000) and floors it to ms.
 * @param[in]  field   Raw time field. NULL is treated as missing.
 * @param[out] time_ms Time in ms. Must not be NULL.
 * @return E_OK valid (time written) / E_NOT_OK invalid field or NULL output.
 * @par Complexity
 *   Time O(1), space O(1).
 * @author Claude Opus 5.5 (claude-opus-5-5)
 * @date 2026-12-11
 * @par Review
 *   미완료
 * @trace SWR-032, DEC-021, MOD-FieldCheck
 */
Std_ReturnType FieldCheck_Time(const RawTime_t *field, uint32_t *time_ms)
{
    Std_ReturnType result = E_NOT_OK;

    if ((field != NULL) && (time_ms != NULL) && (field->status == FIELD_PRESENT) &&
        (field->value_us >= 0) && (field->value_us <= FIELD_TIME_MAX_US)) {
        *time_ms = (uint32_t)(field->value_us / FIELD_TIME_US_PER_MS);
        result = E_OK;
    }

    return result;
}
