/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <utility>

#include "ocs_algo/scheduler_ops.h"
#include "ocs_status/macros.h"

namespace ocs {
namespace algo {

status::StatusCode SchedulerOps::run_on(scheduler::IFuncScheduler& func_scheduler,
                                        scheduler::IFuncScheduler::Func func) {
    auto future = func_scheduler.add(std::move(func));
    OCS_STATUS_RETURN_ON_FALSE(future, status::StatusCode::Error);
    OCS_STATUS_RETURN_ON_ERROR(future->wait());

    return future->code();
}

} // namespace algo
} // namespace ocs
