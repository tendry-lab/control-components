/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstring>

#include "unity.h"

#include "ocs_core/byte_stream_reader.h"

namespace ocs {
namespace core {

TEST_CASE("Byte stream reader: read: by parts", "[byte_stream_reader], [ocs_core]") {
    const uint8_t data[] = { 1, 2, 3 };
    ByteStreamReader reader(data, sizeof(data));
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.begin());

    uint8_t buf[2] {};

    ByteWriter first(buf, sizeof(buf));
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.read(first));
    TEST_ASSERT_EQUAL(2, first.get_len());
    TEST_ASSERT_EQUAL(0, memcmp(data, buf, sizeof(buf)));

    ByteWriter second(buf, sizeof(buf));
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.read(second));
    TEST_ASSERT_EQUAL(1, second.get_len());
    TEST_ASSERT_EQUAL(3, buf[0]);

    ByteWriter third(buf, sizeof(buf));
    TEST_ASSERT_EQUAL(status::StatusCode::NoData, reader.read(third));
    TEST_ASSERT_EQUAL(0, third.get_len());

    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.end());
}

TEST_CASE("Byte stream reader: read: add bytes after the written ones",
          "[byte_stream_reader], [ocs_core]") {
    const uint8_t data[] = { 1, 2 };
    ByteStreamReader reader(data, sizeof(data));
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.begin());

    uint8_t buf[4] {};
    ByteWriter writer(buf, sizeof(buf));
    TEST_ASSERT_TRUE(writer.write_u8(0xAA));
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.read(writer));

    const uint8_t want[] = { 0xAA, 1, 2, 0 };
    TEST_ASSERT_EQUAL(3, writer.get_len());
    TEST_ASSERT_EQUAL(0, memcmp(want, buf, sizeof(want)));
}

TEST_CASE("Byte stream reader: read: full writer: keep the bytes",
          "[byte_stream_reader], [ocs_core]") {
    const uint8_t data[] = { 1 };
    ByteStreamReader reader(data, sizeof(data));
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.begin());

    uint8_t buf[1] {};
    ByteWriter writer(buf, sizeof(buf));
    TEST_ASSERT_TRUE(writer.write_u8(0xAA));
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.read(writer));
    TEST_ASSERT_EQUAL(0xAA, buf[0]);

    writer.resize(0);
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.read(writer));
    TEST_ASSERT_EQUAL(1, buf[0]);
}

TEST_CASE("Byte stream reader: read: no data if it's empty",
          "[byte_stream_reader], [ocs_core]") {
    ByteStreamReader reader(nullptr, 0);
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.begin());

    uint8_t buf[1] {};
    ByteWriter writer(buf, sizeof(buf));
    TEST_ASSERT_EQUAL(status::StatusCode::NoData, reader.read(writer));
}

TEST_CASE("Byte stream reader: read: from the first byte after cancel and end",
          "[byte_stream_reader], [ocs_core]") {
    const uint8_t data[] = { 1, 2 };
    ByteStreamReader reader(data, sizeof(data));

    uint8_t buf[1] {};
    ByteWriter writer(buf, sizeof(buf));

    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.begin());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.read(writer));
    TEST_ASSERT_EQUAL(1, buf[0]);

    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.cancel());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.begin());

    buf[0] = 0;
    writer.resize(0);
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.read(writer));
    TEST_ASSERT_EQUAL(1, buf[0]);

    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.end());
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.begin());

    buf[0] = 0;
    writer.resize(0);
    TEST_ASSERT_EQUAL(status::StatusCode::OK, reader.read(writer));
    TEST_ASSERT_EQUAL(1, buf[0]);
}

} // namespace core
} // namespace ocs
