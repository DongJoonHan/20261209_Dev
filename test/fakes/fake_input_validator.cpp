/** @file fake_input_validator.cpp @brief Fake IF-InputValidator (forwards to FakeInputValidator). */
#include "fake_components.hpp"
FakeInputValidator *FakeInputValidator::instance = nullptr;
extern "C" Std_ReturnType InputValidator_Init(uint32_t now_ms)
{
    return (FakeInputValidator::instance != nullptr) ? FakeInputValidator::instance->InputValidator_Init(now_ms) : E_NOT_OK;
}
extern "C" Std_ReturnType InputValidator_CheckSnapshot(uint32_t now_ms, const RawSnapshot_t *raw, ValidInput_t *out)
{
    return (FakeInputValidator::instance != nullptr) ? FakeInputValidator::instance->InputValidator_CheckSnapshot(now_ms, raw, out) : E_NOT_OK;
}
extern "C" Std_ReturnType InputValidator_CheckCommand(const RawCommand_t *raw, ValidCommand_t *out)
{
    return (FakeInputValidator::instance != nullptr) ? FakeInputValidator::instance->InputValidator_CheckCommand(raw, out) : E_NOT_OK;
}
