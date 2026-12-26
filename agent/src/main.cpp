#include "metrics.hpp"
#include <chrono>
#include <cstdio>
#include <ctime>
#include <exception>
#include <thread>

int main() {
    try {
        CpuTimes previous = readCpuTimes();
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            const CpuTimes current = readCpuTimes();
            const Memory memory = readMemory();
            std::printf("{\"timestamp\":%lld,\"cpuPercent\":%.1f,"
                        "\"memoryTotalKb\":%llu,\"memoryUsedKb\":%llu}\n",
                        static_cast<long long>(std::time(nullptr)),
                        cpuPercent(previous, current),
                        static_cast<unsigned long long>(memory.totalKb),
                        static_cast<unsigned long long>(memory.totalKb - memory.availableKb));
            std::fflush(stdout);
            previous = current;
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "agent error: %s\n", error.what());
        return 1;
    }
}
