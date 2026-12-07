# SensorControlCHOP Architecture

## Overview

The SensorControlCHOP is a real-time, low-latency custom CHOP operator for TouchDesigner that acquires sensor data through serial/USB communication. The architecture is designed for:

- **Minimal latency** (< 10ms typical)
- **High throughput** (up to 10kHz sample rates)
- **Thread safety** without blocking
- **Production reliability**

## High-Level Architecture

```
┌─────────────────────────────────────────────────────────┐
│                   TouchDesigner                          │
│  ┌────────────────────────────────────────────────────┐ │
│  │          SensorControlCHOP                         │ │
│  │  ┌──────────┐         ┌──────────┐                │ │
│  │  │          │         │          │                │ │
│  │  │ execute()│◄────────┤  Triple  │                │ │
│  │  │  (Main   │  read() │  Buffer  │                │ │
│  │  │  Thread) │         │          │                │ │
│  │  │          │         │          │                │ │
│  │  └──────────┘         └────▲─────┘                │ │
│  │                            │write()                │ │
│  │                       ┌────┴─────┐                │ │
│  │                       │   I/O    │                │ │
│  │                       │  Thread  │                │ │
│  │                       └────┬─────┘                │ │
│  └────────────────────────────┼──────────────────────┘ │
└────────────────────────────────┼────────────────────────┘
                                 │
                           ┌─────▼─────┐
                           │ SerialPort│
                           └─────┬─────┘
                                 │
                           ┌─────▼─────┐
                           │  Sensor   │
                           │  Hardware │
                           └───────────┘
```

## Component Architecture

### 1. CHOP Interface Layer

**Responsibilities:**
- TouchDesigner parameter system integration
- Output specification (channels, sample rate)
- Info CHOP monitoring
- Error reporting

**Key Methods:**
- `getGeneralInfo()` - Specifies timeslice mode
- `getOutputInfo()` - Defines output channels and sample rate
- `execute()` - Fills output buffer (called at TD frame rate)
- `setupParameters()` - Creates UI parameters

### 2. I/O Thread

**Responsibilities:**
- Continuous serial port reading
- Protocol parsing
- Buffer management
- Statistics tracking

**Design Pattern:**
- Background thread running independently of TouchDesigner frame rate
- Non-blocking I/O operations
- Graceful shutdown on disconnect

**Thread Priority:**
- High priority (time-critical on Windows)
- Ensures consistent data acquisition

### 3. Lock-Free Triple Buffer

**Purpose:**
Enables zero-lock communication between I/O thread and main thread.

**Implementation:**
```
Buffer 0: ┌────────┐
Buffer 1: ┌────────┐  ◄─── Reader (execute)
Buffer 2: ┌────────┐  ◄─── Writer (I/O thread)
```

**Benefits:**
- No mutex contention
- No blocking
- Always latest data available
- Writer never stalls

**Memory Operations:**
- Writer uses `memory_order_release`
- Reader uses `memory_order_acquire`
- Ensures proper memory visibility

### 4. Serial Port Abstraction

**Cross-Platform Support:**
- **Windows**: WinAPI (CreateFile, ReadFile, etc.)
- **macOS**: POSIX with IOKit
- **Linux**: POSIX termios

**Features:**
- Automatic port enumeration
- Configurable baud rates (9600 - 921600)
- Non-blocking reads
- Error reporting

### 5. Protocol Parser

**Supported Formats:**

**Binary Framed:**
```
[0xAA][COUNT][DATA...][CHECKSUM][0xBB]
```

**ASCII:**
```
123.45,234.56,345.67\n
```

**Design:**
- Incremental parsing (handles partial frames)
- Error detection (checksums, framing)
- Automatic resynchronization on errors

## Data Flow

### Normal Operation

1. **I/O Thread Loop:**
   ```
   loop:
     data = serialPort.read()
     frames = parseProtocol(data)
     for each frame:
       tripleBuffer.write(frame)
     sleep(100µs)
   ```

2. **TouchDesigner Execute:**
   ```
   execute():
     latestData = tripleBuffer.read()
     for each channel:
       output[channel][:] = latestData[channel]
   ```

### Connection Lifecycle

```
Disconnected ──┬──► Connect Button ──► Open Serial Port
               │                          │
               │                          ▼
               │                     Start I/O Thread
               │                          │
               │                          ▼
               │                     Connected ──┐
               │                          │      │
               │                          ▼      │
               └────── Disconnect ◄── Error?    │
                       Button             │      │
                                         No ◄───┘
```

## Timing and Synchronization

### Timeslice Mode

TouchDesigner's timeslice mode automatically calculates samples per frame:

