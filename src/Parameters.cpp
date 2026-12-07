/*
 * Parameter implementation for SensorControlCHOP
 */

#include "Parameters.h"

#include <cstdlib>
#include <cstring>

void Parameters::setup(TD::OP_ParameterManager* manager) {
    // Enable toggle
    {
        TD::OP_NumericParameter np;
        np.name = PARAM_ENABLED;
        np.label = "Enabled";
        np.defaultValues[0] = 1.0;
        manager->appendToggle(np);
    }

    // Serial port
    {
        TD::OP_StringParameter sp;
        sp.name = PARAM_PORT;
        sp.label = "Serial Port";
#ifdef _WIN32
        sp.defaultValue = "COM3";
#else
        sp.defaultValue = "/dev/ttyUSB0";
#endif
        manager->appendString(sp);
    }

    // Baud rate menu
    {
        TD::OP_StringParameter sp;
        sp.name = PARAM_BAUDRATE;
        sp.label = "Baud Rate";
        sp.defaultValue = "115200";
        const char* names[] = {"9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"};
        const char* labels[] = {"9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"};
        manager->appendMenu(sp, 8, names, labels);
    }

    // Number of channels
    {
        TD::OP_NumericParameter np;
        np.name = PARAM_CHANNELS;
        np.label = "Channels";
        np.defaultValues[0] = 8;
        np.minSliders[0] = 1;
        np.maxSliders[0] = 64;
        np.minValues[0] = 1;
        np.maxValues[0] = 128;
        np.clampMins[0] = true;
        np.clampMaxes[0] = true;
        manager->appendInt(np);
    }

    // Sample rate
    {
        TD::OP_NumericParameter np;
        np.name = PARAM_SAMPLERATE;
        np.label = "Sample Rate";
        np.defaultValues[0] = 1000.0;
        np.minSliders[0] = 60.0;
        np.maxSliders[0] = 10000.0;
        np.minValues[0] = 1.0;
        np.clampMins[0] = true;
        manager->appendFloat(np);
    }

    // Protocol menu
    {
        TD::OP_StringParameter sp;
        sp.name = PARAM_PROTOCOL;
        sp.label = "Protocol";
        sp.defaultValue = "Binary";
        const char* names[] = {"Binary", "ASCII", "OSC"};
        const char* labels[] = {"Binary", "ASCII", "OSC"};
        manager->appendMenu(sp, 3, names, labels);
    }

    // Buffer size
    {
        TD::OP_NumericParameter np;
        np.name = PARAM_BUFFERSIZE;
        np.label = "Buffer Size";
        np.defaultValues[0] = 4096;
        np.minSliders[0] = 512;
        np.maxSliders[0] = 32768;
        np.minValues[0] = 512;
        np.clampMins[0] = true;
        manager->appendInt(np);
    }

    // Connect button
    {
        TD::OP_NumericParameter np;
        np.name = PARAM_CONNECT;
        np.label = "Connect";
        manager->appendPulse(np);
    }

    // Disconnect button
    {
        TD::OP_NumericParameter np;
        np.name = PARAM_DISCONNECT;
        np.label = "Disconnect";
        manager->appendPulse(np);
    }
}

bool Parameters::evalEnabled(const TD::OP_Inputs* inputs) const {
    return inputs->getParInt(PARAM_ENABLED) != 0;
}

const char* Parameters::evalPort(const TD::OP_Inputs* inputs) const {
    return inputs->getParString(PARAM_PORT);
}

int Parameters::evalBaudRate(const TD::OP_Inputs* inputs) const {
    const char* menu = inputs->getParString(PARAM_BAUDRATE);
    return atoi(menu);
}

int Parameters::evalChannels(const TD::OP_Inputs* inputs) const {
    return inputs->getParInt(PARAM_CHANNELS);
}

double Parameters::evalSampleRate(const TD::OP_Inputs* inputs) const {
    return inputs->getParDouble(PARAM_SAMPLERATE);
}

ProtocolType Parameters::evalProtocol(const TD::OP_Inputs* inputs) const {
    const char* menu = inputs->getParString(PARAM_PROTOCOL);
    if (strcmp(menu, "ASCII") == 0)
        return ProtocolType::ASCII;
    if (strcmp(menu, "OSC") == 0)
        return ProtocolType::OSC;
    return ProtocolType::Binary;
}

int Parameters::evalBufferSize(const TD::OP_Inputs* inputs) const {
    return inputs->getParInt(PARAM_BUFFERSIZE);
}
