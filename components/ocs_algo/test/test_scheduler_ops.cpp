/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include "unity.h"

#include "ocs_algo/scheduler_ops.h"
#include "ocs_core/freertos.h"
#include "ocs_core/future.h"
#include "ocs_core/noncopyable.h"
#include "ocs_scheduler/async_func_scheduler.h"
#include "ocs_system/heap_arena.h"

namespace ocs {
namespace algo {

namespace {

system::HeapArena heap_arena;

class TestFuncRunner : private core::NonCopyable<> {
public:
    explicit TestFuncRunner(scheduler::AsyncFuncScheduler& func_scheduler)
        : func_scheduler_(func_scheduler) {
        TEST_ASSERT_EQUAL(pdPASS,
                          xTaskCreate(run_, "func_runner", 4096, this, 1, nullptr));
    }

    ~TestFuncRunner() {
        TEST_ASSERT_EQUAL(status::StatusCode::OK, done_.wait());
    }

private:
    static void run_(void* arg) {
        TestFuncRunner& self = *static_cast<TestFuncRunner*>(arg);

        vTaskDelay(pdMS_TO_TICKS(50));
        self.done_.notify(self.func_scheduler_.run());

        vTaskDelete(nullptr);
    }

    scheduler::AsyncFuncScheduler& func_scheduler_;
    core::Future done_;
};

} // namespace

TEST_CASE("Scheduler Ops: run on: wait for func and return its result",
          "[scheduler_ops], [ocs_algo]") {
    const status::StatusCode codes[] = {
        status::StatusCode::OK,
        status::StatusCode::NoData,
        status::StatusCode::Error,
    };

    for (const auto code : codes) {
        scheduler::AsyncFuncScheduler func_scheduler(heap_arena, 1);
        TestFuncRunner runner(func_scheduler);

        int call_count = 0;
        TEST_ASSERT_EQUAL(code, SchedulerOps::run_on(func_scheduler, [&call_count, code] {
                              ++call_count;

                              return code;
                          }));
        TEST_ASSERT_EQUAL(1, call_count);
    }
}

TEST_CASE("Scheduler Ops: run on: func can't be scheduled",
          "[scheduler_ops], [ocs_algo]") {
    scheduler::AsyncFuncScheduler func_scheduler(heap_arena, 1);

    // The queue is full.
    TEST_ASSERT_NOT_NULL(func_scheduler.add([] {
        return status::StatusCode::OK;
    }));

    bool called = false;
    TEST_ASSERT_EQUAL(status::StatusCode::Error,
                      SchedulerOps::run_on(func_scheduler, [&called] {
                          called = true;

                          return status::StatusCode::OK;
                      }));

    TEST_ASSERT_EQUAL(status::StatusCode::OK, func_scheduler.run());
    TEST_ASSERT_FALSE(called);
}

} // namespace algo
} // namespace ocs
