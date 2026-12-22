/*
 * SPDX-FileCopyrightText: 2025-2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <memory>

#include "esp_http_client.h"

namespace ocs {
namespace http {

//! Close the connection and free the client.
//!
//! @remarks
//!  Failures are logged, the client is always freed.
struct ClientDeleter {
    void operator()(esp_http_client_handle_t client) const;
};

using ClientSharedPtr =
    std::shared_ptr<std::remove_pointer<esp_http_client_handle_t>::type>;

using ClientUniquePtr =
    std::unique_ptr<std::remove_pointer<esp_http_client_handle_t>::type, ClientDeleter>;

ClientSharedPtr make_client_shared(esp_http_client_config_t& config);
ClientUniquePtr make_client_unique(esp_http_client_config_t& config);

} // namespace http
} // namespace ocs
