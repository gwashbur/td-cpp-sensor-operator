/*
 * SensorControlCHOP implementation
 */

#include "SensorControlCHOP.h"

#include "SensorProtocol.h"

#include <algorithm>
#include <chrono>
#include <cstring>

using namespace TD;

// Plugin entry points
extern "C" {

DLLEXPORT void FillCHOPPluginInfo(CHOP_PluginInfo* info) {
    info->apiVersion = CHOPCPlusPlusAPIVersion;

    OP_CustomOPInfo& customInfo = info->customOPInfo;
    customInfo.opType->setString("Sensorcontrol");
    customInfo.opLabel->setString("Sensor Control");
    customInfo.authorName->setString("TouchDesigner");
    customInfo.authorEmail->setString("info@derivative.ca");
    customInfo.minInputs = 0;
    customInfo.maxInputs = 0;
}

DLLEXPORT CHOP_CPlusPlusBase* CreateCHOPInstance(const OP_NodeInfo* info) {
    return new SensorControlCHOP(info);
}

DLLEXPORT void DestroyCHOPInstance(CHOP_CPlusPlusBase* instance) {
    delete static_cast<SensorControlCHOP*>(instance);
}

}  // extern "C"

SensorControlCHOP::SensorControlCHOP(const OP_NodeInfo* info)
    : nodeInfo_(info), cachedPort_(""), cachedBaudRate_(0), cachedChannels_(0) {}

SensorControlCHOP::~SensorControlCHOP() {
    disconnect();
}

void SensorControlCHOP::getGeneralInfo(CHOP_GeneralInfo* ginfo,
                                       const OP_Inputs* inputs,
                                       void* reserved) {
    (void)inputs;
    (void)reserved;

    ginfo->cookEveryFrame = true;
    ginfo->cookEveryFrameIfAsked = false;
    ginfo->timeslice = true;
}

bool SensorControlCHOP::getOutputInfo(CHOP_OutputInfo* info,
                                      const OP_Inputs* inputs,
                                      void* reserved) {
    (void)reserved;

    info->numChannels = params_.evalChannels(inputs);
    info->sampleRate = static_cast<float>(params_.evalSampleRate(inputs));
    return true;
}

void SensorControlCHOP::getChannelName(int32_t index,
                                       OP_String* name,
                                       const OP_Inputs* inputs,
                                       void* reserved) {
    (void)inputs;
    (void)reserved;

    std::string channelName = "sensor" + std::to_string(index);
    name->setString(channelName.c_str());
}

void SensorControlCHOP::execute(CHOP_Output* output,
                                const OP_Inputs* inputs,
                                void* reserved) {
    (void)reserved;

    bool enabled = params_.evalEnabled(inputs);

    if (!enabled || !connected_ || !dataBuffer_) {
        // Output zeros when not connected
        for (int ch = 0; ch < output->numChannels; ch++) {
            for (int s = 0; s < output->numSamples; s++) {
                output->channels[ch][s] = 0.0f;
            }
        }
        return;
    }

    // Get latest data from lock-free buffer
    const std::vector<float>& latestData = dataBuffer_->read();

    // Fill output (hold latest values across all samples in this timeslice)
    for (int ch = 0; ch < output->numChannels; ch++) {
        float value = (ch < static_cast<int>(latestData.size())) ? latestData[ch] : 0.0f;
        for (int s = 0; s < output->numSamples; s++) {
            output->channels[ch][s] = value;
        }
    }
}

void SensorControlCHOP::setupParameters(OP_ParameterManager* manager, void* reserved) {
    (void)reserved;
    params_.setup(manager);
}

void SensorControlCHOP::pulsePressed(const char* name, void* reserved) {
    (void)reserved;

    if (strcmp(name, PARAM_CONNECT) == 0) {
        // Connect with cached parameters
        if (!cachedPort_.empty() && cachedBaudRate_ > 0 && cachedChannels_ > 0) {
            connect(cachedPort_, cachedBaudRate_, cachedChannels_);
        }
    } else if (strcmp(name, PARAM_DISCONNECT) == 0) {
        disconnect();
    }
}

