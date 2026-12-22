/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "esp_http_client.h"

#include "ocs_core/noncopyable.h"
#include "ocs_http/iclient.h"
#include "ocs_system/iarena.h"

namespace ocs {
namespace http {

//! HTTP client on top of esp_http_client.
//!
//! @remarks
//!  - HTTPS servers are verified with the ESP-IDF certificate bundle.
//!  - Each request opens a new connection.
//!  - Not thread-safe.
class Client : public IClient, private core::NonCopyable<> {
public:
    struct Params {
        //! Network timeout, in milliseconds.
        int timeout_ms { 20 * 1000 };

        //! Size of the receive buffer, in bytes.
        int rx_buffer_size { 2048 };

        //! Size of the transmit buffer, in bytes.
        int tx_buffer_size { 2048 };

        //! Size of the part of the body that is read and sent at once, in bytes.
        size_t chunk_size { 1024 };
    };

    //! Initialize.
    //!
    //! @params
    //!  - @p arena to allocate the buffer for the body.
    //!  - @p params - various client settings.
    Client(system::IArena& arena, Params params);

    //! Send POST request and read the response.
    status::StatusCode
    post(StatusCode& status, core::ByteWriter& response, const Request& request) override;

private:
    status::StatusCode write_body_(esp_http_client_handle_t client,
                                   const Request& request);
    status::StatusCode read_response_(StatusCode& status,
                                      core::ByteWriter& response,
                                      esp_http_client_handle_t client);

    const Params params_;

    system::UniquePtr<uint8_t[]> chunk_;
};

} // namespace http
} // namespace ocs
