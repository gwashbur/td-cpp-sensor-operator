/*
 * Cross-platform serial port implementation
 */

#include "SerialPort.h"

#include <cstring>

// Platform-specific includes and implementation
#ifdef _WIN32
#include <windows.h>
#include <setupapi.h>

struct SerialPort::Impl {
    HANDLE handle = INVALID_HANDLE_VALUE;
    std::string lastError;
};

SerialPort::SerialPort() : pImpl_(new Impl()) {}

SerialPort::~SerialPort() {
    close();
    delete pImpl_;
}

bool SerialPort::open(const std::string& port, int baudRate) {
    close();

    std::string fullPath = "\\\\.\\" + port;
    pImpl_->handle = CreateFileA(
        fullPath.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr);

    if (pImpl_->handle == INVALID_HANDLE_VALUE) {
        pImpl_->lastError = "Failed to open port";
        return false;
    }

    DCB dcb = {};
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(pImpl_->handle, &dcb)) {
        pImpl_->lastError = "Failed to get comm state";
        close();
        return false;
    }

    dcb.BaudRate = baudRate;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;

    if (!SetCommState(pImpl_->handle, &dcb)) {
        pImpl_->lastError = "Failed to set comm state";
        close();
        return false;
    }

    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = 0;
    SetCommTimeouts(pImpl_->handle, &timeouts);

    return true;
}

void SerialPort::close() {
    if (pImpl_->handle != INVALID_HANDLE_VALUE) {
        CloseHandle(pImpl_->handle);
        pImpl_->handle = INVALID_HANDLE_VALUE;
    }
}

bool SerialPort::isOpen() const {
    return pImpl_->handle != INVALID_HANDLE_VALUE;
}

int SerialPort::read(uint8_t* buffer, size_t size) {
    if (!isOpen())
        return -1;

    DWORD bytesRead = 0;
    if (ReadFile(pImpl_->handle, buffer, (DWORD)size, &bytesRead, nullptr)) {
        return (int)bytesRead;
    }
    return -1;
}

int SerialPort::write(const uint8_t* data, size_t size) {
    if (!isOpen())
        return -1;

    DWORD bytesWritten = 0;
    if (WriteFile(pImpl_->handle, data, (DWORD)size, &bytesWritten, nullptr)) {
        return (int)bytesWritten;
    }
    return -1;
}

bool SerialPort::setTimeout(int milliseconds) {
    if (!isOpen())
        return false;

    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = milliseconds;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = milliseconds;
    return SetCommTimeouts(pImpl_->handle, &timeouts) != 0;
}

bool SerialPort::flush() {
    if (!isOpen())
        return false;
    return PurgeComm(pImpl_->handle, PURGE_RXCLEAR | PURGE_TXCLEAR) != 0;
}

std::vector<std::string> SerialPort::listPorts() {
    std::vector<std::string> ports;

    for (int i = 1; i <= 256; i++) {
        std::string port = "COM" + std::to_string(i);
        std::string path = "\\\\.\\" + port;

        HANDLE h = CreateFileA(
            path.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0,
            nullptr,
            OPEN_EXISTING,
            0,
            nullptr);

        if (h != INVALID_HANDLE_VALUE) {
            ports.push_back(port);
            CloseHandle(h);
        }
    }

    return ports;
}

std::string SerialPort::getLastError() const {
    return pImpl_->lastError;
}

#else  // Unix (macOS, Linux)
#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/serial/IOSerialKeys.h>
#endif

struct SerialPort::Impl {
    int fd = -1;
    std::string lastError;
};

SerialPort::SerialPort() : pImpl_(new Impl()) {}

SerialPort::~SerialPort() {
    close();
    delete pImpl_;
}

bool SerialPort::open(const std::string& port, int baudRate) {
    close();

    pImpl_->fd = ::open(port.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (pImpl_->fd == -1) {
        pImpl_->lastError = "Failed to open port: " + std::string(strerror(errno));
        return false;
    }

    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(pImpl_->fd, &tty) != 0) {
        pImpl_->lastError = "Failed to get attributes";
        close();
        return false;
    }

    // Convert baud rate
    speed_t speed = B115200;
    switch (baudRate) {
        case 9600:
            speed = B9600;
            break;
        case 19200:
            speed = B19200;
            break;
        case 38400:
            speed = B38400;
            break;
        case 57600:
            speed = B57600;
            break;
        case 115200:
            speed = B115200;
            break;
#ifdef B230400
        case 230400:
            speed = B230400;
            break;
#endif
#ifdef B460800
        case 460800:
            speed = B460800;
            break;
#endif
#ifdef B921600
        case 921600:
            speed = B921600;
            break;
#endif
        default:
            break;
    }

    cfsetospeed(&tty, speed);
    cfsetispeed(&tty, speed);

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_iflag &= ~IGNBRK;
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 0;
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | PARODD);
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CRTSCTS;

    if (tcsetattr(pImpl_->fd, TCSANOW, &tty) != 0) {
        pImpl_->lastError = "Failed to set attributes";
        close();
        return false;
    }

    return true;
}

void SerialPort::close() {
    if (pImpl_->fd != -1) {
        ::close(pImpl_->fd);
        pImpl_->fd = -1;
    }
}

bool SerialPort::isOpen() const {
    return pImpl_->fd != -1;
}

int SerialPort::read(uint8_t* buffer, size_t size) {
    if (!isOpen())
        return -1;
    return ::read(pImpl_->fd, buffer, size);
}

int SerialPort::write(const uint8_t* data, size_t size) {
    if (!isOpen())
        return -1;
    return ::write(pImpl_->fd, data, size);
}

bool SerialPort::setTimeout(int milliseconds) {
    if (!isOpen())
        return false;

    struct termios tty;
    if (tcgetattr(pImpl_->fd, &tty) != 0) {
        return false;
    }

    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = milliseconds / 100;

    return tcsetattr(pImpl_->fd, TCSANOW, &tty) == 0;
}

bool SerialPort::flush() {
    if (!isOpen())
        return false;
    return tcflush(pImpl_->fd, TCIOFLUSH) == 0;
}

std::vector<std::string> SerialPort::listPorts() {
    std::vector<std::string> ports;

#ifdef __APPLE__
    // macOS: Enumerate IOKit serial ports
    // Simplified - would need full IOKit enumeration for production
    ports.push_back("/dev/tty.usbserial");
    ports.push_back("/dev/tty.usbmodem");
#else
    // Linux: Check common device paths
    for (int i = 0; i < 8; i++) {
        ports.push_back("/dev/ttyUSB" + std::to_string(i));
        ports.push_back("/dev/ttyACM" + std::to_string(i));
    }
#endif

    return ports;
}

std::string SerialPort::getLastError() const {
    return pImpl_->lastError;
}

#endif  // Unix implementation
