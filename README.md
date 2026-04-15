# SCD4X C++ Port

Modern C++20 port of [`pimoroni/scd4x-python`](https://github.com/pimoroni/scd4x-python) with optional Raspberry Pi Linux runtime support and Raspberry Pi OS cross-compilation presets.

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
