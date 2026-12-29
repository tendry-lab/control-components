/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <algorithm>
#include <cinttypes>

#include "esp_crt_bundle.h"

#include "ocs_core/freertos.h"
#include "ocs_core/log.h"
#include "ocs_http/target_esp32/client.h"
#include "ocs_http/target_esp32/client_builder.h"
#include "ocs_status/code_to_str.h"
#include "ocs_status/macros.h"

namespace ocs {
namespace http {

namespace {

const char* log_tag = "http_client";

} // namespace

Client::Client(system::IArena& arena, Params params)
    : params_(params) {
    configASSERT(params_.chunk_size);

    chunk_ = system::make_unique_ptr<uint8_t[]>(arena, params_.chunk_size);
    configASSERT(chunk_);
}

status::StatusCode
Client::post(StatusCode& status, core::ByteWriter& response, const Request& request) {
    configASSERT(request.url);
    configASSERT(request.body || !request.content_length);
    configASSERT(request.headers || !request.header_count);

    esp_http_client_config_t config {};
    config.url = request.url;
    config.method = HTTP_METHOD_POST;
    config.timeout_ms = params_.timeout_ms;
    config.buffer_size = params_.rx_buffer_size;
    config.buffer_size_tx = params_.tx_buffer_size;
    config.crt_bundle_attach = esp_crt_bundle_attach;

    auto client = make_client_unique(config);
    if (!client) {
        ocs_loge(log_tag, "esp_http_client_init(): url=%s", request.url);

        return status::StatusCode::NoMem;
    }

    for (size_t n = 0; n < request.header_count; ++n) {
        const auto err = esp_http_client_set_header(client.get(), request.headers[n].key,
                                                    request.headers[n].value);
        if (err != ESP_OK) {
            ocs_loge(log_tag, "esp_http_client_set_header(): key=%s err=%s",
                     request.headers[n].key, esp_err_to_name(err));

            return status::StatusCode::Error;
        }
    }

    const auto err =
        esp_http_client_open(client.get(), static_cast<int>(request.content_length));
    if (err != ESP_OK) {
        ocs_loge(log_tag, "esp_http_client_open(): url=%s err=%s", request.url,
                 esp_err_to_name(err));

        return status::StatusCode::Error;
    }

    OCS_STATUS_RETURN_ON_ERROR(write_body_(client.get(), request));

    return read_response_(status, response, client.get());
}

status::StatusCode Client::write_body_(esp_http_client_handle_t client,
                                       const Request& request) {
    if (!request.content_length) {
        return status::StatusCode::OK;
    }

    core::IStreamReader& body = *request.body;

    auto code = body.begin();
    if (code != status::StatusCode::OK) {
        ocs_loge(log_tag, "failed to begin body reading: %s", status::code_to_str(code));

        return code;
    }

    for (size_t offset = 0; offset < request.content_length;) {
        core::ByteWriter chunk(
            chunk_.get(), std::min(params_.chunk_size, request.content_length - offset));

        code = body.read(chunk);

        const size_t size = chunk.get_len();
        if (code == status::StatusCode::OK && !size) {
            code = status::StatusCode::NoData;
        }
        if (code != status::StatusCode::OK) {
            ocs_loge(log_tag, "failed to read body: offset=%zu len=%zu: %s", offset,
                     request.content_length, status::code_to_str(code));

            const auto cancel_code = body.cancel();
            if (cancel_code != ocs::status::StatusCode::OK) {
                ocs_loge(log_tag, "failed to cancel body on read failure: %s",
                         status::code_to_str(code));
            }

            return code == status::StatusCode::NoData ? status::StatusCode::Error : code;
        }

        const int written = esp_http_client_write(
            client, reinterpret_cast<const char*>(chunk_.get()), static_cast<int>(size));
        if (written != static_cast<int>(size)) {
            ocs_loge(log_tag, "esp_http_client_write(): offset=%zu want=%zu got=%d",
                     offset, size, written);

            const auto cancel_code = body.cancel();
            if (cancel_code != ocs::status::StatusCode::OK) {
                ocs_loge(log_tag, "failed to cancel body on write failure: %s",
                         status::code_to_str(code));
            }

            return status::StatusCode::Error;
        }

        offset += size;
    }

    return body.end();
}

status::StatusCode Client::read_response_(StatusCode& status,
                                          core::ByteWriter& response,
                                          esp_http_client_handle_t client) {
    const int64_t content_length = esp_http_client_fetch_headers(client);
    if (content_length < 0) {
        ocs_loge(log_tag, "esp_http_client_fetch_headers(): %" PRId64, content_length);

        return status::StatusCode::Error;
    }

    status = static_cast<StatusCode>(esp_http_client_get_status_code(client));

    while (true) {
        const int len =
            esp_http_client_read(client, reinterpret_cast<char*>(chunk_.get()),
                                 static_cast<int>(params_.chunk_size));
        if (len < 0) {
            ocs_loge(log_tag, "esp_http_client_read(): %d", len);

            return status::StatusCode::Error;
        }
        if (len == 0) {
            break;
        }

        response.write(chunk_.get(), len);
    }

    return status::StatusCode::OK;
}

} // namespace http
} // namespace ocs
