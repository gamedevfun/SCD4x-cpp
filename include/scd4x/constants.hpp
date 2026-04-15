#pragma once

#include <chrono>
#include <cstdint>

namespace scd4x {

inline constexpr std::uint8_t DEFAULT_I2C_ADDRESS = 0x62;
inline constexpr std::uint8_t CRC8_POLYNOMIAL = 0x31;
inline constexpr std::uint8_t CRC8_INIT = 0xFF;
inline constexpr std::uint16_t DATA_READY_MASK = 0x07FF;
inline constexpr std::uint16_t SENSOR_VARIANT_MASK = 0xF000;
inline constexpr std::uint16_t SENSOR_VARIANT_SCD40 = 0x0000;
inline constexpr std::uint16_t SENSOR_VARIANT_SCD41 = 0x1000;
inline constexpr std::uint16_t SENSOR_VARIANT_SCD42 = 0x2000;
inline constexpr std::uint16_t SENSOR_VARIANT_SCD43 = 0x5000;

inline constexpr std::uint16_t REINIT = 0x3646;
inline constexpr std::uint16_t FACTORY_RESET = 0x3632;
inline constexpr std::uint16_t FORCE_RECALIBRATION = 0x362F;
inline constexpr std::uint16_t SELF_TEST = 0x3639;
inline constexpr std::uint16_t DATA_READY = 0xE4B8;
inline constexpr std::uint16_t STOP_PERIODIC_MEASUREMENT = 0x3F86;
inline constexpr std::uint16_t START_PERIODIC_MEASUREMENT = 0x21B1;
inline constexpr std::uint16_t START_LOW_POWER_PERIODIC_MEASUREMENT = 0x21AC;
inline constexpr std::uint16_t READ_MEASUREMENT = 0xEC05;
inline constexpr std::uint16_t SERIAL_NUMBER = 0x3682;
inline constexpr std::uint16_t GET_TEMP_OFFSET = 0x2318;
inline constexpr std::uint16_t SET_TEMP_OFFSET = 0x241D;
inline constexpr std::uint16_t GET_ALTITUDE = 0x2322;
inline constexpr std::uint16_t SET_ALTITUDE = 0x2427;
inline constexpr std::uint16_t SET_PRESSURE = 0xE000;
inline constexpr std::uint16_t PERSIST_SETTINGS = 0x3615;
inline constexpr std::uint16_t GET_ASCE = 0x2313;
inline constexpr std::uint16_t SET_ASCE = 0x2416;
inline constexpr std::uint16_t GET_ASC_TARGET = 0x233F;
inline constexpr std::uint16_t SET_ASC_TARGET = 0x243A;
inline constexpr std::uint16_t GET_SENSOR_VARIANT = 0x202F;
inline constexpr std::uint16_t MEASURE_SINGLE_SHOT = 0x219D;
inline constexpr std::uint16_t MEASURE_SINGLE_SHOT_RHT_ONLY = 0x2196;
inline constexpr std::uint16_t POWER_DOWN = 0x36E0;
inline constexpr std::uint16_t WAKE_UP = 0x36F6;
inline constexpr std::uint16_t GET_ASC_INITIAL_PERIOD = 0x2340;
inline constexpr std::uint16_t SET_ASC_INITIAL_PERIOD = 0x2445;
inline constexpr std::uint16_t GET_ASC_STANDARD_PERIOD = 0x234B;
inline constexpr std::uint16_t SET_ASC_STANDARD_PERIOD = 0x244E;

inline constexpr auto RESET_DELAY = std::chrono::milliseconds(30);
inline constexpr auto FACTORY_RESET_DELAY = std::chrono::milliseconds(1200);
inline constexpr auto SELF_TEST_DELAY = std::chrono::seconds(10);
inline constexpr auto READ_DELAY = std::chrono::milliseconds(1);
inline constexpr auto STOP_DELAY = std::chrono::milliseconds(500);
inline constexpr auto PERSIST_DELAY = std::chrono::milliseconds(800);
inline constexpr auto SINGLE_SHOT_DELAY = std::chrono::seconds(5);
inline constexpr auto SINGLE_SHOT_RHT_ONLY_DELAY = std::chrono::milliseconds(50);
inline constexpr auto POLL_INTERVAL = std::chrono::milliseconds(100);
inline constexpr auto FORCE_RECALIBRATION_DELAY = std::chrono::milliseconds(400);
inline constexpr auto WAKE_UP_DELAY = std::chrono::milliseconds(30);

inline constexpr double TEMPERATURE_SCALE = 175.0;
inline constexpr double TEMPERATURE_OFFSET_MAX_C = 374.0;
inline constexpr double TEMPERATURE_BASE_C = -45.0;
inline constexpr double HUMIDITY_SCALE = 100.0;
inline constexpr double RAW_SIGNAL_SCALE = 65535.0;
inline constexpr std::uint32_t AMBIENT_PRESSURE_MIN_PA = 70000;
inline constexpr std::uint32_t AMBIENT_PRESSURE_MAX_PA = 120000;

}  // namespace scd4x
