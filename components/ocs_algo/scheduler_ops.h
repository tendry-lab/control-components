/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "ocs_scheduler/ifunc_scheduler.h"
#include "ocs_status/code.h"

namespace ocs {
namespace algo {

struct SchedulerOps {
    //! Run @p func on the task of @p func_scheduler and wait for its result.
    //!
    //! @remarks
    //!  - Blocks until @p func is executed, so it can safely capture local variables by
    //!    reference.
    //!  - Shouldn't be called from the task of @p func_scheduler: it waits for itself
    //!    forever.
    //!
    //! @return
    //!  - Error if @p func can't be scheduled.
    //!  - Result of @p func otherwise.
    static status::StatusCode run_on(scheduler::IFuncScheduler& func_scheduler,
                                     scheduler::IFuncScheduler::Func func);
};

} // namespace algo
} // namespace ocs
