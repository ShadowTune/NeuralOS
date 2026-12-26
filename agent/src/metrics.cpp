#include "metrics.hpp"
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

CpuTimes readCpuTimes() {
    std::ifstream file("/proc/stat");
    std::string label;
    if (!(file >> label) || label != "cpu")
        throw std::runtime_error("cannot read /proc/stat");

    // user nice system idle iowait irq softirq steal
    CpuTimes times;
    for (int i = 0; i < 8; ++i) {
        std::uint64_t value = 0;
        if (!(file >> value))
            throw std::runtime_error("unexpected /proc/stat format");
        times.total += value;
        if (i == 3 || i == 4) times.idle += value;  // idle + iowait
    }
    return times;
}

Memory readMemory() {
    std::ifstream file("/proc/meminfo");
    Memory memory;
    std::string key;
    std::uint64_t value = 0;
    while (file >> key >> value) {
        if (key == "MemTotal:") memory.totalKb = value;
        if (key == "MemAvailable:") memory.availableKb = value;
        file.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    if (memory.totalKb == 0)
        throw std::runtime_error("cannot read /proc/meminfo");
    return memory;
}

double cpuPercent(const CpuTimes& before, const CpuTimes& after) {
    if (after.total <= before.total) return 0.0;
    const double total = static_cast<double>(after.total - before.total);
    const double idle = static_cast<double>(after.idle) - static_cast<double>(before.idle);
    const double percent = 100.0 * (total - idle) / total;
    return percent < 0.0 ? 0.0 : (percent > 100.0 ? 100.0 : percent);
}
