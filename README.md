# SCD4X C++ Port

Modern C++20 port of [`pimoroni/scd4x-python`](https://github.com/pimoroni/scd4x-python) with optional Raspberry Pi Linux runtime support and Raspberry Pi OS cross-compilation presets.

This library targets the Sensirion SCD4x family of photoacoustic CO2 sensors,
including the SCD40, SCD41, and SCD43. These sensors provide CO2
concentration, temperature, and relative humidity measurements over I2C.

<img src="images/SCD41.png" width="300px">

Click [here](https://sensirion.com/products/catalog/SEK-SCD41) to learn more
about the Sensirion SCD4X sensor family.

Pimoroni breakout board product page:
[SCD41 CO2 Sensor Breakout](https://shop.pimoroni.com/products/scd41-co2-sensor-breakout)

## Requirements

- CMake >= 3.16
- C++20 compiler
- Linux runtime for live hardware access through `/dev/i2c-*`

Cross-compilation is intended for WSL/Linux hosts using GNU cross-compilers and a Raspberry Pi sysroot.

## Licensing

This port is derived from `scd4x-python` and the Sensirion SCD4x reference
driver. See `LICENSE` and `THIRD_PARTY_NOTICES.md`.

## Build

Native debug build:

```bash
cmake --preset native-debug
cmake --build --preset native-debug
ctest --test-dir build --output-on-failure
```

## Example Usage

Basic periodic measurement loop:

```cpp
#include "scd4x/scd4x.hpp"

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    scd4x::SCD4X sensor;

    sensor.start_periodic_measurement();

    while (true) {
        if (const auto measurement = sensor.measure()) {
            std::cout << "CO2: " << measurement->co2_ppm << " ppm, "
                      << "Temp: " << measurement->temperature_c << " C, "
                      << "Humidity: " << measurement->relative_humidity_percent << " %RH\n";
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
```

Configuration example:

```cpp
scd4x::SCD4X sensor;
sensor.stop_periodic_measurement();
sensor.set_temperature_offset(5.4);
sensor.set_altitude(120);
sensor.set_ambient_pressure(101300);
sensor.set_automatic_self_calibration_enabled(true);
sensor.persist_settings();
```

Without Linux I2C backend:

```bash
cmake -S . -B build -DSCD4X_ENABLE_LINUX_I2C=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

## Cross-Compile

Available presets:

- `rpi-aarch64-release`
- `rpi-armhf-release`

Install cross-compilers on the host:

```bash
sudo apt install g++-aarch64-linux-gnu-12 gcc-aarch64-linux-gnu-12
sudo apt install g++-arm-linux-gnueabihf gcc-arm-linux-gnueabihf
sudo apt install rsync
```

Populate sysroot from the target Pi:

```bash
rsync -a --delete pi@<pi-ip>:/usr .sysroot/
rsync -a --delete pi@<pi-ip>:/lib .sysroot/
rsync -a --delete pi@<pi-ip>:/opt .sysroot/
```

Then configure and build:

```bash
cmake --preset rpi-aarch64-release
cmake --build --preset rpi-aarch64-release
```

```bash
cmake --preset rpi-armhf-release
cmake --build --preset rpi-armhf-release
```

## Run On Raspberry Pi

Enable I2C first:

```bash
sudo raspi-config nonint do_i2c 0
```

Copy an example binary:

```bash
scp build-rpi-aarch64/scd4x_basic pi@<pi-ip>:/home/pi/
ssh pi@<pi-ip> "/home/pi/scd4x_basic"
```

Useful example programs:

- `scd4x_basic` periodic measurement loop
- `scd4x_serial_self_test` serial-number read and self-test
- `scd4x_configure` offset, altitude, ASC, and persist-settings flow

## Repository Layout

- `include/` public headers
- `src/` C++ driver and hardware implementation
- `examples/` C++ examples only
- `tests/` C++ tests only
- `docs/` porting rules and status tracking
- `cmake/toolchains/` Raspberry Pi cross-compilation toolchains

## Behavior Notes

- Public API and startup flow are based on `scd4x-python`.
- Command timing, extra commands, and conversion formulas are aligned with the Sensirion embedded SCD4x driver.
- The constructor follows the Python library startup behavior by stopping periodic measurement and reading the serial number immediately.
- `measure()` returns `std::optional<Measurement>` so the non-blocking no-data case maps cleanly to C++.
- Linux I2C access stays behind `scd4x::HardwareInterface`, and tests default to the mock transport rather than requiring hardware.
