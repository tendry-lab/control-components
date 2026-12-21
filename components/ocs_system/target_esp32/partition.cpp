/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include "ocs_system/target_esp32/partition.h"
#include "ocs_core/freertos.h"
#include "ocs_core/log.h"

namespace ocs {
namespace system {

namespace {

const char* log_tag = "partition";

} // namespace

Partition::Partition(esp_partition_type_t type,
                     esp_partition_subtype_t subtype,
                     const char* partname) {
    partition_ = esp_partition_find_first(type, subtype, partname);
    configASSERT(partition_);
}

size_t Partition::get_size() const {
    return partition_->size;
}

size_t Partition::get_sector_size() const {
    return partition_->erase_size;
}

status::StatusCode Partition::read(uint8_t* buf, size_t offset, size_t len) {
    const auto err = esp_partition_read(partition_, offset, buf, len);
    if (err != ESP_OK) {
        ocs_loge(log_tag, "esp_partition_read(): offset=%zu len=%zu err=%s", offset, len,
                 esp_err_to_name(err));

        return status::StatusCode::Error;
    }

    return status::StatusCode::OK;
}

status::StatusCode Partition::write(size_t offset, const uint8_t* buf, size_t len) {
    const auto err = esp_partition_write(partition_, offset, buf, len);
    if (err != ESP_OK) {
        ocs_loge(log_tag, "esp_partition_write(): offset=%zu len=%zu err=%s", offset, len,
                 esp_err_to_name(err));

        return status::StatusCode::Error;
    }

    return status::StatusCode::OK;
}

status::StatusCode Partition::erase(size_t offset, size_t len) {
    const auto err = esp_partition_erase_range(partition_, offset, len);
    if (err != ESP_OK) {
        ocs_loge(log_tag, "esp_partition_erase_range(): offset=%zu len=%zu err=%s",
                 offset, len, esp_err_to_name(err));

        return status::StatusCode::Error;
    }

    return status::StatusCode::OK;
}

} // namespace system
} // namespace ocs
