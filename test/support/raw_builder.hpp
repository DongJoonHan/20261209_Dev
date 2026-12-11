/**
 * @file raw_builder.hpp
 * @brief Test helper: builds raw snapshots and commands with every field valid.
 *
 * Default snapshot: speed 0, gear P, crash NONE, no risk, no fire/overtemp,
 * no adult, no ISOFIX, ignition on, no sensor fault, timestamp given in ms.
 * Tests change only the fields they exercise.
 */
#ifndef RAW_BUILDER_HPP
#define RAW_BUILDER_HPP

extern "C" {
#include "ChildLock_Types.h"
}

namespace rb {

/** @brief Raw field with status PRESENT and the given value. */
inline RawField_t Present(int32_t v) { return RawField_t{FIELD_PRESENT, v}; }
/** @brief Raw field with status MISSING. */
inline RawField_t Missing() { return RawField_t{FIELD_MISSING, 0}; }
/** @brief Raw field with status BAD_FORMAT. */
inline RawField_t BadFormat() { return RawField_t{FIELD_BAD_FORMAT, 0}; }

/** @brief Valid snapshot taken at ts_ms. */
inline RawSnapshot_t Snapshot(uint32_t ts_ms)
{
    RawSnapshot_t s{};
    s.speed_mkph = Present(0);
    s.gear = Present(0);
    s.timestamp = RawTime_t{FIELD_PRESENT, static_cast<int64_t>(ts_ms) * 1000};
    s.crash_status = Present(0);
    s.approach_risk[DOOR_LEFT] = Present(0);
    s.approach_risk[DOOR_RIGHT] = Present(0);
    s.fire = Present(0);
    s.overtemp = Present(0);
    s.adult = Present(0);
    s.isofix[DOOR_LEFT] = Present(0);
    s.isofix[DOOR_RIGHT] = Present(0);
    s.ignition_on = Present(1);
    s.sensor_fault = Present(0);
    return s;
}

/** @brief Side codes of OEM-IF-004. */
enum Side { LEFT = 0, RIGHT = 1, ALL = 2 };
/** @brief Action codes of OEM-IF-004. */
enum Act { LOCK = 0, UNLOCK = 1 };

/** @brief Valid driver command (source = physical button unless given). */
inline RawCommand_t Command(int32_t side, int32_t action, int32_t source = 0)
{
    return RawCommand_t{Present(side), Present(action), Present(source)};
}

} // namespace rb

#endif /* RAW_BUILDER_HPP */
