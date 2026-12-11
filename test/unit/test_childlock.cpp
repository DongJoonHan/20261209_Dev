/**
 * @file test_childlock.cpp
 * @brief SWE.4 unit tests of MOD-ChildLock (test basis: SWD-ChildLock 2, UTS-ChildLock).
 *
 * COMP-InputValidator and COMP-Arbiter are other components: they are
 * replaced by Google Mock fakes of their *_if.h.
 * @trace MOD-ChildLock
 */
#include <gtest/gtest.h>
#include "fake_components.hpp"
#include "raw_builder.hpp"
extern "C" {
#include "childlock_if.h"
}

using ::testing::_;
using ::testing::DoAll;
using ::testing::Eq;
using ::testing::InSequence;
using ::testing::Return;
using ::testing::SetArgPointee;

namespace {
/** @brief Fixture with both component fakes installed. */
class ChildLock : public ::testing::Test {
protected:
    FakeInputValidator iv;
    FakeArbiter ar;
};
} // namespace

/**
 * @test UT-ChildLock-001
 * @brief Purpose: Init starts both components with the start time.
 * @par Input
 *   now_ms 500; both fakes return E_OK
 * @par Procedure
 *   1. Call ChildLock_Init(500).
 * @par Expected
 *   E_OK; InputValidator_Init(500) and Arbiter_Init() called once
 * @par Technique
 *   EC all components start
 * @trace SWR-026, MOD-ChildLock
 */
TEST_F(ChildLock, Ut001_InitOk)
{
    EXPECT_CALL(iv, InputValidator_Init(Eq(500u))).WillOnce(Return(E_OK));
    EXPECT_CALL(ar, Arbiter_Init()).WillOnce(Return(E_OK));
    EXPECT_EQ(E_OK, ChildLock_Init(500u));
}

/**
 * @test UT-ChildLock-002
 * @brief Purpose: Init reports failure if either component fails to start.
 * @par Input
 *   (a) InputValidator_Init E_NOT_OK, Arbiter_Init E_OK; (b) E_OK, E_NOT_OK
 * @par Procedure
 *   1. Call ChildLock_Init for each case.
 * @par Expected
 *   E_NOT_OK both
 * @par Technique
 *   MC/DC of "iv == E_OK AND ar == E_OK" (pairs with UT-ChildLock-001)
 * @trace SWR-026, MOD-ChildLock
 */
TEST_F(ChildLock, Ut002_InitFails)
{
    EXPECT_CALL(iv, InputValidator_Init(_)).WillOnce(Return(E_NOT_OK)).WillOnce(Return(E_OK));
    EXPECT_CALL(ar, Arbiter_Init()).WillOnce(Return(E_OK)).WillOnce(Return(E_NOT_OK));
    EXPECT_EQ(E_NOT_OK, ChildLock_Init(0u));
    EXPECT_EQ(E_NOT_OK, ChildLock_Init(0u));
}

/**
 * @test UT-ChildLock-003
 * @brief Purpose: Step validates snapshot and command, passes the results to the arbiter, and stamps the time.
 * @par Input
 *   now 40; snapshot and command pointers; validator returns validity INVALID and a valid command;
 *   arbiter returns LOCK/RELEASE, DRIVER_COMMAND
 * @par Procedure
 *   1. Call ChildLock_Step(40, &s, &c, &d).
 * @par Expected
 *   E_OK; calls in order CheckSnapshot(40, &s) -> CheckCommand(&c) -> Evaluate(validated values);
 *   decision from the arbiter with eval_time_ms 40
 * @par Technique
 *   Interface data flow (call order and arguments)
 * @trace SWR-016, SWR-025, SWR-034, MOD-ChildLock
 */
