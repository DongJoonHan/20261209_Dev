/**
 * @file fake_clock.hpp
 * @brief Google Mock fake for the C interface IF-Clock (clock_if.h).
 *
 * C functions cannot be mocked directly. The fake defines the C functions
 * (link-time replacement) and forwards each call to the mock object that the
 * current test installed. Use fakes only for dependencies outside the code
 * under test (other components' *_if.h, time, hardware abstraction).
 *
 * Usage in a test:
 *   FakeClock clock;                         // installs itself
 *   EXPECT_CALL(clock, Clock_GetMs(testing::_))
 *       .WillOnce(DoAll(SetArgPointee<0>(1000u), Return(E_OK)));
 * @trace IF-Clock
 */
#pragma once
#include <gmock/gmock.h>

extern "C" {
#include "clock_if.h"
}

/** @brief Mock object behind the fake C functions of IF-Clock. */
class FakeClock {
public:
    FakeClock() { instance = this; }
    ~FakeClock() { instance = nullptr; }
    MOCK_METHOD(Std_ReturnType, Clock_GetMs, (uint32_t *now_ms));

    /** @brief Mock installed by the running test (nullptr outside a test). */
    static FakeClock *instance;
};

/*
 * fake_clock.cpp:
 *
 *   #include "fake_clock.hpp"
 *   FakeClock *FakeClock::instance = nullptr;
 *   extern "C" Std_ReturnType Clock_GetMs(uint32_t *now_ms)
 *   {
 *       return (FakeClock::instance != nullptr) ? FakeClock::instance->Clock_GetMs(now_ms) : E_NOT_OK;
 *   }
 *
 * Register with: add_sw_test(... FAKES test/fakes/fake_clock.cpp)
 */
