/*
 * SPDX-FileCopyrightText: 2025 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "ocs_core/byte_writer.h"
#include "ocs_status/code.h"

namespace ocs {
namespace core {

//! Stream reading process.
//!
//! @example
//!  status::StatusCode read_data(IStreamReader& reader, uint8_t* buf, size_t size) {
//!     if (const auto code = reader.begin(); code != status::StatusCode::OK) {
//!         return code;
//!     }
//!
//!     while (true) {
//!         ByteWriter writer(buf, size);
//!
//!         const auto code = reader.read(writer);
//!         if (code != status::StatusCode::OK) {
//!             if (code != status::StatusCode::NoData) {
//!                 // Optionally it's possible to cancel the process and retry it later.
//!                 return reader.cancel();
//!             }
//!
//!             break;
//!         }
//!
//!         // Handle writer.get_len() bytes of buf.
//!     }
//!
//!     return reader.end();
//!  }
class IStreamReader {
public:
    //! Destroy.
    virtual ~IStreamReader() = default;

    //! Begin stream reading.
    //!
    //! @notes
    //!  It should be possible to begin the process any number of times.
    virtual status::StatusCode begin() = 0;

    //! End stream reading.
    //!
    //! @notes
    //!  It should be possible to end the process any number of times.
    virtual status::StatusCode end() = 0;

    //! Cancel stream reading.
    //!
    //! @notes
    //!  - It should be possible to cancel the process any number of times.
    //!  - It should be possible to cancel the process at any time.
    //!  - If the process is canceled it should be started from the beginning.
    virtual status::StatusCode cancel() = 0;

    //! Read as many bytes as fit into the @p writer.
    //!
    //! @notes
    //!  - read() is allowed only when the process has been started via begin() call.
    //!
    //! @return
    //!  - NoData if there is nothing left to read.
    virtual status::StatusCode read(ByteWriter& writer) = 0;
};

} // namespace core
} // namespace ocs
