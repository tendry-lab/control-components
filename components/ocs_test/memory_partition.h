/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstdint>
#include <vector>

#include "ocs_core/noncopyable.h"
#include "ocs_system/ipartition.h"

namespace ocs {
namespace test {

//! Partition in RAM that behaves like flash.
//!
//! @remarks
//!  - A write can only clear bits, an erase sets them back.
//!  - Out of range and unaligned operations are rejected.
class MemoryPartition : public system::IPartition, private core::NonCopyable<> {
public:
    //! Initialize.
    //!
    //! @params
    //!  - @p size - partition size, in bytes, a multiple of @p sector_size.
    //!  - @p sector_size - size of the smallest erasable block, in bytes.
    MemoryPartition(size_t size, size_t sector_size);

    size_t get_size() const override;
    size_t get_sector_size() const override;

    status::StatusCode read(uint8_t* buf, size_t offset, size_t len) override;
    status::StatusCode write(size_t offset, const uint8_t* buf, size_t len) override;
    status::StatusCode erase(size_t offset, size_t len) override;

    status::StatusCode read_status { status::StatusCode::OK };
    status::StatusCode write_status { status::StatusCode::OK };
    status::StatusCode erase_status { status::StatusCode::OK };

    //! Number of bytes that can still be written.
    //!
    //! @remarks
    //!  Set it to simulate a power loss: the write that exceeds the limit is cut off and
    //!  fails, the bytes before the limit are kept.
    size_t write_limit { SIZE_MAX };

private:
    bool in_range_(size_t offset, size_t len) const;

    const size_t sector_size_ { 0 };

    std::vector<uint8_t> data_;
};

} // namespace test
} // namespace ocs
