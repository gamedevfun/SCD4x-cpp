#include "scd4x/scd4x.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        scd4x::SCD4X sensor;
        std::cout << "Serial: 0x" << std::hex << sensor.get_serial_number() << std::dec << "\n";
        sensor.self_test();
        std::cout << "Self test passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
