/*
 * Cross-platform serial port communication interface
 * Supports Windows, macOS, and Linux
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

/**
 * Cross-platform serial port wrapper
 * Uses PIMPL pattern to hide platform-specific implementation
 */
class SerialPort {
public:
    SerialPort();
    ~SerialPort();

    // No copy
    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;

    // Connection management
    bool open(const std::string& port, int baudRate);
    void close();
    bool isOpen() const;

    // I/O operations
    int read(uint8_t* buffer, size_t size);
    int write(const uint8_t* data, size_t size);

    // Configuration
    bool setTimeout(int milliseconds);
    bool flush();

    // Utility
    static std::vector<std::string> listPorts();
    std::string getLastError() const;

private:
    struct Impl;
    Impl* pImpl_;
};
