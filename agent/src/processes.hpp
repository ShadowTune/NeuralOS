#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct Process {
    int pid = 0;
    std::string name;
    std::uint64_t cpuTicks = 0;   // CPU time used since the process started
    std::uint64_t startTime = 0;  // tells apart processes that reuse a PID
    std::uint64_t memoryKb = 0;   // memory currently in RAM
    double cpuPercent = 0.0;      // share of the whole machine
};

using Snapshot = std::map<int, Process>;

Snapshot readProcesses();
std::vector<Process> topProcesses(const Snapshot& before, const Snapshot& after,
                                  std::uint64_t totalTicks, std::size_t count);
