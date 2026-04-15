#pragma once

#include "scd4x/constants.hpp"
#include "scd4x/hardware.hpp"

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace scd4x {

enum class SensorVariant : std::uint16_t {
    Unknown = 0xFFFF,
    SCD40 = SENSOR_VARIANT_SCD40,
    SCD41 = SENSOR_VARIANT_SCD41,
    SCD42 = SENSOR_VARIANT_SCD42,
    SCD43 = SENSOR_VARIANT_SCD43,
};

struct Measurement {
    std::uint16_t co2_ppm{0};
    double temperature_c{0.0};
    double relative_humidity_percent{0.0};
    std::chrono::system_clock::time_point timestamp{};
};

class SCD4X {
public:
    explicit SCD4X(std::uint8_t address = DEFAULT_I2C_ADDRESS,
                   std::shared_ptr<HardwareInterface> hardware = nullptr);

    void reset();
    void factory_reset();
    void self_test();
    std::optional<Measurement> measure(bool blocking = true,
                                       std::chrono::milliseconds timeout = std::chrono::seconds(10));
    [[nodiscard]] bool data_ready();
    [[nodiscard]] std::uint64_t get_serial_number();
    void start_periodic_measurement(bool low_power = false);
    void stop_periodic_measurement();
    void set_ambient_pressure(std::uint32_t ambient_pressure_pa);
    [[nodiscard]] std::uint32_t get_ambient_pressure();
    void set_temperature_offset(double temperature_offset_c);
    [[nodiscard]] double get_temperature_offset();
    void set_altitude(std::uint16_t altitude_meters);
    [[nodiscard]] std::uint16_t get_altitude();
    void set_automatic_self_calibration_enabled(bool enabled);
    [[nodiscard]] bool get_automatic_self_calibration_enabled();
    void set_automatic_self_calibration_target(std::uint16_t asc_target_ppm);
    [[nodiscard]] std::uint16_t get_automatic_self_calibration_target();
    void persist_settings();

    [[nodiscard]] std::int32_t perform_forced_recalibration(std::uint16_t target_co2_ppm);
    void reinit();
    [[nodiscard]] SensorVariant get_sensor_variant();
    [[nodiscard]] std::uint16_t get_sensor_variant_raw();
    void measure_single_shot();
    void measure_single_shot_rht_only();
    void power_down();
    void wake_up();
    void set_automatic_self_calibration_initial_period(std::uint16_t hours);
    [[nodiscard]] std::uint16_t get_automatic_self_calibration_initial_period();
    void set_automatic_self_calibration_standard_period(std::uint16_t hours);
    [[nodiscard]] std::uint16_t get_automatic_self_calibration_standard_period();

    [[nodiscard]] std::uint16_t co2_ppm() const;
    [[nodiscard]] double temperature_c() const;
    [[nodiscard]] double relative_humidity_percent() const;
    [[nodiscard]] const std::optional<std::chrono::system_clock::time_point>& last_timestamp() const;
    [[nodiscard]] const std::optional<Measurement>& last_measurement() const;

private:
    std::vector<std::uint16_t> transact(std::uint16_t command,
                                        std::optional<std::uint16_t> value = std::nullopt,
                                        std::size_t response_words = 0,
                                        std::chrono::microseconds delay = std::chrono::microseconds::zero());
    void delay_for(std::chrono::microseconds delay);
    [[nodiscard]] static std::uint8_t crc8(std::span<const std::uint8_t> data);
    [[nodiscard]] static double decode_temperature(std::uint16_t raw);
    [[nodiscard]] static double decode_humidity(std::uint16_t raw);
    [[nodiscard]] static std::uint16_t encode_temperature_offset(double celsius);
    [[nodiscard]] static std::uint16_t encode_ambient_pressure(std::uint32_t pressure_pa);
    [[nodiscard]] static std::uint32_t decode_ambient_pressure(std::uint16_t raw_hpa);
    static void validate_asc_period(std::uint16_t hours, const char* field_name);
    void update_cached_measurement(const Measurement& measurement);

    std::uint8_t address_;
    std::shared_ptr<HardwareInterface> hardware_;
    std::uint64_t serial_number_{0};
    std::uint16_t co2_ppm_{0};
    double temperature_c_{0.0};
    double relative_humidity_percent_{0.0};
    std::optional<std::chrono::system_clock::time_point> last_timestamp_;
    std::optional<Measurement> last_measurement_;
};

}  // namespace scd4x
