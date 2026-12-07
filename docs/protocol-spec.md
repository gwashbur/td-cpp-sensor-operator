# Sensor Control Protocol Specification

## Overview

The SensorControlCHOP supports multiple protocols for sensor data communication. This document specifies the binary and ASCII protocols used for serial/USB data transfer.

## Binary Framed Protocol (Default)

The binary protocol uses a framed format with start/end markers and checksum validation.

### Frame Structure

```
┌──────┬───────┬──────────────┬──────────┬────┐
│START │ COUNT │     DATA     │ CHECKSUM │END │
│ 1B   │  1B   │  COUNT × 2B  │    1B    │ 1B │
└──────┴───────┴──────────────┴──────────┴────┘
```

### Field Definitions

| Field | Size | Type | Description |
|-------|------|------|-------------|
| START | 1 byte | uint8 | Frame start marker: `0xAA` |
| COUNT | 1 byte | uint8 | Number of channels (1-128) |
| DATA | COUNT × 2 bytes | uint16[] | Channel values (big-endian) |
| CHECKSUM | 1 byte | uint8 | Simple sum of COUNT + DATA bytes |
| END | 1 byte | uint8 | Frame end marker: `0xBB` |

### Frame Size

```
frame_size = 1 + 1 + (COUNT × 2) + 1 + 1
           = 4 + (COUNT × 2) bytes

Examples:
- 1 channel:  6 bytes
- 8 channels: 20 bytes
- 32 channels: 68 bytes
```

### Data Format

Channel values are 16-bit unsigned integers representing 12-bit ADC values:

```
Value Range: 0 - 4095 (12-bit ADC)
Encoding:    Big-endian (MSB first)
Normalized:  value / 4095.0 → [0.0, 1.0]
```

**Example encoding:**
```cpp
uint16_t adcValue = 2048;  // Mid-scale
data[0] = (adcValue >> 8) & 0xFF;  // High byte: 0x08
data[1] = adcValue & 0xFF;          // Low byte: 0x00
```

### Checksum Calculation

Simple 8-bit sum of COUNT and DATA bytes:

```cpp
uint8_t checksum = 0;
checksum += COUNT;
for (int i = 0; i < COUNT * 2; i++) {
    checksum += DATA[i];
}
// Use lower 8 bits (implicit with uint8_t)
```

### Example Frame (8 Channels)

**Binary representation:**
```
Offset  Hex                                          ASCII
0x0000  AA 08 0F FF 0F FF 0F FF 0F FF 0F FF 0F FF   ............
0x0010  0F FF 0F FF 2E BB                            ....
```

**Breakdown:**
```
0xAA        - Start marker
0x08        - 8 channels
0x0F 0xFF   - Channel 0: 4095 (max)
0x0F 0xFF   - Channel 1: 4095 (max)
0x0F 0xFF   - Channel 2: 4095 (max)
0x0F 0xFF   - Channel 3: 4095 (max)
0x0F 0xFF   - Channel 4: 4095 (max)
0x0F 0xFF   - Channel 5: 4095 (max)
0x0F 0xFF   - Channel 6: 4095 (max)
0x0F 0xFF   - Channel 7: 4095 (max)
0x2E        - Checksum: 8 + (8 × (0x0F + 0xFF)) = 0x82E → 0x2E
0xBB        - End marker
```

### Error Handling

**Parse Errors:**
1. Missing start marker → `ParseResult::Error`
2. Incomplete frame → `ParseResult::Incomplete`
3. Missing end marker → `ParseResult::Error`
4. Checksum mismatch → `ParseResult::Error`

**Recovery:**
On error, parser skips one byte and retries, allowing resynchronization.

### Implementation Example (Microcontroller)

```cpp
// Arduino/ESP32 example
void sendSensorFrame(uint16_t channels[], uint8_t count) {
    uint8_t frame[256];
    int pos = 0;
    
    // Start marker
    frame[pos++] = 0xAA;
    
    // Channel count
    frame[pos++] = count;
    
    // Calculate checksum as we build frame
    uint8_t checksum = count;
    
    // Channel data
    for (uint8_t i = 0; i < count; i++) {
        uint16_t value = channels[i];
        frame[pos] = (value >> 8) & 0xFF;
        checksum += frame[pos++];
        frame[pos] = value & 0xFF;
        checksum += frame[pos++];
    }
    
    // Checksum
    frame[pos++] = checksum;
    
    // End marker
    frame[pos++] = 0xBB;
    
    // Send
    Serial.write(frame, pos);
}
```

## ASCII Protocol

The ASCII protocol uses human-readable comma-separated values.

### Format

```
value0,value1,value2,...,valueN\n
```

### Specification

- **Delimiter:** Comma (`,`)
- **Line ending:** Newline (`\n`)
- **Value format:** Floating-point decimal
- **Example:** `123.45,234.56,345.67,456.78\n`

### Field Definitions

| Field | Type | Description |
|-------|------|-------------|
| valueN | float | Channel value (any float format) |
| \n | char | Line terminator |

### Example Frames

**8 channels, normalized:**
```
0.5,0.75,0.25,1.0,0.0,0.33,0.66,0.99\n
```

