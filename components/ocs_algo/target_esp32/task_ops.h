/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstddef>

#include "ocs_core/freertos.h"
#include "ocs_status/code.h"

namespace ocs {
namespace algo {

struct TaskParams {
    //! The task's name, at most 15 characters.
    const char* id { nullptr };

    //! Stack size, in bytes.
    size_t stack_size { 0 };

    //! Task priority. The higher the value, the higher the priority it'll have.
    UBaseType_t priority { tskIDLE_PRIORITY };

    //! The core to run the task on, 0 or 1. By default the task runs on any core.
    BaseType_t core { tskNO_AFFINITY };

    //! Place the stack in the PSRAM instead of the internal RAM. Such a task can't
    //! read or write the flash through the flash API, e.g. NVS or partitions: the PSRAM
    //! isn't available during these operations.
    bool psram { false };
};

struct TaskOps {
    //! Create a task from @p params, which runs @p func with @p arg.
    //!
    //! @return
    //!  - NoMem if there is no memory for the task.
    static status::StatusCode
    create(const TaskParams& params, TaskFunction_t func, void* arg);
};

} // namespace algo
} // namespace ocs
