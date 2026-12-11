/**
 * @file Std_Types.h
 * @brief Basic types shared by every component (src/common/).
 *
 * Every function in this project returns a value (CLAUDE.md CR-02).
 * When no natural value exists, it returns Std_ReturnType so the caller
 * can tell whether the call succeeded.
 */
#ifndef STD_TYPES_H
#define STD_TYPES_H

#include <stdint.h>   /* fixed-width integer types (CR-05) */
#include <stdbool.h>  /* bool, true, false (CR-05) */
#include <stddef.h>   /* NULL */

/** @brief Result of a function that has no natural return value. */
typedef uint8_t Std_ReturnType;

/** @brief The function completed its job. */
#define E_OK      ((Std_ReturnType)0x00u)
/** @brief The function did not complete its job (invalid argument, wrong state, ...). */
#define E_NOT_OK  ((Std_ReturnType)0x01u)

#endif /* STD_TYPES_H */
