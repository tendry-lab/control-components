/*
 * SPDX-FileCopyrightText: 2025 Tendry Lab
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstring>
#include <utility>

#include "ocs_core/freertos.h"
#include "ocs_core/log.h"
#include "ocs_io/gpio/target_esp32/gpio.h"
#include "ocs_sensor/ds18b20/resolution_to_str.h"
#include "ocs_sensor/ds18b20/store.h"
#include "ocs_status/code_to_str.h"
#include "ocs_status/macros.h"

namespace ocs {
namespace sensor {
namespace ds18b20 {

namespace {

const char* log_tag = "ds18b20_store";

} // namespace

Store::Store(system::IArena& arena, system::IRtDelayer& delayer, size_t max_event_count)
    : max_event_count_(max_event_count)
    , arena_(arena)
    , delayer_(delayer) {
    configASSERT(max_event_count_);
}

status::StatusCode Store::run() {
    for (auto& [gpio_num, node] : nodes_) {
        const auto code = node->run();
        if (code != status::StatusCode::OK) {
            ocs_logw(log_tag, "failed to handle events on the bus: gpio_num=%d code=%s",
                     static_cast<int>(gpio_num), status::code_to_str(code));
        }
    }

    return status::StatusCode::OK;
}

status::StatusCode Store::add(Sensor& sensor, io::gpio::GpioNum gpio_num) {
    NodePtr node = get_node_(gpio_num);
    if (!node) {
        node = add_node_(gpio_num);
    }
    configASSERT(node);

    return node->add(sensor);
}

scheduler::AsyncFuncScheduler::FuturePtr Store::schedule(io::gpio::GpioNum gpio_num,
                                                         Store::Func func) {
    NodePtr node = get_node_(gpio_num);
    if (!node) {
        return nullptr;
    }

    return node->schedule(std::move(func));
}

Store::NodePtr Store::get_node_(io::gpio::GpioNum gpio_num) {
    for (const auto& item : nodes_) {
        if (item.first == gpio_num) {
            return item.second;
        }
    }

    return nullptr;
}

Store::NodePtr Store::add_node_(io::gpio::GpioNum gpio_num) {
    auto node = ocs::system::make_shared_ptr<Node>(arena_, arena_, delayer_, gpio_num,
                                                   max_event_count_);
    if (!node) {
        return nullptr;
    }

    nodes_.push_back(std::make_pair(gpio_num, node));

    return node;
}

Store::Node::Node(system::IArena& arena,
                  system::IRtDelayer& delayer,
                  io::gpio::GpioNum gpio_num,
                  size_t max_event_count)
    : func_scheduler_(arena, max_event_count) {
    gpio_ = ocs::system::make_unique_ptr<io::gpio::Gpio>(arena, gpio_num, true);
    configASSERT(gpio_);

    // For timing selection, see reference:
    // https://www.analog.com/en/resources/technical-articles/1wire-communication-through-software.html
    bus_ = ocs::system::make_unique_ptr<onewire::Bus>(
        arena, delayer, *gpio_,
        onewire::Bus::Params {
            .reset_pulse_interval = system::Duration::microsecond * 480,
            .presence_pulse_interval = system::Duration::microsecond * 60,
            .write_slot_interval = system::Duration::microsecond * 60,
            .write_bit_interval = system::Duration::microsecond * 10,
            .write_recovery_interval = system::Duration::microsecond * 1,
            .read_slot_interval = system::Duration::microsecond * 60,
            .read_bit_init_interval = system::Duration::microsecond * 5,
            .read_bit_rc_interval = system::Duration::microsecond * 5,
            .read_recovery_interval = system::Duration::microsecond * 1,
        });
    configASSERT(bus_);
}

status::StatusCode Store::Node::run() {
    return func_scheduler_.run();
}

status::StatusCode Store::Node::add(Sensor& sensor) {
    for (auto& s : sensors_) {
        if (strcmp(s->id(), sensor.id()) == 0) {
            return status::StatusCode::InvalidArg;
        }
    }

    Sensor::Configuration configuration;
    auto code = sensor.read_configuration(configuration);
    if (code != status::StatusCode::OK) {
        if (code != status::StatusCode::NoData) {
            ocs_loge(log_tag, "failed to load sensor configuration: id=%s code=%s",
                     sensor.id(), status::code_to_str(code));
        }
    } else {
        code = sensor.write_configuration(*bus_, configuration);
        if (code != status::StatusCode::OK) {
            ocs_loge(log_tag, "failed to reload sensor configuration: id=%s code=%s",
                     sensor.id(), status::code_to_str(code));
        } else {
            ocs_logi(log_tag,
                     "reload sensor configuration: id=%s "
                     "serial_number=" DS_SENSOR_SERIAL_NUMBER_STR " resolution=%s",
                     sensor.id(),
                     DS_SENSOR_SERIAL_NUMBER_TO_STR(configuration.rom_code.serial_number),
                     resolution_to_str(configuration.resolution));
        }
    }

    sensors_.push_back(&sensor);

    return status::StatusCode::OK;
}

scheduler::AsyncFuncScheduler::FuturePtr Store::Node::schedule(Func func) {
    return func_scheduler_.add([this, func = std::move(func)]() {
        return func(*bus_, sensors_);
    });
}

} // namespace ds18b20
} // namespace sensor
} // namespace ocs
