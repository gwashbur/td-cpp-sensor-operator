/*
 * Sensor data protocol parsing
 * Supports binary framed, ASCII, and OSC protocols
 */

#pragma once

#include <cstdint>
#include <vector>

/**
 * Parse result status
 */
enum class ParseResult { Success, Incomplete, Error };

/**
 * Protocol parser for sensor data streams
 */
class SensorProtocol {
public:
    // Binary protocol parser (framed format)
    static ParseResult parseBinary(
        const uint8_t* data,
        size_t length,
        std::vector<float>& channels,
        size_t& bytesConsumed);

    // ASCII protocol parser (comma-separated values)
    static ParseResult parseASCII(
        const uint8_t* data,
        size_t length,
        std::vector<float>& channels,
        size_t& bytesConsumed);

    // Binary frame markers
    static constexpr uint8_t FRAME_START = 0xAA;
    static constexpr uint8_t FRAME_END = 0xBB;
};
