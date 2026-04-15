#include "scd4x/scd4x.hpp"

#include <chrono>
#include <exception>
#include <iostream>
#include <thread>

int main() {
    try {
        scd4x::SCD4X sensor;
        std::cout << "Serial: 0x" << std::hex << sensor.get_serial_number() << std::dec << "\n";

        sensor.start_periodic_measurement();
        std::cout << "Waiting for measurements...\n";

        while (true) {
            if (const auto measurement = sensor.measure()) {
                std::cout << "CO2: " << measurement->co2_ppm << " ppm, "
                          << "Temp: " << measurement->temperature_c << " C, "
                          << "Humidity: " << measurement->relative_humidity_percent << " %RH\n";
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
