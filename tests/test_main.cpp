#include "scd4x/scd4x.hpp"

#include <cmath>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using TestFn = std::function<void()>;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void expect_close(double actual, double expected, double epsilon, const std::string& message) {
    if (std::fabs(actual - expected) > epsilon) {
        throw std::runtime_error(message + " actual=" + std::to_string(actual) + " expected=" + std::to_string(expected));
    }
}

std::vector<std::uint8_t> encode_words(std::initializer_list<std::uint16_t> words) {
    std::vector<std::uint8_t> bytes;
    bytes.reserve(words.size() * 3);

    auto crc8 = [](std::uint8_t msb, std::uint8_t lsb) {
        std::uint8_t result = scd4x::CRC8_INIT;
        const std::uint8_t buffer[2] = {msb, lsb};
        for (const auto byte : buffer) {
            result ^= byte;
            for (int bit = 0; bit < 8; ++bit) {
                if ((result & 0x80) != 0) {
                    result = static_cast<std::uint8_t>((result << 1) ^ scd4x::CRC8_POLYNOMIAL);
                } else {
                    result = static_cast<std::uint8_t>(result << 1);
                }
            }
        }
        return result;
    };

    for (const auto word : words) {
        const auto msb = static_cast<std::uint8_t>(word >> 8);
        const auto lsb = static_cast<std::uint8_t>(word & 0xFF);
        bytes.push_back(msb);
        bytes.push_back(lsb);
        bytes.push_back(crc8(msb, lsb));
    }
    return bytes;
}

std::shared_ptr<scd4x::MockI2cDevice> make_mock() {
    return std::make_shared<scd4x::MockI2cDevice>();
}

void queue_constructor_reads(const std::shared_ptr<scd4x::MockI2cDevice>& mock) {
    mock->queue_read(encode_words({0xF896, 0x9F07, 0x3BBE}));
}

scd4x::SCD4X make_sensor(const std::shared_ptr<scd4x::MockI2cDevice>& mock) {
    queue_constructor_reads(mock);
    return scd4x::SCD4X(scd4x::DEFAULT_I2C_ADDRESS, mock);
}

void test_constructor_sequence() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->queue_read(encode_words({0xF896, 0x9F07, 0x3BBE}));

    expect(sensor.get_serial_number() == 0xF8969F073BBEULL, "serial number mismatch");
    expect(mock->write_history().size() == 3, "expected stop + serial + serial writes");
    expect(mock->write_history().at(0) == std::vector<std::uint8_t>({0x3F, 0x86}), "stop command bytes mismatch");
    expect(mock->write_history().at(1) == std::vector<std::uint8_t>({0x36, 0x82}), "constructor serial command bytes mismatch");
    expect(mock->write_history().at(2) == std::vector<std::uint8_t>({0x36, 0x82}), "serial getter command bytes mismatch");
    expect(mock->delay_ms_history().at(0) == 500, "stop delay mismatch");
    expect(mock->delay_ms_history().at(1) == 1, "serial read delay mismatch");
}

void test_measure() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    mock->queue_read(encode_words({0x8000}));
    mock->queue_read(encode_words({0x8006}));
    mock->queue_read(encode_words({0x01F4, 0x6667, 0x5EB9}));

    const auto measurement = sensor.measure();
    expect(measurement.has_value(), "expected measurement");
    expect(measurement->co2_ppm == 500, "co2 mismatch");
    expect_close(measurement->temperature_c, 25.0, 0.02, "temperature mismatch");
    expect_close(measurement->relative_humidity_percent, 37.0, 0.02, "humidity mismatch");
    expect(sensor.co2_ppm() == 500, "cached co2 mismatch");
    expect(sensor.last_measurement().has_value(), "cached measurement missing");
    expect(mock->write_history().size() == 3, "measure write sequence mismatch");
    expect(mock->write_history().at(0) == std::vector<std::uint8_t>({0xE4, 0xB8}), "first data-ready command mismatch");
    expect(mock->write_history().at(1) == std::vector<std::uint8_t>({0xE4, 0xB8}), "second data-ready command mismatch");
    expect(mock->write_history().at(2) == std::vector<std::uint8_t>({0xEC, 0x05}), "read-measurement command mismatch");
    expect(mock->delay_ms_history() == std::vector<std::uint32_t>({1, 100, 1, 1}), "measure delay sequence mismatch");
}

void test_measure_non_blocking() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();
    mock->queue_read(encode_words({0x8000}));

    const auto measurement = sensor.measure(false);
    expect(!measurement.has_value(), "expected no measurement in non-blocking mode");
    expect(mock->write_history().size() == 1, "unexpected extra commands in non-blocking mode");
}

