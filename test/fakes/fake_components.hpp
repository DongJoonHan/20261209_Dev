/**
 * @file fake_components.hpp
 * @brief Google Mock fakes for IF-InputValidator, IF-Arbiter and MOD-ArbiterRules.
 *
 * Link-time replacements: the fake C functions forward to the mock object
 * installed by the running test. Without a mock they return E_NOT_OK.
 * @trace IF-InputValidator, IF-Arbiter, MOD-ArbiterRules
 */
#pragma once
#include <gmock/gmock.h>

extern "C" {
#include "input_validator_if.h"
#include "arbiter_if.h"
#include "arbiter_rules.h"
}

/** @brief Mock behind the fake IF-InputValidator functions. */
class FakeInputValidator {
public:
    FakeInputValidator() { instance = this; }
    ~FakeInputValidator() { instance = nullptr; }
    MOCK_METHOD(Std_ReturnType, InputValidator_Init, (uint32_t now_ms));
    MOCK_METHOD(Std_ReturnType, InputValidator_CheckSnapshot, (uint32_t now_ms, const RawSnapshot_t *raw, ValidInput_t *out));
    MOCK_METHOD(Std_ReturnType, InputValidator_CheckCommand, (const RawCommand_t *raw, ValidCommand_t *out));
    /** @brief Mock installed by the running test. */
    static FakeInputValidator *instance;
};

/** @brief Mock behind the fake IF-Arbiter functions. */
class FakeArbiter {
public:
    FakeArbiter() { instance = this; }
    ~FakeArbiter() { instance = nullptr; }
    MOCK_METHOD(Std_ReturnType, Arbiter_Init, ());
    MOCK_METHOD(Std_ReturnType, Arbiter_Evaluate, (const ValidInput_t *input, const ValidCommand_t *command, Decision_t *decision));
    /** @brief Mock installed by the running test. */
    static FakeArbiter *instance;
};

/** @brief Mock behind the fake MOD-ArbiterRules function. */
class FakeArbiterRules {
public:
    FakeArbiterRules() { instance = this; }
    ~FakeArbiterRules() { instance = nullptr; }
    MOCK_METHOD(Std_ReturnType, ArbiterRules_DecideDoor, (const RuleContext_t *ctx, Door_t door, DoorDecision_t *out));
    /** @brief Mock installed by the running test. */
    static FakeArbiterRules *instance;
};
