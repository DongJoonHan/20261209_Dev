/** @file fake_arbiter_rules.cpp @brief Fake MOD-ArbiterRules (forwards to FakeArbiterRules). */
#include "fake_components.hpp"
FakeArbiterRules *FakeArbiterRules::instance = nullptr;
extern "C" Std_ReturnType ArbiterRules_DecideDoor(const RuleContext_t *ctx, Door_t door, DoorDecision_t *out)
{
    return (FakeArbiterRules::instance != nullptr) ? FakeArbiterRules::instance->ArbiterRules_DecideDoor(ctx, door, out) : E_NOT_OK;
}
