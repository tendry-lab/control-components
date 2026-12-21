/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstring>

#include "unity.h"

#include "ocs_system/target_esp32/partition.h"

namespace ocs {
namespace system {

TEST_CASE("Partition: erase, write, read", "[partition], [ocs_system]") {
    Partition partition(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "reserved");

    const size_t sector_size = partition.get_sector_size();
    TEST_ASSERT_GREATER_THAN(0, sector_size);
    TEST_ASSERT_EQUAL(0, partition.get_size() % sector_size);

    TEST_ASSERT_EQUAL(status::StatusCode::OK, partition.erase(0, sector_size));

    uint8_t buf[5] {};
    TEST_ASSERT_EQUAL(status::StatusCode::OK, partition.read(buf, 0, sizeof(buf)));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xFF, buf, sizeof(buf));

    const uint8_t data[] = { 1, 2, 3, 4, 5 };
    TEST_ASSERT_EQUAL(status::StatusCode::OK, partition.write(7, data, sizeof(data)));
    TEST_ASSERT_EQUAL(status::StatusCode::OK, partition.read(buf, 7, sizeof(buf)));
    TEST_ASSERT_EQUAL_MEMORY(data, buf, sizeof(data));

    TEST_ASSERT_EQUAL(status::StatusCode::OK, partition.erase(0, sector_size));
}

TEST_CASE("Partition: out of range operations fail", "[partition], [ocs_system]") {
    Partition partition(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "reserved");

    const size_t size = partition.get_size();
    uint8_t buf[4] {};

    TEST_ASSERT_NOT_EQUAL(status::StatusCode::OK, partition.read(buf, size, sizeof(buf)));
    TEST_ASSERT_NOT_EQUAL(status::StatusCode::OK,
                          partition.write(size, buf, sizeof(buf)));
    TEST_ASSERT_NOT_EQUAL(status::StatusCode::OK,
                          partition.erase(size, partition.get_sector_size()));
}

} // namespace system
} // namespace ocs
