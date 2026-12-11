/**
 * @file test_tdd_childlock.cpp
 * @brief TDD tests written while implementing MOD-ChildLock.
 * @trace MOD-ChildLock
 */
#include <gtest/gtest.h>
#include "raw_builder.hpp"
extern "C" {
#include "childlock_if.h"
}

/** @test TDD-ChildLock-001 @brief One step with a valid snapshot and a lock command. @trace SWR-001, SWR-025 */
TEST(TddChildLock, Tdd001_Step)
{
    Decision_t d{};
    RawSnapshot_t s = rb::Snapshot(20u);
    RawCommand_t c = rb::Command(rb::RIGHT, rb::LOCK);
    ASSERT_EQ(E_OK, ChildLock_Init(0u));
    EXPECT_EQ(E_OK, ChildLock_Step(20u, &s, &c, &d));
    EXPECT_EQ(20u, d.eval_time_ms);
    EXPECT_EQ(LOCK_RELEASE, d.lock[DOOR_LEFT]);
    EXPECT_EQ(LOCK_LOCK, d.lock[DOOR_RIGHT]);
    EXPECT_EQ(CMD_RESULT_APPLIED, d.cmd_result);
    EXPECT_EQ(E_NOT_OK, ChildLock_Step(40u, &s, nullptr, nullptr));
}
