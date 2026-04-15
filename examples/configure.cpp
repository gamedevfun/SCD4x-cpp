#include "scd4x/scd4x.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        scd4x::SCD4X sensor;

        sensor.stop_periodic_measurement();
        sensor.set_temperature_offset(5.4);
        sensor.set_altitude(120);
        sensor.set_automatic_self_calibration_enabled(true);
        sensor.persist_settings();

        std::cout << "Temperature offset: " << sensor.get_temperature_offset() << " C\n";
        std::cout << "Altitude: " << sensor.get_altitude() << " m\n";
        std::cout << "ASC: " << (sensor.get_automatic_self_calibration_enabled() ? "enabled" : "disabled") << "\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
