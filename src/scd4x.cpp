#include "scd4x/scd4x.hpp"

#include <array>
#include <cmath>
#include <sstream>
#include <stdexcept>

namespace scd4x {

namespace {

std::vector<std::uint8_t> make_command_frame(std::uint16_t command) {
    return {
        static_cast<std::uint8_t>(command >> 8),
        static_cast<std::uint8_t>(command & 0xFF),
    };
}

SensorVariant decode_sensor_variant(std::uint16_t raw_variant) {
    switch (raw_variant & SENSOR_VARIANT_MASK) {
        case SENSOR_VARIANT_SCD40:
            return SensorVariant::SCD40;
        case SENSOR_VARIANT_SCD41:
            return SensorVariant::SCD41;
        case SENSOR_VARIANT_SCD42:
            return SensorVariant::SCD42;
        case SENSOR_VARIANT_SCD43:
            return SensorVariant::SCD43;
        default:
            return SensorVariant::Unknown;
    }
}

}  // namespace

SCD4X::SCD4X(std::uint8_t address, std::shared_ptr<HardwareInterface> hardware)
    : address_(address), hardware_(std::move(hardware)) {
    if (!hardware_) {
#ifdef SCD4X_ENABLE_LINUX_I2C
        hardware_ = std::make_shared<LinuxI2cDev>(1);
#else
        throw std::runtime_error("No hardware backend provided and Linux I2C backend is unavailable");
#endif
    }

    stop_periodic_measurement();
    serial_number_ = get_serial_number();
}

void SCD4X::reset() {
    reinit();
}

void SCD4X::factory_reset() {
    stop_periodic_measurement();
    transact(FACTORY_RESET, std::nullopt, 0, std::chrono::duration_cast<std::chrono::microseconds>(FACTORY_RESET_DELAY));
}

void SCD4X::self_test() {
    stop_periodic_measurement();
    const auto response = transact(SELF_TEST, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(SELF_TEST_DELAY)).at(0);
    if (response > 0) {
        throw std::runtime_error("Self test failed");
    }
}

std::optional<Measurement> SCD4X::measure(bool blocking, std::chrono::milliseconds timeout) {
    auto elapsed = std::chrono::milliseconds::zero();
    while (!data_ready()) {
        if (!blocking) {
            return std::nullopt;
        }
        if (elapsed >= timeout) {
            throw std::runtime_error("Timeout waiting for data ready");
        }
        hardware_->delay_ms(static_cast<std::uint32_t>(POLL_INTERVAL.count()));
        elapsed += POLL_INTERVAL;
    }

    const auto response = transact(READ_MEASUREMENT, std::nullopt, 3, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY));
    Measurement measurement;
    measurement.co2_ppm = response.at(0);
    measurement.temperature_c = decode_temperature(response.at(1));
    measurement.relative_humidity_percent = decode_humidity(response.at(2));
    measurement.timestamp = std::chrono::system_clock::now();
    update_cached_measurement(measurement);
    return measurement;
}

bool SCD4X::data_ready() {
    return (transact(DATA_READY, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0) & DATA_READY_MASK) != 0;
}

std::uint64_t SCD4X::get_serial_number() {
    const auto response = transact(SERIAL_NUMBER, std::nullopt, 3, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY));
    serial_number_ = (static_cast<std::uint64_t>(response.at(0)) << 32) |
                     (static_cast<std::uint64_t>(response.at(1)) << 16) |
                     static_cast<std::uint64_t>(response.at(2));
    return serial_number_;
}

void SCD4X::start_periodic_measurement(bool low_power) {
    transact(low_power ? START_LOW_POWER_PERIODIC_MEASUREMENT : START_PERIODIC_MEASUREMENT);
}

void SCD4X::stop_periodic_measurement() {
    transact(STOP_PERIODIC_MEASUREMENT, std::nullopt, 0, std::chrono::duration_cast<std::chrono::microseconds>(STOP_DELAY));
}

void SCD4X::set_ambient_pressure(std::uint32_t ambient_pressure_pa) {
    transact(SET_PRESSURE, encode_ambient_pressure(ambient_pressure_pa));
}

std::uint32_t SCD4X::get_ambient_pressure() {
    return decode_ambient_pressure(
        transact(SET_PRESSURE, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0));
}

void SCD4X::set_temperature_offset(double temperature_offset_c) {
    transact(SET_TEMP_OFFSET, encode_temperature_offset(temperature_offset_c));
}

