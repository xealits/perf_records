// SPDX-FileCopyrightText: 2026 Oleksii Toldaiev
// SPDX-License-Identifier: MIT

#include <iostream>

#include "perf_records/linux_sys_perf_events.hpp"

int main() {
    const auto events_map = perf_records::build_pmu_event_map();
    std::cout << "available events in /sys/ filesystem:\n";
    for (const auto& [name, pmu_event] : events_map) {
        std::cout << name << "\n";
    }
    return 0;
}
