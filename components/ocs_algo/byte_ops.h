/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstddef>

#include "ocs_core/byte_reader.h"
#include "ocs_core/byte_writer.h"

namespace ocs {
namespace algo {

struct ByteOps {
    //! Return the number of bytes that can still be written to @p writer.
    static size_t get_left(const core::ByteWriter& writer);

    //! Move bytes from @p reader to @p writer, as many as fit.
    //!
    //! @return
    //!  Number of moved bytes.
    static size_t move_bytes(core::ByteWriter& writer, core::ByteReader& reader);
};

} // namespace algo
} // namespace ocs
