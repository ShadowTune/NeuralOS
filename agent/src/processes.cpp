#include "processes.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <unistd.h>

namespace {

// Returns false if the process has exited or its data cannot be parsed.
bool readProcess(int pid, Process& process) {
    std::ifstream file("/proc/" + std::to_string(pid) + "/stat");
    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string text = buffer.str();

    // The name is in parentheses and may itself contain spaces or ')'.
    const auto open = text.find('(');
    const auto close = text.rfind(')');
    if (open == std::string::npos || close == std::string::npos || close < open)
        return false;

    process.pid = pid;
    process.name = text.substr(open + 1, close - open - 1);

    std::istringstream rest(text.substr(close + 1));
    std::string field;
    std::uint64_t user = 0, system = 0, pages = 0;
    // Field numbers follow "man proc"; the first one after the name is 3.
    for (int number = 3; number <= 24 && rest >> field; ++number) {
        if (number == 14) user = std::stoull(field);
        if (number == 15) system = std::stoull(field);
        if (number == 22) process.startTime = std::stoull(field);
        if (number == 24) pages = std::stoull(field);
    }
    if (!rest) return false;

    process.cpuTicks = user + system;
    process.memoryKb = pages * (sysconf(_SC_PAGESIZE) / 1024);
    return true;
}

}  // namespace

Snapshot readProcesses() {
    Snapshot snapshot;
    for (const auto& entry : std::filesystem::directory_iterator("/proc")) {
        const std::string name = entry.path().filename().string();
        if (!std::all_of(name.begin(), name.end(),
                         [](unsigned char c) { return std::isdigit(c); }))
            continue;
        Process process;
        if (readProcess(std::stoi(name), process))
            snapshot[process.pid] = process;
    }
    return snapshot;
}

std::vector<Process> topProcesses(const Snapshot& before, const Snapshot& after,
                                  std::uint64_t totalTicks, std::size_t count) {
    std::vector<Process> all;
    for (const auto& [pid, current] : after) {
        Process process = current;
        const auto old = before.find(pid);
        if (totalTicks > 0 && old != before.end() &&
            old->second.startTime == current.startTime &&
            current.cpuTicks >= old->second.cpuTicks) {
            process.cpuPercent =
                100.0 * (current.cpuTicks - old->second.cpuTicks) / totalTicks;
        }
        all.push_back(process);
    }

    std::vector<Process> result;
    std::set<int> chosen;
    // Idle processes (0 for the chosen measure) are not worth reporting.
    const auto take = [&](auto isHigher, auto isUsing) {
        std::sort(all.begin(), all.end(), isHigher);
        for (std::size_t i = 0; i < all.size() && i < count; ++i)
            if (isUsing(all[i]) && chosen.insert(all[i].pid).second) result.push_back(all[i]);
    };
    take([](const Process& a, const Process& b) { return a.cpuPercent > b.cpuPercent; },
         [](const Process& p) { return p.cpuPercent > 0; });
    take([](const Process& a, const Process& b) { return a.memoryKb > b.memoryKb; },
         [](const Process& p) { return p.memoryKb > 0; });
    return result;
}
