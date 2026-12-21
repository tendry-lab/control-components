/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <algorithm>
#include <cstring>

#include "ocs_core/freertos.h"
#include "ocs_status/macros.h"
#include "ocs_test/memory_partition.h"

namespace ocs {
namespace test {

MemoryPartition::MemoryPartition(size_t size, size_t sector_size)
    : sector_size_(sector_size)
    , data_(size, 0xFF) {
    configASSERT(sector_size);
    configASSERT(size % sector_size == 0);
}

size_t MemoryPartition::get_size() const {
    return data_.size();
}

size_t MemoryPartition::get_sector_size() const {
    return sector_size_;
}

status::StatusCode MemoryPartition::read(uint8_t* buf, size_t offset, size_t len) {
    OCS_STATUS_RETURN_ON_ERROR(read_status);
    OCS_STATUS_RETURN_ON_FALSE(in_range_(offset, len), status::StatusCode::InvalidArg);

    memcpy(buf, data_.data() + offset, len);

    return status::StatusCode::OK;
}

status::StatusCode MemoryPartition::write(size_t offset, const uint8_t* buf, size_t len) {
    OCS_STATUS_RETURN_ON_ERROR(write_status);
    OCS_STATUS_RETURN_ON_FALSE(in_range_(offset, len), status::StatusCode::InvalidArg);

    const size_t count = std::min(len, write_limit);

    for (size_t n = 0; n < count; ++n) {
        data_[offset + n] &= buf[n];
    }

    if (write_limit != SIZE_MAX) {
        write_limit -= count;
    }

    return count == len ? status::StatusCode::OK : status::StatusCode::Error;
}

status::StatusCode MemoryPartition::erase(size_t offset, size_t len) {
    OCS_STATUS_RETURN_ON_ERROR(erase_status);
    OCS_STATUS_RETURN_ON_FALSE(in_range_(offset, len), status::StatusCode::InvalidArg);
    OCS_STATUS_RETURN_ON_FALSE(offset % sector_size_ == 0 && len % sector_size_ == 0,
                               status::StatusCode::InvalidArg);

    std::fill_n(data_.begin() + offset, len, 0xFF);

    return status::StatusCode::OK;
}

bool MemoryPartition::in_range_(size_t offset, size_t len) const {
    return offset <= data_.size() && len <= data_.size() - offset;
}

} // namespace test
} // namespace ocs
