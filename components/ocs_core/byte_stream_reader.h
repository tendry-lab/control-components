/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include "ocs_core/istream_reader.h"
#include "ocs_core/noncopyable.h"

namespace ocs {
namespace core {

//! Read the stream from the array of bytes.
class ByteStreamReader : public IStreamReader, private core::NonCopyable<> {
public:
    //! Initialize.
    //!
    //! @params
    //!  - @p data - bytes to read, should be valid until ByteStreamReader exists.
    //!  - @p size - number of bytes.
    ByteStreamReader(const uint8_t* data, size_t size);

    //! Begin reading.
    status::StatusCode begin() override;

    //! End reading, the next one starts from the first byte.
    status::StatusCode end() override;

    //! Start reading from the first byte.
    status::StatusCode cancel() override;

    //! Read bytes to @p writer until it's full or there are no bytes left.
    status::StatusCode read(ByteWriter& writer) override;

private:
    const size_t size_ { 0 };
    const uint8_t* data_ { nullptr };

    size_t offset_ { 0 };
};

} // namespace core
} // namespace ocs
