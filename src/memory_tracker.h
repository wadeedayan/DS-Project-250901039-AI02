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
//
// FALLBACK: if the tracker causes trouble on some compiler, compile with -DNO_MEMTRACK
// (and add -lpsapi on Windows). Then the memory numbers come from the operating
// system (the process "working set") instead. They are less exact, but they work everywhere.
#pragma once
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

#ifdef NO_MEMTRACK

// ---------------- Fallback: ask the operating system ----------------
#ifdef _WIN32
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <psapi.h>

    namespace memtrack {
        inline std::size_t current() {
            PROCESS_MEMORY_COUNTERS pmc;
            pmc.cb = sizeof(pmc);
            if (!GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) return 0;
            return (std::size_t)pmc.WorkingSetSize;
        }
        inline std::size_t peak() {
            PROCESS_MEMORY_COUNTERS pmc;
            pmc.cb = sizeof(pmc);
            if (!GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) return 0;
            return (std::size_t)pmc.PeakWorkingSetSize;
        }
        inline void resetPeak() {}   // the OS peak cannot be reset
    }
#else
    namespace memtrack {
        inline std::size_t current() { return 0; }
        inline std::size_t peak() { return 0; }
        inline void resetPeak() {}
    }
#endif

#else

// ---------------- Main version: count every new/delete ----------------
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

// Every block starts with 16 bytes that store the block size, so delete knows how
// much memory is being returned. We only use plain bytes and memcpy here (no special
// alignment types), so this also works on old 32-bit compilers.
static const std::size_t MEMTRACK_HEADER = 16;

// "noinline": the compiler must not inline these functions. This avoids some
// false compiler warnings and keeps the new/delete cost the same for all structures.
#if defined(__GNUC__)
    #define MEMTRACK_NOINLINE __attribute__((noinline))
#else
    #define MEMTRACK_NOINLINE
#endif

MEMTRACK_NOINLINE void* operator new(std::size_t size) {
    char* raw = (char*)std::malloc(MEMTRACK_HEADER + size);
    if (raw == nullptr) throw std::bad_alloc();
    std::memcpy(raw, &size, sizeof(size));      // remember the size in the header
    memtrack::onAlloc(size);
    return raw + MEMTRACK_HEADER;               // the user gets the memory after the header
}

MEMTRACK_NOINLINE void operator delete(void* p) noexcept {
    if (p == nullptr) return;
    char* raw = (char*)p - MEMTRACK_HEADER;     // go back to the header
    std::size_t size = 0;
    std::memcpy(&size, raw, sizeof(size));
    memtrack::onFree(size);
    std::free(raw);
}

// The other forms of new/delete all use the two functions above
void* operator new[](std::size_t size) { return operator new(size); }
void operator delete[](void* p) noexcept { operator delete(p); }
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { operator delete(p); }

void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    try { return operator new(size); } catch (...) { return nullptr; }
}
void* operator new[](std::size_t size, const std::nothrow_t&) noexcept {
    try { return operator new(size); } catch (...) { return nullptr; }
}
void operator delete(void* p, const std::nothrow_t&) noexcept { operator delete(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { operator delete(p); }

#endif
