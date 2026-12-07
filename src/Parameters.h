/*
 * Parameter definitions and evaluation for SensorControlCHOP
 */

#pragma once

#include "CPlusPlus_Common.h"

// Parameter name constants
constexpr const char* PARAM_ENABLED = "Enabled";
constexpr const char* PARAM_PORT = "Port";
constexpr const char* PARAM_BAUDRATE = "Baudrate";
constexpr const char* PARAM_CHANNELS = "Channels";
constexpr const char* PARAM_SAMPLERATE = "Samplerate";
constexpr const char* PARAM_PROTOCOL = "Protocol";
constexpr const char* PARAM_CONNECT = "Connect";
constexpr const char* PARAM_DISCONNECT = "Disconnect";
constexpr const char* PARAM_BUFFERSIZE = "Buffersize";

/**
 * Protocol types supported by the operator
 */
enum class ProtocolType { Binary, ASCII, OSC };

/**
 * Parameter management and evaluation
 */
class Parameters {
public:
    // Setup all parameters in TouchDesigner UI
    void setup(TD::OP_ParameterManager* manager);

    // Evaluation helpers
    bool evalEnabled(const TD::OP_Inputs* inputs) const;
    const char* evalPort(const TD::OP_Inputs* inputs) const;
    int evalBaudRate(const TD::OP_Inputs* inputs) const;
    int evalChannels(const TD::OP_Inputs* inputs) const;
    double evalSampleRate(const TD::OP_Inputs* inputs) const;
    ProtocolType evalProtocol(const TD::OP_Inputs* inputs) const;
    int evalBufferSize(const TD::OP_Inputs* inputs) const;
};
