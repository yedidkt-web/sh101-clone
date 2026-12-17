#pragma once

#include <array>
#include <atomic>
#include <cstdint>

// Single-writer (audio thread) / single-reader (UI thread) scope buffer.
// No locks and no allocation: processBlock only stores floats, the editor
// copies the newest window in its timer callback.
class ScopeBuffer
{
public:
    static constexpr int size = 4096;
    static constexpr int mask = size - 1;

    void push (float sample) noexcept
    {
        const int p = writePos.load (std::memory_order_relaxed);
        data[static_cast<size_t> (p)] = sample;
        writePos.store ((p + 1) & mask, std::memory_order_release);
    }

    // Copies the newest n samples (n <= size) into dest in chronological order.
    void copyLatest (float* dest, int n) const noexcept
    {
        n = n > size ? size : (n < 0 ? 0 : n);
        const int w = writePos.load (std::memory_order_acquire);
        int idx = (w - n) & mask;
        for (int i = 0; i < n; ++i)
        {
            dest[i] = data[static_cast<size_t> (idx)];
            idx = (idx + 1) & mask;
        }
    }

    void clear() noexcept
    {
        for (auto& v : data)
            v.store (0.0f, std::memory_order_relaxed);
        writePos.store (0, std::memory_order_release);
    }

private:
    std::array<std::atomic<float>, size> data {};
    std::atomic<int> writePos { 0 };
};