TEST_F(ChildLock, Ut003_StepPassesData)
{
    RawSnapshot_t s = rb::Snapshot(40u);
    RawCommand_t c = rb::Command(rb::LEFT, rb::LOCK);
    ValidInput_t vin{};
    vin.validity = VALIDITY_INVALID;
    ValidCommand_t vcmd{true, true, {true, false}, ACTION_LOCK};
    Decision_t fromArbiter{};
    fromArbiter.lock[DOOR_LEFT] = LOCK_LOCK;
    fromArbiter.reason = REASON_DRIVER_COMMAND;
    fromArbiter.cmd_result = CMD_RESULT_APPLIED;
    {
        InSequence seq;
        EXPECT_CALL(iv, InputValidator_CheckSnapshot(Eq(40u), Eq(&s), _))
            .WillOnce(DoAll(SetArgPointee<2>(vin), Return(E_OK)));
        EXPECT_CALL(iv, InputValidator_CheckCommand(Eq(&c), _))
            .WillOnce(DoAll(SetArgPointee<1>(vcmd), Return(E_OK)));
        EXPECT_CALL(ar, Arbiter_Evaluate(_, _, _))
            .WillOnce([&](const ValidInput_t *i, const ValidCommand_t *k, Decision_t *out) {
                EXPECT_EQ(VALIDITY_INVALID, i->validity);
                EXPECT_TRUE(k->valid && k->door[DOOR_LEFT] && !k->door[DOOR_RIGHT]);
                *out = fromArbiter;
                return E_OK;
            });
    }
    Decision_t d{};
    d.eval_time_ms = 7u;
    EXPECT_EQ(E_OK, ChildLock_Step(40u, &s, &c, &d));
    EXPECT_EQ(40u, d.eval_time_ms);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_LEFT]);
    EXPECT_EQ(REASON_DRIVER_COMMAND, d.reason);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
}

/**
 * @test UT-ChildLock-004
 * @brief Purpose: Step with a NULL decision is rejected without calling any component.
 * @par Input
 *   decision NULL
 * @par Procedure
 *   1. Call ChildLock_Step(20, NULL, NULL, NULL).
 * @par Expected
 *   E_NOT_OK; no component call
 * @par Technique
 *   EC NULL pointer; MC/DC "decision != NULL"
 * @trace SWR-025, MOD-ChildLock
 */
TEST_F(ChildLock, Ut004_StepNullDecision)
{
    EXPECT_CALL(iv, InputValidator_CheckSnapshot(_, _, _)).Times(0);
    EXPECT_CALL(iv, InputValidator_CheckCommand(_, _)).Times(0);
    EXPECT_CALL(ar, Arbiter_Evaluate(_, _, _)).Times(0);
    EXPECT_EQ(E_NOT_OK, ChildLock_Step(20u, nullptr, nullptr, nullptr));
}

/**
 * @test UT-ChildLock-005
 * @brief Purpose: a failing component stops the cycle; later components are not called and no time is stamped.
 * @par Input
 *   (a) CheckSnapshot E_NOT_OK; (b) CheckCommand E_NOT_OK; (c) Evaluate E_NOT_OK
 * @par Procedure
 *   1. Call ChildLock_Step(60, NULL, NULL, &d) for each case.
 * @par Expected
 *   E_NOT_OK; eval_time_ms stays 7
 * @par Technique
 *   MC/DC of the four-condition guard (each component result FALSE, pair UT-ChildLock-003)
 * @trace SWR-025, MOD-ChildLock
 */
TEST_F(ChildLock, Ut005_StepComponentFails)
{
    EXPECT_CALL(iv, InputValidator_CheckSnapshot(_, _, _))
        .WillOnce(Return(E_NOT_OK)).WillOnce(Return(E_OK)).WillOnce(Return(E_OK));
    EXPECT_CALL(iv, InputValidator_CheckCommand(_, _)).WillOnce(Return(E_NOT_OK)).WillOnce(Return(E_OK));
    EXPECT_CALL(ar, Arbiter_Evaluate(_, _, _)).WillOnce(Return(E_NOT_OK));
    Decision_t d{};
    d.eval_time_ms = 7u;
    for (int i = 0; i < 3; i++) {
        EXPECT_EQ(E_NOT_OK, ChildLock_Step(60u, nullptr, nullptr, &d)) << i;
        EXPECT_EQ(7u, d.eval_time_ms) << i;
    }
}
