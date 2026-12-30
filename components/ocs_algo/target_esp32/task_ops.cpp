/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include "esp_heap_caps.h"
#include "freertos/idf_additions.h"

#include "ocs_algo/target_esp32/task_ops.h"

namespace ocs {
namespace algo {

status::StatusCode
TaskOps::create(const TaskParams& params, TaskFunction_t func, void* arg) {
    BaseType_t ret = pdFAIL;

    if (params.psram) {
        ret = xTaskCreatePinnedToCoreWithCaps(func, params.id, params.stack_size, arg,
                                              params.priority, nullptr, params.core,
                                              MALLOC_CAP_SPIRAM);
    } else {
        ret = xTaskCreatePinnedToCore(func, params.id, params.stack_size, arg,
                                      params.priority, nullptr, params.core);
    }

    if (ret != pdPASS) {
        return status::StatusCode::NoMem;
    }

    return status::StatusCode::OK;
}

} // namespace algo
} // namespace ocs
