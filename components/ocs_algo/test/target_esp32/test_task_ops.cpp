/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstring>

#include "freertos/idf_additions.h"
#include "unity.h"

#include "ocs_algo/target_esp32/task_ops.h"
#include "ocs_core/freertos.h"

namespace ocs {
namespace algo {

namespace {

struct TestTask {
    static void run(void* arg) {
        TestTask& self = *static_cast<TestTask*>(arg);

        strncpy(self.id, pcTaskGetName(nullptr), sizeof(self.id) - 1);
        self.priority = uxTaskPriorityGet(nullptr);
        self.core = xTaskGetCoreID(nullptr);
        xSemaphoreGive(self.done);

        vTaskDelete(nullptr);
    }

    char id[configMAX_TASK_NAME_LEN] {};
    UBaseType_t priority { 0 };
    BaseType_t core { 0 };
    SemaphoreHandle_t done { xSemaphoreCreateBinary() };
};

} // namespace

TEST_CASE("Task ops: create: run the function with the task's params",
          "[task_ops], [ocs_algo]") {
    TestTask task;
    TEST_ASSERT_NOT_NULL(task.done);

    const TaskParams params {
        .id = "test_task",
        .stack_size = 4096,
        .priority = tskIDLE_PRIORITY + 3,
    };

    TEST_ASSERT_EQUAL(status::StatusCode::OK,
                      TaskOps::create(params, TestTask::run, &task));
    TEST_ASSERT_EQUAL(pdTRUE, xSemaphoreTake(task.done, pdMS_TO_TICKS(1000)));

    TEST_ASSERT_EQUAL_STRING(params.id, task.id);
    TEST_ASSERT_EQUAL(params.priority, task.priority);
    TEST_ASSERT_EQUAL(tskNO_AFFINITY, task.core);

    vSemaphoreDelete(task.done);
}

TEST_CASE("Task ops: create: run the task on the core", "[task_ops], [ocs_algo]") {
    for (BaseType_t core = 0; core < portNUM_PROCESSORS; ++core) {
        TestTask task;
        TEST_ASSERT_NOT_NULL(task.done);

        const TaskParams params {
            .id = "test_task",
            .stack_size = 4096,
            .priority = tskIDLE_PRIORITY + 3,
            .core = core,
        };

        TEST_ASSERT_EQUAL(status::StatusCode::OK,
                          TaskOps::create(params, TestTask::run, &task));
        TEST_ASSERT_EQUAL(pdTRUE, xSemaphoreTake(task.done, pdMS_TO_TICKS(1000)));

        TEST_ASSERT_EQUAL(core, task.core);

        vSemaphoreDelete(task.done);
    }
}

TEST_CASE("Task ops: create: no memory for the stack", "[task_ops], [ocs_algo]") {
    const TaskParams params {
        .id = "test_task",
        .stack_size = 1024 * 1024 * 64,
        .priority = tskIDLE_PRIORITY + 1,
    };

    TEST_ASSERT_EQUAL(status::StatusCode::NoMem,
                      TaskOps::create(params, TestTask::run, nullptr));
}

} // namespace algo
} // namespace ocs
