// memory_tracker.h
// This file measures how much memory the program uses.
//
// How: we replace C++'s "new" and "delete" with our own versions. On every new
// we note how many bytes were requested, and on every delete we subtract them.
// So we always know the "current" memory and the "peak" (highest) memory.
//
// Include this file in ONE .cpp file only (for example benchmarks/run_benchmarks.cpp
// or src/main.cpp), otherwise you get a "multiple definition" error.
//
// Note: it counts the bytes requested through new (the real heap use of the
// data structure). The small bookkeeping overhead of the operating system is not counted.
#pragma once
#include <cstddef>
#include <cstdlib>
#include <new>

namespace memtrack {
    inline std::size_t& currentRef() { static std::size_t v = 0; return v; }
    inline std::size_t& peakRef() { static std::size_t v = 0; return v; }

    inline std::size_t current() { return currentRef(); }
    inline std::size_t peak() { return peakRef(); }

    // Reset the peak to the current memory (to start a new measurement)
    inline void resetPeak() { peakRef() = currentRef(); }

    inline void onAlloc(std::size_t bytes) {
        currentRef() += bytes;
        if (currentRef() > peakRef()) peakRef() = currentRef();
    }
    inline void onFree(std::size_t bytes) { currentRef() -= bytes; }
}

// Every block starts with a small "header" that stores the block size,
// so delete knows how much memory is being returned.
// (alignas(16) keeps the pointer we give to the user 16-byte aligned.)
struct alignas(16) MemHeader {
    std::size_t size;
};

// "noinline": the compiler must not inline these functions. This avoids some
// false compiler warnings and keeps the new/delete cost the same for all three structures.
#if defined(__GNUC__)
    #define MEMTRACK_NOINLINE __attribute__((noinline))
#else
    #define MEMTRACK_NOINLINE
#endif

MEMTRACK_NOINLINE void* operator new(std::size_t size) {
    MemHeader* h = (MemHeader*)std::malloc(sizeof(MemHeader) + size);
    if (h == nullptr) throw std::bad_alloc();
    h->size = size;
    memtrack::onAlloc(size);
    return h + 1;            // give the user the memory right after the header
}

MEMTRACK_NOINLINE void operator delete(void* p) noexcept {
    if (p == nullptr) return;
    MemHeader* h = (MemHeader*)p - 1;   // go back to the header
    memtrack::onFree(h->size);
    std::free(h);
}

// Array versions (new[] / delete[])
void* operator new[](std::size_t size) { return operator new(size); }
void operator delete[](void* p) noexcept { operator delete(p); }