void test_measure_timeout() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    for (int i = 0; i < 11; ++i) {
        mock->queue_read(encode_words({0x8000}));
    }

    bool threw = false;
    try {
        (void)sensor.measure(true, std::chrono::seconds(1));
    } catch (const std::runtime_error&) {
        threw = true;
    }

    expect(threw, "expected timeout");
    expect(mock->write_history().size() == 11, "timeout data-ready call count mismatch");
}

void test_invalid_crc() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    mock->queue_read(std::vector<std::uint8_t>({0xF8, 0x96, 0x00}));
    bool threw = false;
    try {
        (void)sensor.data_ready();
    } catch (const std::runtime_error&) {
        threw = true;
    }
    expect(threw, "expected crc failure");
}

void test_set_temperature_offset() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    sensor.set_temperature_offset(5.4);
    expect(mock->write_history().at(0) == std::vector<std::uint8_t>({0x24, 0x1D, 0x07, 0xE6, 0x48}), "temperature offset write mismatch");
}

void test_get_temperature_offset() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    mock->queue_read(encode_words({0x0912}));
    expect_close(sensor.get_temperature_offset(), 6.19, 0.02, "temperature offset decode mismatch");
}

void test_altitude_and_asc() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    sensor.set_altitude(42);
    sensor.set_automatic_self_calibration_enabled(true);
    sensor.set_automatic_self_calibration_target(420);
    mock->queue_read(encode_words({42}));
    mock->queue_read(encode_words({1}));
    mock->queue_read(encode_words({420}));

    expect(sensor.get_altitude() == 42, "altitude mismatch");
    expect(sensor.get_automatic_self_calibration_enabled(), "asc mismatch");
    expect(sensor.get_automatic_self_calibration_target() == 420, "asc target mismatch");
    expect(mock->write_history().at(0) == std::vector<std::uint8_t>({0x24, 0x27, 0x00, 0x2A, 0xDC}), "set altitude bytes mismatch");
    expect(mock->write_history().at(1) == std::vector<std::uint8_t>({0x24, 0x16, 0x00, 0x01, 0xB0}), "set asc bytes mismatch");
    expect(mock->write_history().at(2) == std::vector<std::uint8_t>({0x24, 0x3A, 0x01, 0xA4, 0x4D}), "set asc target bytes mismatch");
}

void test_periodic_modes() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    sensor.start_periodic_measurement();
    sensor.start_periodic_measurement(true);

    expect(mock->write_history().at(0) == std::vector<std::uint8_t>({0x21, 0xB1}), "normal periodic command mismatch");
    expect(mock->write_history().at(1) == std::vector<std::uint8_t>({0x21, 0xAC}), "low power periodic command mismatch");
}

void test_reset_factory_self_test_persist() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    sensor.reset();
    sensor.factory_reset();
    mock->queue_read(encode_words({0}));
    sensor.self_test();
    sensor.persist_settings();

    expect(mock->write_history().at(0) == std::vector<std::uint8_t>({0x36, 0x46}), "reinit command mismatch");
    expect(mock->write_history().at(1) == std::vector<std::uint8_t>({0x3F, 0x86}), "factory reset stop command mismatch");
    expect(mock->write_history().at(2) == std::vector<std::uint8_t>({0x36, 0x32}), "factory reset command mismatch");
    expect(mock->write_history().at(3) == std::vector<std::uint8_t>({0x3F, 0x86}), "self test stop command mismatch");
    expect(mock->write_history().at(4) == std::vector<std::uint8_t>({0x36, 0x39}), "self test command mismatch");
    expect(mock->write_history().at(5) == std::vector<std::uint8_t>({0x36, 0x15}), "persist command mismatch");
    expect(mock->delay_ms_history() == std::vector<std::uint32_t>({30, 500, 1200, 500, 10000, 800}), "delay sequence mismatch");
}

void test_self_test_failure() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    mock->queue_read(encode_words({1}));
    bool threw = false;
    try {
        sensor.self_test();
    } catch (const std::runtime_error&) {
        threw = true;
    }
    expect(threw, "expected self test failure");
}

