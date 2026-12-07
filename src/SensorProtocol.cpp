/*
 * Sensor protocol parsing implementation
 */

#include "SensorProtocol.h"

#include <algorithm>
#include <cstring>
#include <string>

ParseResult SensorProtocol::parseBinary(
    const uint8_t* data,
    size_t length,
    std::vector<float>& channels,
    size_t& bytesConsumed) {
    bytesConsumed = 0;

    // Need at least: START + COUNT + DATA (min 2 bytes) + CHECKSUM + END
    if (length < 5) {
        return ParseResult::Incomplete;
    }

    // Find frame start
    if (data[0] != FRAME_START) {
        return ParseResult::Error;
    }

    uint8_t channelCount = data[1];

    // Frame size: START + COUNT + (channelCount * 2 bytes) + CHECKSUM + END
    size_t frameSize = 1 + 1 + (channelCount * 2) + 1 + 1;

    if (length < frameSize) {
        return ParseResult::Incomplete;
    }

    // Verify frame end
    if (data[frameSize - 1] != FRAME_END) {
        return ParseResult::Error;
    }

    // Calculate and verify checksum
    uint8_t checksum = 0;
    for (size_t i = 1; i < frameSize - 2; i++) {
        checksum += data[i];
    }

    if (checksum != data[frameSize - 2]) {
        return ParseResult::Error;
    }

    // Extract channel data (16-bit values, big-endian)
    channels.resize(channelCount);
    for (size_t i = 0; i < channelCount; i++) {
        uint16_t value = (data[2 + i * 2] << 8) | data[3 + i * 2];
        // Convert to normalized float (12-bit ADC: 0-4095)
        channels[i] = value / 4095.0f;
    }

    bytesConsumed = frameSize;
    return ParseResult::Success;
}

ParseResult SensorProtocol::parseASCII(
    const uint8_t* data,
    size_t length,
    std::vector<float>& channels,
    size_t& bytesConsumed) {
    bytesConsumed = 0;

    // Find newline
    const uint8_t* newline = (const uint8_t*)memchr(data, '\n', length);
    if (!newline) {
        return ParseResult::Incomplete;
    }

    size_t lineLength = newline - data;
    bytesConsumed = lineLength + 1;

    // Parse comma-separated values
    channels.clear();
    std::string line((const char*)data, lineLength);

    size_t pos = 0;
    while (pos < line.length()) {
        size_t nextComma = line.find(',', pos);
        if (nextComma == std::string::npos) {
            nextComma = line.length();
        }

        std::string valueStr = line.substr(pos, nextComma - pos);
        try {
            float value = std::stof(valueStr);
            channels.push_back(value);
        } catch (...) {
            return ParseResult::Error;
        }

        pos = nextComma + 1;
    }

    return channels.empty() ? ParseResult::Error : ParseResult::Success;
}
