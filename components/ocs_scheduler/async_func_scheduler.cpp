/*
 * SPDX-FileCopyrightText: 2025 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <utility>

#include "ocs_core/freertos.h"
#include "ocs_core/lock_guard.h"
#include "ocs_core/log.h"
#include "ocs_scheduler/async_func_scheduler.h"
#include "ocs_status/code_to_str.h"

namespace ocs {
namespace scheduler {

namespace {

const char* log_tag = "async_func_scheduler";

} // namespace

AsyncFuncScheduler::AsyncFuncScheduler(system::IArena& arena, size_t max_event_count)
    : max_event_count_(max_event_count)
    , arena_(arena) {
    configASSERT(max_event_count_);

    read_queue_ = ocs::system::make_shared_ptr<Queue>(arena);
    configASSERT(read_queue_);

    write_queue_ = ocs::system::make_shared_ptr<Queue>(arena);
    configASSERT(write_queue_);
}

status::StatusCode AsyncFuncScheduler::run() {
    {
        core::LockGuard lock(mu_);

        if (!write_queue_->size()) {
            return status::StatusCode::OK;
        }

        std::swap(write_queue_, read_queue_);
    }

    for (auto& fn : *read_queue_) {
        const auto code = fn();
        if (code != status::StatusCode::OK) {
            ocs_logw(log_tag, "failed to handle async event: %s",
                     status::code_to_str(code));
        }
    }

    read_queue_->clear();

    return status::StatusCode::OK;
}

AsyncFuncScheduler::FuturePtr AsyncFuncScheduler::add(AsyncFuncScheduler::Func func) {
    core::LockGuard lock(mu_);

    if (write_queue_->size() == max_event_count_) {
        return nullptr;
    }

    auto future = ocs::system::make_shared_ptr<core::Future>(arena_);
    if (!future) {
        return nullptr;
    }

    write_queue_->push_back([func = std::move(func), future]() {
        return future->notify(func());
    });

    return future;
}

} // namespace scheduler
} // namespace ocs
