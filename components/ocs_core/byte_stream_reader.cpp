/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include "ocs_core/byte_stream_reader.h"
#include "ocs_core/freertos.h"

namespace ocs {
namespace core {

ByteStreamReader::ByteStreamReader(const uint8_t* data, size_t size)
    : size_(size)
    , data_(data) {
    configASSERT(data_ || !size_);
}

status::StatusCode ByteStreamReader::begin() {
    return status::StatusCode::OK;
}

status::StatusCode ByteStreamReader::end() {
    offset_ = 0;

    return status::StatusCode::OK;
}

status::StatusCode ByteStreamReader::cancel() {
    offset_ = 0;

    return status::StatusCode::OK;
}

status::StatusCode ByteStreamReader::read(ByteWriter& writer) {
    if (offset_ == size_) {
        return status::StatusCode::NoData;
    }

    offset_ += writer.write(data_ + offset_, size_ - offset_);

    return status::StatusCode::OK;
}

} // namespace core
} // namespace ocs
