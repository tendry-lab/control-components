/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include "ocs_status/code.h"

namespace ocs {
namespace system {

//! Random access to a flash partition.
//!
//! @remarks
//!  - Flash can only be erased in whole sectors.
//!  - A byte should be erased before it's written.
class IPartition {
public:
    //! Destroy.
    virtual ~IPartition() = default;

    //! Return the partition size, in bytes.
    virtual size_t get_size() const = 0;

    //! Return the size of the smallest erasable block, in bytes.
    virtual size_t get_sector_size() const = 0;

    //! Read data from the partition.
    //!
    //! @params
    //!  - @p buf - buffer to read to, should be at least @p len bytes long.
    //!  - @p offset - offset from the beginning of the partition, in bytes.
    //!  - @p len - number of bytes to read.
    virtual status::StatusCode read(uint8_t* buf, size_t offset, size_t len) = 0;

    //! Write data to the partition.
    //!
    //! @params
    //!  - @p offset - offset from the beginning of the partition, in bytes.
    //!  - @p buf - data to write, should be at least @p len bytes long.
    //!  - @p len - number of bytes to write.
    //!
    //! @remarks
    //!  The range should be erased first.
    virtual status::StatusCode write(size_t offset, const uint8_t* buf, size_t len) = 0;

    //! Erase the range of the partition.
    //!
    //! @params
    //!  - @p offset - offset from the beginning of the partition, in bytes.
    //!  - @p len - number of bytes to erase.
    //!
    //! @remarks
    //!  Both @p offset and @p len should be a multiple of the sector size.
    virtual status::StatusCode erase(size_t offset, size_t len) = 0;
};

} // namespace system
} // namespace ocs
