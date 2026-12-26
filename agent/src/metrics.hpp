#pragma once
#include <cstdint>

struct CpuTimes {
    std::uint64_t idle = 0;
    std::uint64_t total = 0;
};

struct Memory {
    std::uint64_t totalKb = 0;
    std::uint64_t availableKb = 0;
};

CpuTimes readCpuTimes();
Memory readMemory();
double cpuPercent(const CpuTimes& before, const CpuTimes& after);