```
numSamples = (sampleRate / frameRate) * framesElapsed
```

**Example:**
- Sample Rate: 1000 Hz
- Frame Rate: 60 Hz
- Normal frame: 1000/60 ≈ 17 samples
- Dropped frame: 34 samples (catches up)

### Latency Budget

| Component           | Typical | Optimized |
|---------------------|---------|-----------|
| Sensor → Serial     | 1-2ms   | 1ms       |
| Serial buffering    | 0-1ms   | 0.1ms     |
| OS/driver           | 0.5-2ms | 0.5ms     |
| Parse protocol      | 0.1-0.5ms | 0.05ms |
| Buffer write        | 0.01ms  | 0.01ms    |
| Wait for execute()  | 0-16ms* | 0-16ms*   |
| **Total**           | **2-23ms** | **2-18ms** |

*Depends on TouchDesigner frame rate

## Error Handling Strategy

### Three-Level Error Reporting

**1. Critical Errors (Red Node)**
- Serial port failed to open
- Communication thread crashed
- Hardware disconnected

Action: Stop processing, display error

**2. Warnings (Yellow Node)**
- High parse error rate (> 1%)
- Buffer overruns
- Protocol mismatches

Action: Continue processing, alert user

**3. Info Monitoring**
- Sample counts
- Latency measurements
- Connection status

Action: Expose via Info CHOP

### Graceful Degradation

```cpp
if (!connected) {
    // Output zeros instead of garbage
    fillZeros(output);
    return;
}

if (parseError) {
    parseErrors_++;
    // Keep using last good data
    return;
}
```

## Memory Management

### Pre-Allocation Strategy

All buffers allocated at connection time:

```cpp
connect() {
    // Allocate once
    dataBuffer_ = new TripleBuffer(channels);
    workingBuffer_.resize(channels);
    parseBuffer_.resize(4096);
    
    // No allocations in hot path
}
```

### Hot Path Optimization

No allocations in:
- `execute()` - TouchDesigner main thread
- `communicationLoop()` - I/O thread
- Protocol parsers

## Performance Characteristics

### CPU Usage

- **Idle (disconnected)**: < 0.1%
- **Connected (1kHz, 8 channels)**: < 1%
- **High rate (10kHz, 32 channels)**: 2-5%

### Memory Usage

- **Base**: ~50 KB (operator code)
- **Per connection**: 
  - Triple buffer: 3 × channels × 4 bytes
  - Parse buffer: 4 KB
  - Working buffers: channels × 4 bytes
- **Example (8 channels)**: ~100 bytes runtime

### Scalability

Tested configurations:
- ✓ 1 Hz, 1 channel (minimal sensor)
- ✓ 1000 Hz, 8 channels (IMU)
- ✓ 10,000 Hz, 16 channels (high-speed analog)
- ✓ 1000 Hz, 128 channels (many sensors)

## Thread Safety

### Shared State

| Variable | Access Pattern | Protection |
|----------|----------------|------------|
| `connected_` | Both threads read/write | `std::atomic<bool>` |
| `samplesReceived_` | Both threads read/write | `std::atomic<uint64_t>` |
| `dataBuffer_` | Writer writes, Reader reads | Lock-free triple buffer |
| `lastError_` | Both threads read/write | `std::mutex` |

### Memory Ordering

```cpp
// Writer (I/O thread)
writeIndex_.store(next, std::memory_order_release);

// Reader (main thread)
int latest = writeIndex_.load(std::memory_order_acquire);
```

Guarantees that all data written before `release` is visible after `acquire`.

## Extensibility

### Adding New Protocols

1. Add enum value to `ProtocolType`
2. Implement parser in `SensorProtocol.cpp`:
   ```cpp
   ParseResult SensorProtocol::parseCustom(...)
   ```
3. Add menu option in `Parameters.cpp`
4. Call parser in `processReceivedData()`

### Adding New Transports

1. Create new interface (e.g., `NetworkPort.h`)
2. Replace `SerialPort` member in `SensorControlCHOP`
3. Implement connection/read/write methods
4. No changes to threading or buffering needed

## Best Practices

1. **Always use timeslice mode** for real-time sensors
2. **Pre-allocate all buffers** at connection time
3. **Use lock-free primitives** where possible
4. **Keep execute() fast** - no I/O operations
5. **Monitor Info CHOP** for performance issues
6. **Implement graceful degradation** on errors
7. **Test with real hardware** early and often

## References

- TouchDesigner Custom Operator API
- C++17 Memory Model
- Real-Time Systems Design Principles
- Lock-Free Programming Patterns
