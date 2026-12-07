# API Reference

## SensorControlCHOP Class

Main operator class implementing the TouchDesigner CHOP interface.

### Constructor

```cpp
explicit SensorControlCHOP(const TD::OP_NodeInfo* info);
```

Creates a new instance of the operator.

**Parameters:**
- `info` - Node information provided by TouchDesigner

### TouchDesigner Interface Methods

#### getGeneralInfo

```cpp
void getGeneralInfo(TD::CHOP_GeneralInfo* ginfo,
                    const TD::OP_Inputs* inputs,
                    void* reserved) override;
```

Specifies general operator behavior.

**Returns:**
- `ginfo->cookEveryFrame = true` - Continuous cooking
- `ginfo->timeslice = true` - Timesliced output mode

#### getOutputInfo

```cpp
bool getOutputInfo(TD::CHOP_OutputInfo* info,
                   const TD::OP_Inputs* inputs,
                   void* reserved) override;
```

Defines output specification.

**Returns:**
- `info->numChannels` - From `Channels` parameter
- `info->sampleRate` - From `Samplerate` parameter
- `true` - Operator defines output

#### getChannelName

```cpp
void getChannelName(int32_t index,
                    TD::OP_String* name,
                    const TD::OP_Inputs* inputs,
                    void* reserved) override;
```

Provides channel names.

**Parameters:**
- `index` - Channel index (0-based)

**Returns:**
- `name` - Set to `"sensor0"`, `"sensor1"`, etc.

#### execute

```cpp
void execute(TD::CHOP_Output* output,
             const TD::OP_Inputs* inputs,
             void* reserved) override;
```

Main execution - fills output buffer with sensor data.

**Behavior:**
- If not connected or disabled: outputs zeros
- If connected: fills with latest sensor data
- Holds values across all samples in timeslice

#### setupParameters

```cpp
void setupParameters(TD::OP_ParameterManager* manager,
                     void* reserved) override;
```

