/*
 * SPDX-FileCopyrightText: 2025 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include "unity.h"

#include "ocs_scheduler/async_func_scheduler.h"
#include "ocs_system/heap_arena.h"

namespace ocs {
namespace scheduler {

namespace {

system::HeapArena heap_arena;

struct TestCopyCounter {
    explicit TestCopyCounter(int& count)
        : count(count) {
    }

    TestCopyCounter(const TestCopyCounter& other)
        : count(other.count) {
        ++count;
    }

    TestCopyCounter(TestCopyCounter&& other)
        : count(other.count) {
    }

    int& count;
};

} // namespace

TEST_CASE("Async func scheduler: no events", "[async_func_scheduler], [ocs_scheduler]") {
    AsyncFuncScheduler func_scheduler(heap_arena, 1);
    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
}

TEST_CASE("Async func scheduler: number events overflow",
          "[async_func_scheduler], [ocs_scheduler]") {
    AsyncFuncScheduler func_scheduler(heap_arena, 1);

    auto future1 = func_scheduler.add([]() {
        vTaskDelay(pdMS_TO_TICKS(50));
        return status::StatusCode::IsrYield;
    });
    TEST_ASSERT_NOT_NULL(future1);

    auto future2 = func_scheduler.add([]() {
        vTaskDelay(pdMS_TO_TICKS(50));
        return status::StatusCode::OK;
    });
    TEST_ASSERT_NULL(future2);

    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, future1->wait());
    TEST_ASSERT_EQUAL(status::StatusCode::IsrYield, future1->code());

    future2 = func_scheduler.add([]() {
        vTaskDelay(pdMS_TO_TICKS(50));
        return status::StatusCode::NoData;
    });
    TEST_ASSERT_NOT_NULL(future2);

    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, future2->wait());
    TEST_ASSERT_EQUAL(status::StatusCode::NoData, future2->code());
}

TEST_CASE("Async func scheduler: events one by one",
          "[async_func_scheduler], [ocs_scheduler]") {
    AsyncFuncScheduler func_scheduler(heap_arena, 1);

    auto future1 = func_scheduler.add([]() {
        vTaskDelay(pdMS_TO_TICKS(50));
        return status::StatusCode::IsrYield;
    });
    TEST_ASSERT_NOT_NULL(future1);
    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, future1->wait());
    TEST_ASSERT_EQUAL(status::StatusCode::IsrYield, future1->code());

    auto future2 = func_scheduler.add([]() {
        vTaskDelay(pdMS_TO_TICKS(50));
        return status::StatusCode::Timeout;
    });
    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, future2->wait());
    TEST_ASSERT_EQUAL(status::StatusCode::Timeout, future2->code());
}

TEST_CASE("Async func scheduler: reschedule event",
          "[async_func_scheduler], [ocs_scheduler]") {
    AsyncFuncScheduler func_scheduler(heap_arena, 1);

    AsyncFuncScheduler::FuturePtr future1;
    AsyncFuncScheduler::FuturePtr future2;

    future1 = func_scheduler.add([&func_scheduler, &future2]() {
        future2 = func_scheduler.add([]() {
            return status::StatusCode::Timeout;
        });

        return status::StatusCode::IsrYield;
    });
    TEST_ASSERT_NOT_NULL(future1);
    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, future1->wait());
    TEST_ASSERT_EQUAL(status::StatusCode::IsrYield, future1->code());

    TEST_ASSERT_NOT_NULL(future2);
    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, future2->wait());
    TEST_ASSERT_EQUAL(status::StatusCode::Timeout, future2->code());
}

TEST_CASE("Async func scheduler: func isn't copied",
          "[async_func_scheduler], [ocs_scheduler]") {
    AsyncFuncScheduler func_scheduler(heap_arena, 2);

    int copy_count = 0;
    int call_count = 0;

    for (int n = 0; n < 2; ++n) {
        TEST_ASSERT_NOT_NULL(
            func_scheduler.add([counter = TestCopyCounter(copy_count), &call_count]() {
                ++call_count;

                return status::StatusCode::OK;
            }));
    }

    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
    TEST_ASSERT_EQUAL(2, call_count);
    TEST_ASSERT_EQUAL(0, copy_count);
}

} // namespace scheduler
} // namespace ocs
