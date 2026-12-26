#include "metrics.hpp"
#include "processes.hpp"
#include <chrono>
#include <cstdio>
#include <ctime>
#include <exception>
#include <string>
#include <thread>

// Makes a process name safe to put inside a JSON string.
static std::string jsonSafe(const std::string& text) {
    std::string out;
    for (const unsigned char c : text) {
        if (c == '"' || c == '\\') out += '\\';
        out += (c < 32 || c > 126) ? '?' : static_cast<char>(c);
    }
    return out;
}

int main() {
    try {
        CpuTimes previous = readCpuTimes();
        Snapshot previousProcesses = readProcesses();
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            const CpuTimes current = readCpuTimes();
            const Snapshot processes = readProcesses();
            const Memory memory = readMemory();
            std::printf("{\"timestamp\":%lld,\"cpuPercent\":%.1f,"
                        "\"memoryTotalKb\":%llu,\"memoryUsedKb\":%llu,\"processes\":[",
                        static_cast<long long>(std::time(nullptr)),
                        cpuPercent(previous, current),
                        static_cast<unsigned long long>(memory.totalKb),
                        static_cast<unsigned long long>(memory.totalKb - memory.availableKb));
            const char* separator = "";
            for (const Process& p : topProcesses(previousProcesses, processes,
                                                 current.total - previous.total, 5)) {
                std::printf("%s{\"pid\":%d,\"name\":\"%s\",\"cpuPercent\":%.1f,"
                            "\"memoryKb\":%llu}",
                            separator, p.pid, jsonSafe(p.name).c_str(), p.cpuPercent,
                            static_cast<unsigned long long>(p.memoryKb));
                separator = ",";
            }
            std::printf("]}\n");
            std::fflush(stdout);
            previous = current;
            previousProcesses = processes;
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "agent error: %s\n", error.what());
        return 1;
    }
}
