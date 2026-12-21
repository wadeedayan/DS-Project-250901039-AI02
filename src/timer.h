// timer.h
// A small stopwatch that measures time in milliseconds.
// On Windows it uses QueryPerformanceCounter (very fine resolution), because
// std::chrono can have a poor resolution on old MinGW compilers.
#pragma once

#ifdef _WIN32
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>

    class Timer {
    private:
        LARGE_INTEGER freq;
        LARGE_INTEGER startTime;
    public:
        Timer() { QueryPerformanceFrequency(&freq); startTime.QuadPart = 0; }
        void begin() { QueryPerformanceCounter(&startTime); }
        // milliseconds passed since begin()
        double ms() const {
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            return (double)(now.QuadPart - startTime.QuadPart) * 1000.0 / (double)freq.QuadPart;
        }
    };
#else
    #include <chrono>

    class Timer {
    private:
        std::chrono::steady_clock::time_point startTime;
    public:
        Timer() : startTime(std::chrono::steady_clock::now()) {}
        void begin() { startTime = std::chrono::steady_clock::now(); }
        double ms() const {
            std::chrono::duration<double, std::milli> d = std::chrono::steady_clock::now() - startTime;
            return d.count();
        }
    };
#endif
