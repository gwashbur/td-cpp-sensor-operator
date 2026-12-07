/*
 * SensorControlCHOP - TouchDesigner custom CHOP for sensor data acquisition
 * Provides real-time, low-latency sensor data streaming
 */

#pragma once

#include "CHOP_CPlusPlusBase.h"
#include "CircularBuffer.h"
#include "Parameters.h"
#include "SerialPort.h"

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

/**
 * Main CHOP operator class
 * Implements timesliced generator pattern with background I/O thread
 */
class SensorControlCHOP : public TD::CHOP_CPlusPlusBase {
public:
    explicit SensorControlCHOP(const TD::OP_NodeInfo* info);
    virtual ~SensorControlCHOP();

    // CHOP interface
    virtual void getGeneralInfo(TD::CHOP_GeneralInfo* ginfo,
                                const TD::OP_Inputs* inputs,
                                void* reserved) override;

    virtual bool getOutputInfo(TD::CHOP_OutputInfo* info,
                               const TD::OP_Inputs* inputs,
                               void* reserved) override;

    virtual void getChannelName(int32_t index,
                                TD::OP_String* name,
                                const TD::OP_Inputs* inputs,
                                void* reserved) override;

    virtual void execute(TD::CHOP_Output* output,
                         const TD::OP_Inputs* inputs,
                         void* reserved) override;

    virtual void setupParameters(TD::OP_ParameterManager* manager, void* reserved) override;

    virtual void pulsePressed(const char* name, void* reserved) override;

    // Info monitoring
    virtual int32_t getNumInfoCHOPChans(void* reserved) override;

    virtual void getInfoCHOPChan(int32_t index,
                                 TD::OP_InfoCHOPChan* chan,
                                 void* reserved) override;

    virtual void getWarningString(TD::OP_String* warning, void* reserved) override;

    virtual void getErrorString(TD::OP_String* error, void* reserved) override;

private:
    // Node info
    const TD::OP_NodeInfo* nodeInfo_;

    // Parameters
    Parameters params_;

    // Serial communication
    SerialPort serialPort_;
    std::thread commThread_;
    std::atomic<bool> threadRunning_{false};
    std::atomic<bool> connected_{false};

    // Data buffer (lock-free)
    std::unique_ptr<TripleBuffer<float>> dataBuffer_;
    std::vector<float> workingBuffer_;

    // Parse buffer for serial data
    std::vector<uint8_t> parseBuffer_;
    size_t parseBufferUsed_{0};

    // Statistics
    std::atomic<uint64_t> samplesReceived_{0};
    std::atomic<uint64_t> parseErrors_{0};
    std::atomic<double> avgLatencyMs_{0.0};

    // Error state
    std::mutex errorMutex_;
    std::string lastError_;

    // Cached parameters
    std::string cachedPort_;
    int cachedBaudRate_;
    int cachedChannels_;

    // Internal methods
    void communicationLoop();
    bool connect(const std::string& port, int baudRate, int channels);
    void disconnect();
    void processReceivedData(const uint8_t* data, size_t length);
};
