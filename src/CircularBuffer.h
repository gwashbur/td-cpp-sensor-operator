/*
 * Lock-Free Circular Buffer for Multi-threaded Sensor Data
 * Uses triple buffering to avoid locking between reader and writer
 */

#pragma once

#include <array>
#include <atomic>
#include <cstring>
#include <vector>

/**
 * Triple buffer implementation for lock-free communication between threads
 * Writer always has a buffer to write to, reader always gets latest complete data
 */
template <typename T>
class TripleBuffer {
public:
    explicit TripleBuffer(size_t capacity) {
        for (auto& buffer : buffers_) {
            buffer.resize(capacity);
        }
    }

    // Called by writer thread - stores new data
    void write(const T* data, size_t count) {
        int current = writeIndex_.load(std::memory_order_relaxed);
        int next = (current + 1) % 3;

        // Skip if would overwrite buffer being read
        int read = readIndex_.load(std::memory_order_acquire);
        if (next == read) {
            next = (next + 1) % 3;
        }

        // Copy data
        size_t copyCount = std::min(count, buffers_[next].size());
        std::memcpy(buffers_[next].data(), data, copyCount * sizeof(T));

        // Publish new buffer
        writeIndex_.store(next, std::memory_order_release);
    }

    // Called by reader thread - gets latest data
    const std::vector<T>& read() {
        int latest = writeIndex_.load(std::memory_order_acquire);
        readIndex_.store(latest, std::memory_order_relaxed);
        return buffers_[latest];
    }

    size_t capacity() const { return buffers_[0].size(); }

private:
    std::array<std::vector<T>, 3> buffers_;
    std::atomic<int> writeIndex_{0};
    std::atomic<int> readIndex_{1};
};

/**
 * Sensor sample structure for time-stamped multi-channel data
 */
struct SensorSample {
    double timestamp;
    std::vector<float> channels;

    SensorSample() : timestamp(0.0) {}

    explicit SensorSample(size_t numChannels) : timestamp(0.0), channels(numChannels, 0.0f) {}
};
