/** @file fake_arbiter.cpp @brief Fake IF-Arbiter (forwards to FakeArbiter). */
#include "fake_components.hpp"
FakeArbiter *FakeArbiter::instance = nullptr;
extern "C" Std_ReturnType Arbiter_Init(void)
{
    return (FakeArbiter::instance != nullptr) ? FakeArbiter::instance->Arbiter_Init() : E_NOT_OK;
}
extern "C" Std_ReturnType Arbiter_Evaluate(const ValidInput_t *input, const ValidCommand_t *command, Decision_t *decision)
{
    return (FakeArbiter::instance != nullptr) ? FakeArbiter::instance->Arbiter_Evaluate(input, command, decision) : E_NOT_OK;
}
