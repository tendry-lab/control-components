/*
 * SPDX-FileCopyrightText: 2025-2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include "ocs_http/target_esp32/client_builder.h"
#include "ocs_core/log.h"

namespace ocs {
namespace http {

namespace {

const char* log_tag = "http_client_builder";

} // namespace

void ClientDeleter::operator()(esp_http_client_handle_t client) const {
    if (!client) {
        return;
    }

    auto err = esp_http_client_close(client);
    if (err != ESP_OK) {
        ocs_loge(log_tag, "esp_http_client_close(): %s", esp_err_to_name(err));
    }

    err = esp_http_client_cleanup(client);
    if (err != ESP_OK) {
        ocs_loge(log_tag, "esp_http_client_cleanup(): %s", esp_err_to_name(err));
    }
}

ClientSharedPtr make_client_shared(esp_http_client_config_t& config) {
    return ClientSharedPtr(esp_http_client_init(&config), ClientDeleter());
}

ClientUniquePtr make_client_unique(esp_http_client_config_t& config) {
    return ClientUniquePtr(esp_http_client_init(&config));
}

} // namespace http
} // namespace ocs
