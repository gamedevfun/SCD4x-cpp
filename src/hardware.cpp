#include "scd4x/hardware.hpp"

#include <chrono>
#include <stdexcept>
#include <thread>

#ifdef SCD4X_ENABLE_LINUX_I2C
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace scd4x {

void MockI2cDevice::write(std::uint8_t address, std::span<const std::uint8_t> bytes) {
    if (!present_) {
        throw std::runtime_error("mock i2c device not present");
    }

    last_address_ = address;
    writes_.emplace_back(bytes.begin(), bytes.end());
}

std::vector<std::uint8_t> MockI2cDevice::read(std::uint8_t address, std::size_t length) {
    if (!present_) {
        throw std::runtime_error("mock i2c device not present");
    }

    last_address_ = address;

    if (queued_reads_.empty()) {
        throw std::runtime_error("mock i2c device has no queued read response");
    }

    auto response = queued_reads_.front();
    queued_reads_.pop_front();
    if (response.size() != length) {
        throw std::runtime_error("mock i2c response length mismatch");
    }
    return response;
}

void MockI2cDevice::delay_ms(std::uint32_t period_ms) {
    delay_ms_calls_.push_back(period_ms);
}

void MockI2cDevice::delay_us(std::uint32_t period_us) {
    delay_us_calls_.push_back(period_us);
}

void MockI2cDevice::set_present(bool present) {
    present_ = present;
}

void MockI2cDevice::queue_read(std::span<const std::uint8_t> bytes) {
    queued_reads_.emplace_back(bytes.begin(), bytes.end());
}

void MockI2cDevice::clear_history() {
    writes_.clear();
    delay_ms_calls_.clear();
    delay_us_calls_.clear();
}

const std::vector<std::vector<std::uint8_t>>& MockI2cDevice::write_history() const {
    return writes_;
}

const std::vector<std::uint32_t>& MockI2cDevice::delay_ms_history() const {
    return delay_ms_calls_;
}

const std::vector<std::uint32_t>& MockI2cDevice::delay_us_history() const {
    return delay_us_calls_;
}

std::uint8_t MockI2cDevice::last_address() const {
    return last_address_;
}

#ifdef SCD4X_ENABLE_LINUX_I2C
namespace {

std::runtime_error system_error(const std::string& context) {
    return std::runtime_error(context + ": " + std::strerror(errno));
}

}  // namespace

LinuxI2cDev::LinuxI2cDev(int bus, const std::string& prefix) : path_(prefix + std::to_string(bus)) {
    fd_ = ::open(path_.c_str(), O_RDWR);
    if (fd_ < 0) {
        throw system_error("open i2c device");
    }
}

LinuxI2cDev::~LinuxI2cDev() {
    if (fd_ >= 0) {
        ::close(fd_);
    }
}

void LinuxI2cDev::select_device(std::uint8_t address) {
    if (selected_address_ == address) {
        return;
    }

    if (ioctl(fd_, I2C_SLAVE, address) < 0) {
        throw system_error("select i2c slave");
    }
    selected_address_ = address;
}

void LinuxI2cDev::write(std::uint8_t address, std::span<const std::uint8_t> bytes) {
    select_device(address);
    if (::write(fd_, bytes.data(), static_cast<unsigned int>(bytes.size())) != static_cast<int>(bytes.size())) {
        throw system_error("write i2c bytes");
    }
}

std::vector<std::uint8_t> LinuxI2cDev::read(std::uint8_t address, std::size_t length) {
    select_device(address);
    std::vector<std::uint8_t> buffer(length, 0);
    if (::read(fd_, buffer.data(), static_cast<unsigned int>(length)) != static_cast<int>(length)) {
        throw system_error("read i2c bytes");
    }
    return buffer;
}

void LinuxI2cDev::delay_ms(std::uint32_t period_ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(period_ms));
}

void LinuxI2cDev::delay_us(std::uint32_t period_us) {
    std::this_thread::sleep_for(std::chrono::microseconds(period_us));
}
#endif

}  // namespace scd4x