**4 channels, raw ADC:**
```
2048,3072,1024,4095\n
```

**Variable precision:**
```
1.234567,2.3,45.6789,100.0\n
```

### Parse Rules

1. Split line on comma
2. Convert each field to float
3. Store in channels vector
4. Fields can be any valid float representation
5. Leading/trailing whitespace ignored

### Error Handling

**Parse Errors:**
1. No newline found → `ParseResult::Incomplete`
2. Invalid float format → `ParseResult::Error`
3. Empty line → `ParseResult::Error`

### Advantages

- **Human readable** - Easy to debug with serial monitor
- **Flexible** - Variable channel count per line
- **Tool support** - Works with any terminal

### Disadvantages

- **Higher bandwidth** - 3-5× more bytes than binary
- **Parse overhead** - String to float conversion
- **Variable timing** - Parsing time varies with value

### Implementation Example (Microcontroller)

```cpp
// Arduino/ESP32 example
void sendSensorFrameASCII(float channels[], uint8_t count) {
    for (uint8_t i = 0; i < count; i++) {
        Serial.print(channels[i], 6);  // 6 decimal places
        if (i < count - 1) {
            Serial.print(',');
        }
    }
    Serial.println();  // \n
}
```

## Protocol Comparison

| Feature | Binary | ASCII |
|---------|--------|-------|
| **Bytes/sample** | 2 bytes | 5-10 bytes |
| **8 channels** | 20 bytes | 60-100 bytes |
| **Parse speed** | Fast | Moderate |
| **Error detection** | Checksum | None* |
| **Human readable** | No | Yes |
| **Debugging** | Harder | Easier |
| **Best for** | Production | Development |

*Can add checksums to ASCII if needed

## Sample Rate Guidelines

### Maximum Rates by Protocol

**Binary (20-byte frame, 8 channels):**
```
Baud Rate   Max Sample Rate   Notes
9600        48 Hz             Minimum
19200       96 Hz             Basic
38400       192 Hz            Good
57600       288 Hz            Better
115200      576 Hz            Recommended
230400      1152 Hz           High-speed
460800      2304 Hz           Very high-speed
921600      4608 Hz           Maximum
```

**ASCII (80-byte frame, 8 channels):**
```
Baud Rate   Max Sample Rate   Notes
9600        12 Hz             Minimum
19200       24 Hz             Basic
38400       48 Hz             Good
57600       72 Hz             Better
115200      144 Hz            Recommended
230400      288 Hz            High-speed
```

**Calculation:**
```
max_sample_rate = (baud_rate / 10) / frame_size

Where:
- baud_rate / 10 → bytes per second (1 start + 8 data + 1 stop bit)
- frame_size → bytes per frame
```

## Extending the Protocol

### Adding New Protocols

To add a new protocol:

1. **Define protocol format**
2. **Implement parser** in `SensorProtocol.cpp`:
   ```cpp
   ParseResult SensorProtocol::parseCustom(
       const uint8_t* data,
       size_t length,
       std::vector<float>& channels,
       size_t& bytesConsumed)
   {
       // Implementation
   }
   ```
3. **Update protocol enum** in `Parameters.h`:
   ```cpp
   enum class ProtocolType { Binary, ASCII, OSC, Custom };
   ```
4. **Add menu option** in `Parameters.cpp`
5. **Call parser** in `SensorControlCHOP::processReceivedData()`

### OSC Protocol (Future)

Open Sound Control protocol over serial (possible future addition):

```
/sensors/0 123.45
/sensors/1 234.56
...
```

## Testing

### Virtual Serial Ports

**Windows:**
- Use [com0com](http://com0com.sourceforge.net/)
- Create virtual port pair (e.g., COM3 ↔ COM4)

**Linux:**
```bash
socat -d -d pty,raw,echo=0 pty,raw,echo=0
# Creates: /dev/pts/X ↔ /dev/pts/Y
```

**macOS:**
```bash
socat -d -d pty,raw,echo=0 pty,raw,echo=0
# Or use built-in virtual serial port
```

### Test Data Generator

```python
# Python test script
import serial
import struct
import time

ser = serial.Serial('COM4', 115200)  # Virtual port

def send_binary_frame(channels):
    count = len(channels)
    frame = bytearray()
    frame.append(0xAA)  # Start
    frame.append(count)  # Count
    
    checksum = count
    for value in channels:
        # Convert to 12-bit (0-4095)
        val = int(value * 4095)
        hi = (val >> 8) & 0xFF
        lo = val & 0xFF
        frame.append(hi)
        frame.append(lo)
        checksum += hi + lo
    
    frame.append(checksum & 0xFF)  # Checksum
    frame.append(0xBB)  # End
    
    ser.write(frame)

# Send test pattern at 100 Hz
while True:
    channels = [0.5, 0.75, 0.25, 1.0, 0.0, 0.33, 0.66, 0.99]
    send_binary_frame(channels)
    time.sleep(0.01)  # 100 Hz
```

## References

- Serial Communication Basics
- TouchDesigner CHOP Protocol Guidelines
- Real-Time Data Streaming Best Practices
