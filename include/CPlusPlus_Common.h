/*
 * TouchDesigner C++ Common Definitions
 * This is a minimal stub for the actual TouchDesigner CPlusPlus_Common.h
 * In a real build, this comes from the TouchDesigner CustomOperatorSamples repository
 */

#pragma once

#include <cstdint>
#include <cstring>

#ifdef _WIN32
    #define DLLEXPORT __declspec(dllexport)
#else
    #define DLLEXPORT __attribute__((visibility("default")))
#endif

namespace TD {

// String wrapper for TouchDesigner
class OP_String {
public:
    void setString(const char* str) {
        if (str) {
            strncpy(buffer_, str, sizeof(buffer_) - 1);
            buffer_[sizeof(buffer_) - 1] = '\0';
        } else {
            buffer_[0] = '\0';
        }
    }

    const char* getString() const { return buffer_; }

private:
    char buffer_[4096];
};

// Node information
struct OP_NodeInfo {
    int32_t opId;
    const char* opType;
    void* privateData;
};

// Info CHOP channel
struct OP_InfoCHOPChan {
    OP_String* name;
    float value;
};

// Parameter types
struct OP_NumericParameter {
    const char* name;
    const char* label;
    double defaultValues[4];
    double minValues[4];
    double maxValues[4];
    double minSliders[4];
    double maxSliders[4];
    bool clampMins[4];
    bool clampMaxes[4];

    OP_NumericParameter() {
        name = nullptr;
        label = nullptr;
        for (int i = 0; i < 4; i++) {
            defaultValues[i] = 0.0;
            minValues[i] = 0.0;
            maxValues[i] = 1.0;
            minSliders[i] = 0.0;
            maxSliders[i] = 1.0;
            clampMins[i] = false;
            clampMaxes[i] = false;
        }
    }
};

struct OP_StringParameter {
    const char* name;
    const char* label;
    const char* defaultValue;

    OP_StringParameter() : name(nullptr), label(nullptr), defaultValue(nullptr) {}
};

// Parameter manager
class OP_ParameterManager {
public:
    virtual void appendInt(const OP_NumericParameter& param) = 0;
    virtual void appendFloat(const OP_NumericParameter& param) = 0;
    virtual void appendDouble(const OP_NumericParameter& param) = 0;
    virtual void appendString(const OP_StringParameter& param) = 0;
    virtual void appendToggle(const OP_NumericParameter& param) = 0;
    virtual void appendPulse(const OP_NumericParameter& param) = 0;
    virtual void appendMenu(const OP_NumericParameter& param,
                           int numItems,
                           const char* const* names,
                           const char* const* labels) = 0;
    virtual void appendMenu(const OP_StringParameter& param,
                           int numItems,
                           const char* const* names,
                           const char* const* labels) = 0;

protected:
    virtual ~OP_ParameterManager() = default;
};

// Input access
class OP_Inputs {
public:
    virtual int32_t getParInt(const char* name) const = 0;
    virtual double getParDouble(const char* name) const = 0;
    virtual const char* getParString(const char* name) const = 0;

protected:
    virtual ~OP_Inputs() = default;
};

}  // namespace TD