Creates all operator parameters. See [Parameters](#parameters) section.

#### pulsePressed

```cpp
void pulsePressed(const char* name, void* reserved) override;
```

Handles pulse button presses.

**Supported Buttons:**
- `"Connect"` - Initiates connection
- `"Disconnect"` - Closes connection

### Info CHOP Methods

#### getNumInfoCHOPChans

```cpp
int32_t getNumInfoCHOPChans(void* reserved) override;
```

**Returns:** `3` - Number of info channels

#### getInfoCHOPChan

```cpp
void getInfoCHOPChan(int32_t index,
                     TD::OP_InfoCHOPChan* chan,
                     void* reserved) override;
```

Provides info channel values.

**Info Channels:**

| Index | Name | Description |
|-------|------|-------------|
| 0 | `samples_received` | Total samples successfully parsed |
| 1 | `parse_errors` | Total protocol parsing errors |
| 2 | `connected` | Connection status (0=disconnected, 1=connected) |

### Status Methods

#### getWarningString

```cpp
void getWarningString(TD::OP_String* warning,
                      void* reserved) override;
```

Provides warning messages (yellow node state).

**Warnings:**
- High parse error rate (> 100 errors)

#### getErrorString

```cpp
void getErrorString(TD::OP_String* error,
                    void* reserved) override;
```

Provides error messages (red node state).

**Errors:**
- Serial port connection failures
- Communication thread errors

## Parameters

### Input Parameters

#### Enabled

- **Type:** Toggle
- **Default:** On (1)
- **Description:** Enable/disable sensor data output

#### Port

- **Type:** String
- **Default:** `"COM3"` (Windows), `"/dev/ttyUSB0"` (Linux/macOS)
- **Description:** Serial port device name

#### Baudrate

- **Type:** Menu (String)
- **Options:** 9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600
- **Default:** 115200
- **Description:** Serial communication baud rate

#### Channels

- **Type:** Integer
- **Default:** 8
- **Range:** 1 - 128
- **Slider:** 1 - 64
- **Description:** Number of sensor channels

#### Samplerate

- **Type:** Float
- **Default:** 1000.0
- **Range:** 1.0 - unlimited
- **Slider:** 60.0 - 10000.0
- **Description:** Sensor sample rate in Hz

#### Protocol

- **Type:** Menu (String)
- **Options:** Binary, ASCII, OSC
- **Default:** Binary
- **Description:** Communication protocol type

#### Buffersize

- **Type:** Integer
- **Default:** 4096
- **Range:** 512 - unlimited
- **Slider:** 512 - 32768
- **Description:** Parse buffer size in bytes

### Action Parameters

#### Connect

- **Type:** Pulse
- **Description:** Initiate serial port connection

#### Disconnect

- **Type:** Pulse
- **Description:** Close serial port connection

## SerialPort Class

Cross-platform serial communication interface.

### Methods

#### open

```cpp
bool open(const std::string& port, int baudRate);
```

Opens serial port with specified settings.

**Parameters:**
- `port` - Device name (e.g., `"COM3"`, `"/dev/ttyUSB0"`)
- `baudRate` - Baud rate (9600 - 921600)

**Returns:** `true` on success, `false` on failure

#### close

```cpp
void close();
```

Closes serial port if open.

#### isOpen

```cpp
bool isOpen() const;
```

**Returns:** `true` if port is currently open

#### read

```cpp
int read(uint8_t* buffer, size_t size);
```

Non-blocking read from serial port.

**Parameters:**
- `buffer` - Destination buffer
- `size` - Maximum bytes to read

**Returns:** Number of bytes read, or -1 on error

#### write

```cpp
int write(const uint8_t* data, size_t size);
```

Writes data to serial port.

**Parameters:**
- `data` - Data to write
- `size` - Number of bytes

**Returns:** Number of bytes written, or -1 on error

#### setTimeout

```cpp
bool setTimeout(int milliseconds);
```

Sets read timeout.

**Parameters:**
- `milliseconds` - Timeout in milliseconds

**Returns:** `true` on success

#### flush

```cpp
bool flush();
```

Flushes input and output buffers.

**Returns:** `true` on success

#### listPorts (static)

```cpp
static std::vector<std::string> listPorts();
```

Enumerates available serial ports.

**Returns:** Vector of port names

#### getLastError

```cpp
std::string getLastError() const;
```

**Returns:** Last error message

## SensorProtocol Class

Protocol parsing utilities.

### Methods

#### parseBinary

```cpp
static ParseResult parseBinary(
    const uint8_t* data,
    size_t length,
    std::vector<float>& channels,
    size_t& bytesConsumed);
```

Parses binary framed protocol.

**Frame Format:**
```
[0xAA][COUNT][DATA...][CHECKSUM][0xBB]
```

**Parameters:**
- `data` - Input buffer
- `length` - Buffer size
- `channels` - Output channel values (normalized 0-1)
- `bytesConsumed` - Bytes used from buffer

**Returns:**
- `ParseResult::Success` - Frame parsed successfully
- `ParseResult::Incomplete` - Need more data
- `ParseResult::Error` - Parse error

#### parseASCII

```cpp
static ParseResult parseASCII(
    const uint8_t* data,
    size_t length,
    std::vector<float>& channels,
    size_t& bytesConsumed);
```

Parses ASCII comma-separated values.

**Format:**
```
123.45,234.56,345.67\n
```

**Parameters:** Same as `parseBinary`

**Returns:** Same as `parseBinary`

## TripleBuffer Class

Lock-free triple buffer template.

### Template

```cpp
template<typename T>
class TripleBuffer
```

### Constructor

```cpp
explicit TripleBuffer(size_t capacity);
```

**Parameters:**
- `capacity` - Number of elements per buffer

### Methods

#### write

```cpp
void write(const T* data, size_t count);
```

Writes new data (called by writer thread).

**Parameters:**
- `data` - Source data
- `count` - Number of elements

**Thread Safety:** Safe to call from one writer thread

#### read

```cpp
const std::vector<T>& read();
```

Reads latest data (called by reader thread).

**Returns:** Reference to latest complete buffer

**Thread Safety:** Safe to call from one reader thread

#### capacity

```cpp
size_t capacity() const;
```

**Returns:** Buffer capacity

## Plugin Entry Points

### FillCHOPPluginInfo

```cpp
void FillCHOPPluginInfo(CHOP_PluginInfo* info);
```

Provides plugin metadata to TouchDesigner.

### CreateCHOPInstance

```cpp
CHOP_CPlusPlusBase* CreateCHOPInstance(const OP_NodeInfo* info);
```

Creates new operator instance.

### DestroyCHOPInstance

```cpp
void DestroyCHOPInstance(CHOP_CPlusPlusBase* instance);
```

Destroys operator instance.

## Usage Examples

### Basic Connection

```cpp
// In execute(), cache parameters
cachedPort_ = params_.evalPort(inputs);
cachedBaudRate_ = params_.evalBaudRate(inputs);
cachedChannels_ = params_.evalChannels(inputs);

// In pulsePressed()
if (strcmp(name, "Connect") == 0) {
    connect(cachedPort_, cachedBaudRate_, cachedChannels_);
}
```

### Reading Latest Data

```cpp
void execute(CHOP_Output* output, const OP_Inputs* inputs, void*) {
    if (!connected_ || !dataBuffer_) {
        // Output zeros
        return;
    }
    
    const std::vector<float>& latestData = dataBuffer_->read();
    
    for (int ch = 0; ch < output->numChannels; ch++) {
        float value = latestData[ch];
        for (int s = 0; s < output->numSamples; s++) {
            output->channels[ch][s] = value;
        }
    }
}
```

### Error Checking

```cpp
if (!serialPort_.open(port, baudRate)) {
    lastError_ = serialPort_.getLastError();
    return false;
}
```

## See Also

- [Architecture](architecture.md)
- [Protocol Specification](protocol-spec.md)
- [TouchDesigner Custom Operator Documentation](https://docs.derivative.ca/Custom_Operators)
