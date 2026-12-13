#include "Profiler.h"
#include <chrono>
#include <fstream>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {
    using Clock = std::chrono::steady_clock;
    using Edge = std::pair<std::string, std::string>;
    struct Frame {
        std::string name, path;
        Clock::time_point start;
        long long childNs = 0;
        bool hasChild = false;
    };
    struct Totals {
        int calls = 0;
        long long inclusive = 0, exclusive = 0;
    };
    struct Event {
        const char* action;
        std::string caller, function;
        long long time;
    };
    std::vector<Frame> stack;
    std::vector<Event> events;
    std::map<std::string, int> paths;
    std::map<Edge, int> edges;
    std::map<std::string, Totals> totals;
    Clock::time_point origin;

    long long ns(Clock::duration elapsed) {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
    }
}

void enterFunction(const char* name) {
    const auto now = Clock::now();
    std::string caller = "-", path = name;
    if (stack.empty()) {
        origin = now;
    } else {
        Frame& parent = stack.back();
        parent.hasChild = true;
        caller = parent.name;
        path = parent.path + " calls " + name;
        ++edges[{caller, name}];
    }
    events.push_back({"start", caller, name, ns(now - origin)});
    stack.push_back({name, path, now});
}

void exitFunction() {
    const auto now = Clock::now();
    const Frame current = stack.back();
    stack.pop_back();
    const long long elapsed = ns(now - current.start);
    if (!stack.empty()) stack.back().childNs += elapsed;

    // Only completed root-to-leaf paths belong in the workbook's path table.
    if (!current.hasChild) ++paths[current.path];
    Totals& t = totals[current.name];
    ++t.calls;
    t.inclusive += elapsed;
    t.exclusive += elapsed - current.childNs;
    events.push_back({"end", stack.empty() ? "-" : stack.back().name,
                      current.name, ns(now - origin)});
}

void saveProfile() {
    // Defer file I/O until all measured functions have finished.
    std::ofstream out;
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.open("path_profiles.txt");
    out << "Path\tFrequency\n";
    for (const auto& p : paths) out << p.first << '\t' << p.second << '\n';
    out.close();

    out.open("event_log.txt");
    out << "Event\tFunction\tCaller\tTime_ns\n";
    for (const auto& e : events)
        out << e.action << '\t' << e.function << '\t' << e.caller << '\t' << e.time << '\n';
    out.close();

    out.open("call_counts.txt");
    out << "Caller\tCallee\tFrequency\n";
    for (const auto& e : edges)
        out << e.first.first << '\t' << e.first.second << '\t' << e.second << '\n';
    out.close();

    out.open("timings.txt");
    out << "Function\tCalls\tInclusive_ns\tExclusive_ns\n";
    for (const auto& row : totals) {
        const auto& t = row.second;
        out << row.first << '\t' << t.calls << '\t' << t.inclusive << '\t' << t.exclusive << '\n';
    }
    out.close();
}