bool SensorControlCHOP::connect(const std::string& port, int baudRate, int channels) {
    disconnect();

    // Open serial port
    if (!serialPort_.open(port, baudRate)) {
        std::lock_guard<std::mutex> lock(errorMutex_);
        lastError_ = "Failed to open port: " + serialPort_.getLastError();
        return false;
    }

    // Initialize buffers
    dataBuffer_ = std::make_unique<TripleBuffer<float>>(channels);
    workingBuffer_.resize(channels, 0.0f);
    parseBuffer_.resize(4096);
    parseBufferUsed_ = 0;

    // Reset statistics
    samplesReceived_ = 0;
    parseErrors_ = 0;

    // Start communication thread
    threadRunning_ = true;
    connected_ = true;
    commThread_ = std::thread(&SensorControlCHOP::communicationLoop, this);

    return true;
}

void SensorControlCHOP::disconnect() {
    // Stop thread
    threadRunning_ = false;
    if (commThread_.joinable()) {
        commThread_.join();
    }

    // Close port
    serialPort_.close();
    connected_ = false;

    // Clear buffers
    dataBuffer_.reset();
    workingBuffer_.clear();
}

void SensorControlCHOP::communicationLoop() {
    uint8_t readBuffer[1024];

    while (threadRunning_) {
        // Read available data
        int bytesRead = serialPort_.read(readBuffer, sizeof(readBuffer));

        if (bytesRead > 0) {
            processReceivedData(readBuffer, bytesRead);
        } else if (bytesRead < 0) {
            std::lock_guard<std::mutex> lock(errorMutex_);
            lastError_ = "Read error";
            break;
        }

        // Small sleep to avoid busy-waiting
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }

    connected_ = false;
}

void SensorControlCHOP::processReceivedData(const uint8_t* data, size_t length) {
    // Add to parse buffer
    size_t spaceAvailable = parseBuffer_.size() - parseBufferUsed_;
    size_t toCopy = std::min(length, spaceAvailable);

    std::memcpy(parseBuffer_.data() + parseBufferUsed_, data, toCopy);
    parseBufferUsed_ += toCopy;

    // Try to parse frames
    size_t offset = 0;
    while (offset < parseBufferUsed_) {
        std::vector<float> channels;
        size_t bytesConsumed = 0;

        ParseResult result = SensorProtocol::parseBinary(
            parseBuffer_.data() + offset, parseBufferUsed_ - offset, channels, bytesConsumed);

        if (result == ParseResult::Success) {
            // Update working buffer
            if (channels.size() == workingBuffer_.size()) {
                workingBuffer_ = channels;

                // Write to triple buffer
                dataBuffer_->write(workingBuffer_.data(), workingBuffer_.size());

                samplesReceived_++;
            }

            offset += bytesConsumed;
        } else if (result == ParseResult::Incomplete) {
            // Need more data
            break;
        } else {
            // Parse error - skip one byte and try again
            parseErrors_++;
            offset++;
        }
    }

    // Compact parse buffer
    if (offset > 0) {
        std::memmove(
            parseBuffer_.data(), parseBuffer_.data() + offset, parseBufferUsed_ - offset);
        parseBufferUsed_ -= offset;
    }

    // Reset if buffer is full without valid frame
    if (parseBufferUsed_ == parseBuffer_.size()) {
        parseBufferUsed_ = 0;
        parseErrors_++;
    }
}

int32_t SensorControlCHOP::getNumInfoCHOPChans(void* reserved) {
    (void)reserved;
    return 3;
}

void SensorControlCHOP::getInfoCHOPChan(int32_t index,
                                        OP_InfoCHOPChan* chan,
                                        void* reserved) {
    (void)reserved;

    switch (index) {
        case 0:
            chan->name->setString("samples_received");
            chan->value = static_cast<float>(samplesReceived_.load());
            break;
        case 1:
            chan->name->setString("parse_errors");
            chan->value = static_cast<float>(parseErrors_.load());
            break;
        case 2:
            chan->name->setString("connected");
            chan->value = connected_ ? 1.0f : 0.0f;
            break;
    }
}

void SensorControlCHOP::getWarningString(OP_String* warning, void* reserved) {
    (void)reserved;

    if (parseErrors_ > 100) {
        warning->setString("High parse error rate - check protocol/wiring");
    }
}

void SensorControlCHOP::getErrorString(OP_String* error, void* reserved) {
    (void)reserved;

    std::lock_guard<std::mutex> lock(errorMutex_);
    if (!lastError_.empty()) {
        error->setString(lastError_.c_str());
    }
}