double SCD4X::get_temperature_offset() {
    return TEMPERATURE_SCALE * static_cast<double>(transact(GET_TEMP_OFFSET, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0)) / RAW_SIGNAL_SCALE;
}

void SCD4X::set_altitude(std::uint16_t altitude_meters) {
    transact(SET_ALTITUDE, altitude_meters);
}

std::uint16_t SCD4X::get_altitude() {
    return transact(GET_ALTITUDE, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0);
}

void SCD4X::set_automatic_self_calibration_enabled(bool enabled) {
    transact(SET_ASCE, static_cast<std::uint16_t>(enabled ? 1 : 0));
}

bool SCD4X::get_automatic_self_calibration_enabled() {
    return transact(GET_ASCE, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0) != 0;
}

void SCD4X::set_automatic_self_calibration_target(std::uint16_t asc_target_ppm) {
    transact(SET_ASC_TARGET, asc_target_ppm);
}

std::uint16_t SCD4X::get_automatic_self_calibration_target() {
    return transact(GET_ASC_TARGET, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0);
}

void SCD4X::persist_settings() {
    transact(PERSIST_SETTINGS, std::nullopt, 0, std::chrono::duration_cast<std::chrono::microseconds>(PERSIST_DELAY));
}

std::int32_t SCD4X::perform_forced_recalibration(std::uint16_t target_co2_ppm) {
    const auto raw = transact(FORCE_RECALIBRATION,
                              target_co2_ppm,
                              1,
                              std::chrono::duration_cast<std::chrono::microseconds>(FORCE_RECALIBRATION_DELAY)).at(0);
    if (raw == 0xFFFF) {
        throw std::runtime_error("Forced recalibration failed");
    }
    return static_cast<std::int32_t>(raw) - 0x8000;
}

void SCD4X::reinit() {
    transact(REINIT, std::nullopt, 0, std::chrono::duration_cast<std::chrono::microseconds>(RESET_DELAY));
}

SensorVariant SCD4X::get_sensor_variant() {
    return decode_sensor_variant(get_sensor_variant_raw());
}

std::uint16_t SCD4X::get_sensor_variant_raw() {
    return transact(GET_SENSOR_VARIANT, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0);
}

void SCD4X::measure_single_shot() {
    transact(MEASURE_SINGLE_SHOT, std::nullopt, 0, std::chrono::duration_cast<std::chrono::microseconds>(SINGLE_SHOT_DELAY));
}

void SCD4X::measure_single_shot_rht_only() {
    transact(MEASURE_SINGLE_SHOT_RHT_ONLY,
             std::nullopt,
             0,
             std::chrono::duration_cast<std::chrono::microseconds>(SINGLE_SHOT_RHT_ONLY_DELAY));
}

void SCD4X::power_down() {
    transact(POWER_DOWN, std::nullopt, 0, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY));
}

void SCD4X::wake_up() {
    try {
        hardware_->write(address_, make_command_frame(WAKE_UP));
    } catch (const std::runtime_error&) {
        // The wake-up command can NACK while still waking the sensor.
    }
    delay_for(std::chrono::duration_cast<std::chrono::microseconds>(WAKE_UP_DELAY));
}

void SCD4X::set_automatic_self_calibration_initial_period(std::uint16_t hours) {
    validate_asc_period(hours, "ASC initial period");
    transact(SET_ASC_INITIAL_PERIOD, hours);
}

std::uint16_t SCD4X::get_automatic_self_calibration_initial_period() {
    return transact(GET_ASC_INITIAL_PERIOD, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0);
}

void SCD4X::set_automatic_self_calibration_standard_period(std::uint16_t hours) {
    validate_asc_period(hours, "ASC standard period");
    transact(SET_ASC_STANDARD_PERIOD, hours);
}

std::uint16_t SCD4X::get_automatic_self_calibration_standard_period() {
    return transact(GET_ASC_STANDARD_PERIOD, std::nullopt, 1, std::chrono::duration_cast<std::chrono::microseconds>(READ_DELAY)).at(0);
}

std::uint16_t SCD4X::co2_ppm() const {
    return co2_ppm_;
}

double SCD4X::temperature_c() const {
    return temperature_c_;
}

double SCD4X::relative_humidity_percent() const {
    return relative_humidity_percent_;
}

const std::optional<std::chrono::system_clock::time_point>& SCD4X::last_timestamp() const {
    return last_timestamp_;
}

