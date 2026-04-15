#pragma once

#include <chrono>
#include <cstdint>
#include <deque>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace scd4x {

class HardwareInterface {
public:
    virtual ~HardwareInterface() = default;
    virtual void write(std::uint8_t address, std::span<const std::uint8_t> bytes) = 0;
    virtual std::vector<std::uint8_t> read(std::uint8_t address, std::size_t length) = 0;
    virtual void delay_ms(std::uint32_t period_ms) = 0;
    virtual void delay_us(std::uint32_t period_us) = 0;
};

class MockI2cDevice : public HardwareInterface {
public:
    void write(std::uint8_t address, std::span<const std::uint8_t> bytes) override;
    std::vector<std::uint8_t> read(std::uint8_t address, std::size_t length) override;
    void delay_ms(std::uint32_t period_ms) override;
    void delay_us(std::uint32_t period_us) override;

    void set_present(bool present);
    void queue_read(std::span<const std::uint8_t> bytes);
    void clear_history();

    [[nodiscard]] const std::vector<std::vector<std::uint8_t>>& write_history() const;
    [[nodiscard]] const std::vector<std::uint32_t>& delay_ms_history() const;
    [[nodiscard]] const std::vector<std::uint32_t>& delay_us_history() const;
    [[nodiscard]] std::uint8_t last_address() const;

private:
    bool present_{true};
    std::uint8_t last_address_{0};
    std::deque<std::vector<std::uint8_t>> queued_reads_;
    std::vector<std::vector<std::uint8_t>> writes_;
    std::vector<std::uint32_t> delay_ms_calls_;
    std::vector<std::uint32_t> delay_us_calls_;
};

#ifdef SCD4X_ENABLE_LINUX_I2C
class LinuxI2cDev : public HardwareInterface {
public:
    explicit LinuxI2cDev(int bus = 1, const std::string& prefix = "/dev/i2c-");
    ~LinuxI2cDev() override;

    void write(std::uint8_t address, std::span<const std::uint8_t> bytes) override;
    std::vector<std::uint8_t> read(std::uint8_t address, std::size_t length) override;
    void delay_ms(std::uint32_t period_ms) override;
    void delay_us(std::uint32_t period_us) override;

private:
    void select_device(std::uint8_t address);

    int fd_{-1};
    std::string path_;
    std::uint8_t selected_address_{0xFF};
};
#endif

}  // namespace scd4x
