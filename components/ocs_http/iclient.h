/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <cstddef>

#include "ocs_core/byte_writer.h"
#include "ocs_core/istream_reader.h"
#include "ocs_http/status_code.h"
#include "ocs_status/code.h"

namespace ocs {
namespace http {

//! HTTP client.
class IClient {
public:
    //! HTTP header.
    struct Header {
        //! Header name.
        const char* key { nullptr };

        //! Header value.
        const char* value { nullptr };
    };

    //! HTTP request.
    struct Request {
        //! Full URL, scheme, host and path.
        const char* url { nullptr };

        //! Request headers, @p header_count items.
        const Header* headers { nullptr };

        //! Number of request headers.
        size_t header_count { 0 };

        //! Body size, in bytes.
        size_t content_length { 0 };

        //! Body, read in parts until @p content_length bytes are read. nullptr if
        //! @p content_length is 0.
        core::IStreamReader* body { nullptr };
    };

    //! Destroy.
    virtual ~IClient() = default;

    //! Send POST request and read the response.
    //!
    //! @params
    //!  - @p status - response status code.
    //!  - @p response - response body, the bytes that don't fit are dropped.
    //!  - @p request - request to send.
    //!
    //! @return
    //!  - OK if the response is received, whatever its status code.
    //!  - Error if the request can't be sent or the response can't be read.
    virtual status::StatusCode
    post(StatusCode& status, core::ByteWriter& response, const Request& request) = 0;
};

} // namespace http
} // namespace ocs