const std::optional<Measurement>& SCD4X::last_measurement() const {
    return last_measurement_;
}

std::vector<std::uint16_t> SCD4X::transact(std::uint16_t command,
                                           std::optional<std::uint16_t> value,
                                           std::size_t response_words,
                                           std::chrono::microseconds delay) {
    auto frame = make_command_frame(command);
    if (value.has_value()) {
        const std::array<std::uint8_t, 2> payload = {
            static_cast<std::uint8_t>(*value >> 8),
            static_cast<std::uint8_t>(*value & 0xFF),
        };
        frame.push_back(payload[0]);
        frame.push_back(payload[1]);
        frame.push_back(crc8(payload));
    }

    hardware_->write(address_, frame);
    if (delay.count() > 0) {
        delay_for(delay);
    }

    if (response_words == 0) {
        return {};
    }

    const auto response = hardware_->read(address_, response_words * 3);
    std::vector<std::uint16_t> words;
    words.reserve(response_words);
    for (std::size_t i = 0; i < response.size(); i += 3) {
        const std::array<std::uint8_t, 2> bytes = {response.at(i), response.at(i + 1)};
        const auto expected_crc = crc8(bytes);
        const auto actual_crc = response.at(i + 2);
        if (expected_crc != actual_crc) {
            std::ostringstream message;
            message << "Invalid CRC8 in response for command 0x" << std::hex << command;
            throw std::runtime_error(message.str());
        }
        words.push_back((static_cast<std::uint16_t>(bytes[0]) << 8) | bytes[1]);
    }
    return words;
}

void SCD4X::delay_for(std::chrono::microseconds delay) {
    if (delay.count() % 1000 == 0) {
        hardware_->delay_ms(static_cast<std::uint32_t>(delay.count() / 1000));
    } else {
        hardware_->delay_us(static_cast<std::uint32_t>(delay.count()));
    }
}

std::uint8_t SCD4X::crc8(std::span<const std::uint8_t> data) {
    std::uint8_t result = CRC8_INIT;
    for (const auto byte : data) {
        result ^= byte;
        for (int bit = 0; bit < 8; ++bit) {
            if ((result & 0x80) != 0) {
                result = static_cast<std::uint8_t>((result << 1) ^ CRC8_POLYNOMIAL);
            } else {
                result = static_cast<std::uint8_t>(result << 1);
            }
        }
    }
    return result;
}

double SCD4X::decode_temperature(std::uint16_t raw) {
    return TEMPERATURE_BASE_C + (TEMPERATURE_SCALE * static_cast<double>(raw) / RAW_SIGNAL_SCALE);
}

double SCD4X::decode_humidity(std::uint16_t raw) {
    return HUMIDITY_SCALE * static_cast<double>(raw) / RAW_SIGNAL_SCALE;
}

std::uint16_t SCD4X::encode_temperature_offset(double celsius) {
    if (celsius < 0.0 || celsius > TEMPERATURE_OFFSET_MAX_C) {
        throw std::invalid_argument("Temperature offset must be between 0C and 374C");
    }
    return static_cast<std::uint16_t>(std::lround(celsius * RAW_SIGNAL_SCALE / TEMPERATURE_SCALE));
}

std::uint16_t SCD4X::encode_ambient_pressure(std::uint32_t pressure_pa) {
    if (pressure_pa < AMBIENT_PRESSURE_MIN_PA || pressure_pa > AMBIENT_PRESSURE_MAX_PA) {
        throw std::invalid_argument("Ambient pressure must be between 70000 Pa and 120000 Pa");
    }
    return static_cast<std::uint16_t>(std::lround(static_cast<double>(pressure_pa) / 100.0));
}

std::uint32_t SCD4X::decode_ambient_pressure(std::uint16_t raw_hpa) {
    return static_cast<std::uint32_t>(raw_hpa) * 100U;
}

void SCD4X::validate_asc_period(std::uint16_t hours, const char* field_name) {
    if (hours != 0 && (hours % 4) != 0) {
        throw std::invalid_argument(std::string(field_name) + " must be 0 or a multiple of 4 hours");
    }
}

void SCD4X::update_cached_measurement(const Measurement& measurement) {
    co2_ppm_ = measurement.co2_ppm;
    temperature_c_ = measurement.temperature_c;
    relative_humidity_percent_ = measurement.relative_humidity_percent;
    last_timestamp_ = measurement.timestamp;
    last_measurement_ = measurement;
}

}  // namespace scd4x
