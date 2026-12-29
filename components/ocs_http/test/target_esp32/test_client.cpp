/*
 * SPDX-FileCopyrightText: 2026 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>

#include "freertos/FreeRTOS.h"
#include "unity.h"

#ifdef CONFIG_OCS_TEST_UNIT_WIFI_STA_ENABLED

#include "ocs_http/router.h"
#include "ocs_http/target_esp32/client.h"
#include "ocs_http/target_esp32/server.h"
#include "ocs_net/fanout_network_handler.h"
#include "ocs_net/ip_addr_to_str.h"
#include "ocs_net/target_esp32/sta_network.h"
#include "ocs_status/macros.h"
#include "ocs_storage/target_esp32/flash_initializer.h"
#include "ocs_system/guard_arena.h"
#include "ocs_system/heap_arena.h"
#include "ocs_test/memory_storage.h"

namespace ocs {
namespace http {

namespace {

//! Reply with the size of the request body.
class TestHandler : public IHandler {
public:
    status::StatusCode serve_http(IResponseWriter& w, IRequest& r) override {
        size_t total = 0;

        while (total < r.get_content_length()) {
            uint8_t buf[256] {};
            size_t size = 0;

            OCS_STATUS_RETURN_ON_ERROR(r.read(size, buf, sizeof(buf)));
            if (!size) {
                break;
            }

            total += size;
        }

        char response[32] {};
        snprintf(response, sizeof(response), "%zu", total);

        OCS_STATUS_RETURN_ON_ERROR(w.get_header().set("Content-Type", "text/plain"));
        OCS_STATUS_RETURN_ON_ERROR(w.write_status(StatusCode::Created));

        return w.write(response, strlen(response));
    }
};

class TestStreamReader : public core::IStreamReader, private core::NonCopyable<> {
public:
    TestStreamReader(size_t size, size_t chunk_size)
        : size_(size)
        , chunk_size_(chunk_size) {
    }

    status::StatusCode begin() override {
        pos_ = 0;
        ++begin_count;

        return status::StatusCode::OK;
    }

    status::StatusCode end() override {
        ++end_count;

        return status::StatusCode::OK;
    }

    status::StatusCode cancel() override {
        ++cancel_count;

        return status::StatusCode::OK;
    }

    status::StatusCode read(core::ByteWriter& writer) override {
        if (pos_ == size_) {
            return status::StatusCode::NoData;
        }

        const std::string data(std::min(chunk_size_, size_ - pos_), 'a');
        pos_ += writer.write(reinterpret_cast<const uint8_t*>(data.data()), data.size());

        return status::StatusCode::OK;
    }

    size_t begin_count { 0 };
    size_t end_count { 0 };
    size_t cancel_count { 0 };

private:
    const size_t size_ { 0 };
    const size_t chunk_size_ { 0 };

    size_t pos_ { 0 };
};

class TestEnv : private core::NonCopyable<> {
public:
    //! Start the network and the server.
    TestEnv()
        : server_(router_, Server::Params {}) {
        router_.add(IRequest::Method::Post, path_, http_handler_);

        { // Configure the network first.
            net::StaNetworkConfig config(storage_);
            configASSERT(config.configure(1, CONFIG_OCS_TEST_UNIT_WIFI_STA_SSID,
                                          CONFIG_OCS_TEST_UNIT_WIFI_STA_PASSWORD)
                         == status::StatusCode::OK);
        }

        config_.emplace(storage_);
        network_.emplace(network_handler_, *config_);

        configASSERT(network_->start() == status::StatusCode::OK);
        configASSERT(network_->wait() == status::StatusCode::OK);
        configASSERT(server_.start() == status::StatusCode::OK);
    }

    //! Stop the server and the network.
    ~TestEnv() {
        configASSERT(server_.stop() == status::StatusCode::OK);
        configASSERT(network_->stop() == status::StatusCode::OK);
    }

    //! Format the URL of @p path on the server.
    void format_url(char* buf, size_t size, const char* path) const {
        net::ip_addr_to_str ip_addr_str(network_->get_info().ip_addr);
        snprintf(buf, size, "http://%s%s", ip_addr_str.c_str(), path);
    }

    //! Format the URL of the TestHandler.
    void format_url(char* buf, size_t size) const {
        format_url(buf, size, path_);
    }

private:
    static constexpr const char* path_ = "/upload";

    Router router_;
    Server server_;
    TestHandler http_handler_;

    storage::FlashInitializer flash_initializer_;
    net::FanoutNetworkHandler network_handler_;
    test::MemoryStorage storage_;

    std::optional<net::StaNetworkConfig> config_;
    std::optional<net::StaNetwork> network_;
};

} // namespace

TEST_CASE("HTTP client: body larger than chunk", "[client], [ocs_http]") {
    TestEnv env;

    char url[64] {};
    env.format_url(url, sizeof(url));

    system::HeapArena heap_arena;
    system::GuardArena arena(heap_arena);

    Client client(arena,
                  Client::Params {
                      .chunk_size = 100,
                  });

    const IClient::Header headers[] = {
        { "Content-Type", "application/cbor" },
    };

    // Parts smaller than a chunk.
    TestStreamReader body(1234, 30);

    IClient::Request request;
    request.url = url;
    request.headers = headers;
    request.header_count = 1;
    request.content_length = 1234;
    request.body = &body;

    StatusCode status = StatusCode::OK;
    uint8_t buf[16] {};
    core::ByteWriter response(buf, sizeof(buf));

    TEST_ASSERT_EQUAL(status::StatusCode::OK, client.post(status, response, request));
    TEST_ASSERT_EQUAL(StatusCode::Created, status);
    TEST_ASSERT_EQUAL(4, response.get_len());
    TEST_ASSERT_EQUAL_MEMORY("1234", buf, 4);

    TEST_ASSERT_EQUAL(1, body.begin_count);
    TEST_ASSERT_EQUAL(1, body.end_count);
    TEST_ASSERT_EQUAL(0, body.cancel_count);
}

TEST_CASE("HTTP client: no body, response larger than buffer", "[client], [ocs_http]") {
    TestEnv env;

    char url[64] {};
    env.format_url(url, sizeof(url));

    system::HeapArena heap_arena;
    system::GuardArena arena(heap_arena);

    Client client(arena, Client::Params {});

    IClient::Request request;
    request.url = url;

    StatusCode status = StatusCode::OK;
    uint8_t buf[1] {};
    core::ByteWriter response(buf, sizeof(buf));

    TEST_ASSERT_EQUAL(status::StatusCode::OK, client.post(status, response, request));
    TEST_ASSERT_EQUAL(StatusCode::Created, status);
    TEST_ASSERT_EQUAL(1, response.get_len());
    TEST_ASSERT_EQUAL('0', buf[0]);
}

TEST_CASE("HTTP client: body shorter than content length", "[client], [ocs_http]") {
    TestEnv env;

    char url[64] {};
    env.format_url(url, sizeof(url));

    system::HeapArena heap_arena;
    system::GuardArena arena(heap_arena);

    Client client(arena, Client::Params {});

    TestStreamReader body(10, 10);

    IClient::Request request;
    request.url = url;
    request.content_length = 20;
    request.body = &body;

    StatusCode status = StatusCode::OK;
    uint8_t buf[16] {};
    core::ByteWriter response(buf, sizeof(buf));

    TEST_ASSERT_EQUAL(status::StatusCode::Error, client.post(status, response, request));
    TEST_ASSERT_EQUAL(1, body.cancel_count);
    TEST_ASSERT_EQUAL(0, body.end_count);
}

TEST_CASE("HTTP client: unknown path", "[client], [ocs_http]") {
    TestEnv env;

    char url[64] {};
    env.format_url(url, sizeof(url), "/unknown");

    system::HeapArena heap_arena;
    system::GuardArena arena(heap_arena);

    Client client(arena, Client::Params {});

    IClient::Request request;
    request.url = url;

    StatusCode status = StatusCode::OK;
    uint8_t buf[64] {};
    core::ByteWriter response(buf, sizeof(buf));

    TEST_ASSERT_EQUAL(status::StatusCode::OK, client.post(status, response, request));
    TEST_ASSERT_EQUAL(StatusCode::NotFound, status);
}

} // namespace http
} // namespace ocs

#endif // CONFIG_OCS_TEST_UNIT_WIFI_STA_ENABLED