void test_extra_commands() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    mock->queue_read(encode_words({0x800A}));
    const auto correction = sensor.perform_forced_recalibration(400);
    mock->queue_read(encode_words({1013}));
    const auto ambient_pressure = sensor.get_ambient_pressure();
    mock->queue_read(encode_words({scd4x::SENSOR_VARIANT_SCD43 | 0x0441}));
    const auto variant = sensor.get_sensor_variant();
    sensor.measure_single_shot();
    sensor.measure_single_shot_rht_only();
    sensor.power_down();
    sensor.reinit();
    sensor.set_ambient_pressure(101300);
    sensor.set_automatic_self_calibration_initial_period(44);
    sensor.set_automatic_self_calibration_standard_period(156);
    mock->queue_read(encode_words({44}));
    mock->queue_read(encode_words({156}));
    expect(sensor.get_automatic_self_calibration_initial_period() == 44, "asc initial period mismatch");
    expect(sensor.get_automatic_self_calibration_standard_period() == 156, "asc standard period mismatch");

    expect(correction == 10, "forced recalibration correction mismatch");
    expect(ambient_pressure == 101300, "ambient pressure mismatch");
    expect(variant == scd4x::SensorVariant::SCD43, "sensor variant mismatch");
    expect(mock->write_history().at(0) == std::vector<std::uint8_t>({0x36, 0x2F, 0x01, 0x90, 0x4C}), "forced recalibration bytes mismatch");
    expect(mock->write_history().at(1) == std::vector<std::uint8_t>({0xE0, 0x00}), "ambient pressure read command mismatch");
    expect(mock->write_history().at(2) == std::vector<std::uint8_t>({0x20, 0x2F}), "sensor variant command mismatch");
    expect(mock->write_history().at(3) == std::vector<std::uint8_t>({0x21, 0x9D}), "single shot command mismatch");
    expect(mock->write_history().at(4) == std::vector<std::uint8_t>({0x21, 0x96}), "single shot rht command mismatch");
    expect(mock->write_history().at(5) == std::vector<std::uint8_t>({0x36, 0xE0}), "power down command mismatch");
    expect(mock->write_history().at(6) == std::vector<std::uint8_t>({0x36, 0x46}), "reinit command mismatch");
    expect(mock->write_history().at(7) == std::vector<std::uint8_t>({0xE0, 0x00, 0x03, 0xF5, 0xDB}), "ambient pressure bytes mismatch");
    expect(mock->write_history().at(8) == std::vector<std::uint8_t>({0x24, 0x45, 0x00, 0x2C, 0x7A}), "asc initial period bytes mismatch");
    expect(mock->write_history().at(9) == std::vector<std::uint8_t>({0x24, 0x4E, 0x00, 0x9C, 0xC5}), "asc standard period bytes mismatch");
}

void test_frc_failure() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    mock->queue_read(encode_words({0xFFFF}));
    bool threw = false;
    try {
        (void)sensor.perform_forced_recalibration(400);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    expect(threw, "expected frc failure");
}

void test_wake_up_ignores_nack() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);
    mock->clear_history();

    mock->set_present(false);
    sensor.wake_up();
    expect(mock->delay_ms_history() == std::vector<std::uint32_t>({30}), "wake-up delay mismatch");
}

void test_invalid_temperature_offset() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);

    bool threw = false;
    try {
        sensor.set_temperature_offset(-1.0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, "expected invalid argument for negative offset");
}

void test_invalid_ambient_pressure() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);

    bool threw = false;
    try {
        sensor.set_ambient_pressure(65000);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, "expected invalid argument for ambient pressure");
}

void test_invalid_asc_period() {
    auto mock = make_mock();
    auto sensor = make_sensor(mock);

    bool threw = false;
    try {
        sensor.set_automatic_self_calibration_initial_period(42);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, "expected invalid argument for asc period");
}

}  // namespace

int main() {
    const std::vector<std::pair<std::string, TestFn>> tests = {
        {"constructor_sequence", test_constructor_sequence},
        {"measure", test_measure},
        {"measure_non_blocking", test_measure_non_blocking},
        {"measure_timeout", test_measure_timeout},
        {"invalid_crc", test_invalid_crc},
        {"set_temperature_offset", test_set_temperature_offset},
        {"get_temperature_offset", test_get_temperature_offset},
        {"altitude_and_asc", test_altitude_and_asc},
        {"periodic_modes", test_periodic_modes},
        {"reset_factory_self_test_persist", test_reset_factory_self_test_persist},
        {"self_test_failure", test_self_test_failure},
        {"extra_commands", test_extra_commands},
        {"frc_failure", test_frc_failure},
        {"wake_up_ignores_nack", test_wake_up_ignores_nack},
        {"invalid_temperature_offset", test_invalid_temperature_offset},
        {"invalid_ambient_pressure", test_invalid_ambient_pressure},
        {"invalid_asc_period", test_invalid_asc_period},
    };

    std::size_t passed = 0;
    for (const auto& [name, test] : tests) {
        try {
            test();
            ++passed;
        } catch (const std::exception& error) {
            std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
            return 1;
        }
    }

    std::cout << "[PASS] " << passed << " tests\n";
    return 0;
}
