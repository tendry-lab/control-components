/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "esp_partition.h"

#include "ocs_core/noncopyable.h"
#include "ocs_system/ipartition.h"

namespace ocs {
namespace system {

//! ESP-IDF partition API wrapper.
//!
//! @ref
//!  https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/storage/partition.html
//!
//! @remarks
//!  The stack of the calling task should be in the internal RAM.
class Partition : public IPartition, private core::NonCopyable<> {
public:
    //! Initialize.
    //!
    //! @params
    //!  - @p type - partition type.
    //!  - @p subtype - partition subtype.
    //!  - @p partname - partition name.
    Partition(esp_partition_type_t type,
              esp_partition_subtype_t subtype,
              const char* partname);

    //! Return the partition size, in bytes.
    size_t get_size() const override;

    //! Return the size of the smallest erasable block, in bytes.
    size_t get_sector_size() const override;

    //! Read data from the partition.
    status::StatusCode read(uint8_t* buf, size_t offset, size_t len) override;

    //! Write data to the partition.
    status::StatusCode write(size_t offset, const uint8_t* buf, size_t len) override;

    //! Erase the range of the partition.
    status::StatusCode erase(size_t offset, size_t len) override;

private:
    const esp_partition_t* partition_ { nullptr };
};

} // namespace system
} // namespace ocs
