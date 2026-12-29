/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include "ocs_algo/byte_ops.h"

namespace ocs {
namespace algo {

size_t ByteOps::get_left(const core::ByteWriter& writer) {
    return writer.get_cap() - writer.get_len();
}

size_t ByteOps::move_bytes(core::ByteWriter& writer, core::ByteReader& reader) {
    return reader.discard(writer.write(reader.get_data(), reader.get_len()));
}

} // namespace algo
} // namespace ocs
