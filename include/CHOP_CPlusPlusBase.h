/*
 * TouchDesigner CHOP C++ Base Class
 * This is a minimal stub for the actual TouchDesigner CHOP_CPlusPlusBase.h
 * In a real build, this comes from the TouchDesigner CustomOperatorSamples repository
 */

#pragma once

#include "CPlusPlus_Common.h"

namespace TD {

// CHOP General Info
struct CHOP_GeneralInfo {
    bool cookEveryFrame;
    bool cookEveryFrameIfAsked;
    bool timeslice;
    bool inputMatchIndex;

    CHOP_GeneralInfo()
        : cookEveryFrame(false),
          cookEveryFrameIfAsked(false),
          timeslice(false),
          inputMatchIndex(0) {}
};

// CHOP Output Info
struct CHOP_OutputInfo {
    int32_t numChannels;
    int32_t numSamples;
    float sampleRate;
    double startIndex;

    CHOP_OutputInfo() : numChannels(0), numSamples(0), sampleRate(60.0f), startIndex(0.0) {}
};

// CHOP Output (provided to execute())
struct CHOP_Output {
    int32_t numChannels;
    int32_t numSamples;
    float sampleRate;
    float** channels;  // channels[channel][sample]

    CHOP_Output() : numChannels(0), numSamples(0), sampleRate(60.0f), channels(nullptr) {}
};

// CHOP Plugin Info
struct CHOP_PluginInfo {
    int32_t apiVersion;
    struct CustomOPInfo {
        OP_String* opType;
        OP_String* opLabel;
        OP_String* authorName;
        OP_String* authorEmail;
        int32_t minInputs;
        int32_t maxInputs;
    } customOPInfo;

    CHOP_PluginInfo() : apiVersion(0) {
        customOPInfo.opType = nullptr;
        customOPInfo.opLabel = nullptr;
        customOPInfo.authorName = nullptr;
        customOPInfo.authorEmail = nullptr;
        customOPInfo.minInputs = 0;
        customOPInfo.maxInputs = 0;
    }
};

constexpr int32_t CHOPCPlusPlusAPIVersion = 1;

// Base class for CHOP operators
class CHOP_CPlusPlusBase {
public:
    virtual ~CHOP_CPlusPlusBase() = default;

    // General operator information
    virtual void getGeneralInfo(CHOP_GeneralInfo* ginfo, const OP_Inputs* inputs, void* reserved) {
        (void)ginfo;
        (void)inputs;
        (void)reserved;
    }

    // Output specification
    virtual bool getOutputInfo(CHOP_OutputInfo* info, const OP_Inputs* inputs, void* reserved) {
        (void)info;
        (void)inputs;
        (void)reserved;
        return false;
    }

    // Channel naming
    virtual void
    getChannelName(int32_t index, OP_String* name, const OP_Inputs* inputs, void* reserved) {
        (void)index;
        (void)name;
        (void)inputs;
        (void)reserved;
    }

    // Main execution - fill output
    virtual void execute(CHOP_Output* output, const OP_Inputs* inputs, void* reserved) {
        (void)output;
        (void)inputs;
        (void)reserved;
    }

    // Setup parameters
    virtual void setupParameters(OP_ParameterManager* manager, void* reserved) {
        (void)manager;
        (void)reserved;
    }

    // Pulse button handling
    virtual void pulsePressed(const char* name, void* reserved) {
        (void)name;
        (void)reserved;
    }

    // Info CHOP
    virtual int32_t getNumInfoCHOPChans(void* reserved) {
        (void)reserved;
        return 0;
    }

    virtual void getInfoCHOPChan(int32_t index, OP_InfoCHOPChan* chan, void* reserved) {
        (void)index;
        (void)chan;
        (void)reserved;
    }

    // Status messages
    virtual void getWarningString(OP_String* warning, void* reserved) {
        (void)warning;
        (void)reserved;
    }

    virtual void getErrorString(OP_String* error, void* reserved) {
        (void)error;
        (void)reserved;
    }
};

}  // namespace TD
