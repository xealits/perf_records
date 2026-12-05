// SPDX-FileCopyrightText: 2026 Oleksii Toldaiev
// SPDX-License-Identifier: MIT

#pragma once

#if defined(__linux) || defined(__linux__)
#include <linux/perf_event.h>

#include <map>
#include <string>

#include "namespace_name.hpp"

namespace PERF_RECORDS_NAMESPACE_NAME {

using PerfEventAttr_config_t = decltype(perf_event_attr{}.config);
using PerfEventAttr_type_t = decltype(perf_event_attr{}.type);
using CounterName_t = std::string;

struct PerfEventDesc {
  PerfEventAttr_config_t perf_config{};
  PerfEventAttr_type_t perf_type{};
};

// TODO: find this in Linux API
// $ cat /sys/bus/event_source/devices/cpu/format/event
// config:0-7
constexpr PerfEventAttr_config_t RawEventConfig(unsigned event,
                                                unsigned umask = 0) {
  // PerfEventAttr_config_t config = (event << 8) | umask; // TODO: check this
  // one - does it ever happen?
  PerfEventAttr_config_t config = (umask << 8) | event;
  return config;
}

using PerfEventMap_t = const std::map<CounterName_t, PerfEventDesc>;

static PerfEventMap_t perf_events_basic = {
    {"PERF_COUNT_HW_INSTRUCTIONS",
     {.perf_config = PERF_COUNT_HW_INSTRUCTIONS,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_CPU_CYCLES",
     {.perf_config = PERF_COUNT_HW_CPU_CYCLES,
      .perf_type = PERF_TYPE_HARDWARE}},

};
};  // namespace PERF_RECORDS_NAMESPACE_NAME
#endif
