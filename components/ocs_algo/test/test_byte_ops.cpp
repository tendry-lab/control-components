/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstring>

#include "unity.h"

#include "ocs_algo/byte_ops.h"

namespace ocs {
namespace algo {

TEST_CASE("Byte ops: get left: bytes that can still be written",
          "[byte_ops], [ocs_algo]") {
    uint8_t buf[3] {};
    core::ByteWriter writer(buf, sizeof(buf));
    TEST_ASSERT_EQUAL(3, ByteOps::get_left(writer));

    TEST_ASSERT_TRUE(writer.write_u8(1));
    TEST_ASSERT_EQUAL(2, ByteOps::get_left(writer));

    writer.resize(sizeof(buf));
    TEST_ASSERT_EQUAL(0, ByteOps::get_left(writer));
}

TEST_CASE("Byte ops: move bytes: everything fits", "[byte_ops], [ocs_algo]") {
    const uint8_t read_buf[] = { 1, 2, 3 };
    core::ByteReader reader(read_buf, sizeof(read_buf));

    uint8_t write_buf[5] {};
    core::ByteWriter writer(write_buf, sizeof(write_buf));
    TEST_ASSERT_TRUE(writer.write_u8(0xAA));

    TEST_ASSERT_EQUAL(3, ByteOps::move_bytes(writer, reader));
    TEST_ASSERT_EQUAL(0, reader.get_len());
    TEST_ASSERT_EQUAL(4, writer.get_len());

    const uint8_t want[] = { 0xAA, 1, 2, 3, 0 };
    TEST_ASSERT_EQUAL(0, memcmp(want, write_buf, sizeof(want)));

    // Nothing left to read.
    TEST_ASSERT_EQUAL(0, ByteOps::move_bytes(writer, reader));
    TEST_ASSERT_EQUAL(4, writer.get_len());
}

TEST_CASE("Byte ops: move bytes: only a part fits", "[byte_ops], [ocs_algo]") {
    const uint8_t read_buf[] = { 1, 2, 3 };
    core::ByteReader reader(read_buf, sizeof(read_buf));

    uint8_t first_buf[2] {};
    core::ByteWriter first(first_buf, sizeof(first_buf));
    TEST_ASSERT_EQUAL(2, ByteOps::move_bytes(first, reader));
    TEST_ASSERT_EQUAL(1, first_buf[0]);
    TEST_ASSERT_EQUAL(2, first_buf[1]);

    // No space left: the reader keeps its bytes.
    TEST_ASSERT_EQUAL(0, ByteOps::move_bytes(first, reader));
    TEST_ASSERT_EQUAL(1, reader.get_len());

    uint8_t second_buf[2] {};
    core::ByteWriter second(second_buf, sizeof(second_buf));
    TEST_ASSERT_EQUAL(1, ByteOps::move_bytes(second, reader));
    TEST_ASSERT_EQUAL(3, second_buf[0]);
}

} // namespace algo
} // namespace ocs
