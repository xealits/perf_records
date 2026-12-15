// SPDX-FileCopyrightText: 2026 Oleksii Toldaiev
// SPDX-License-Identifier: MIT

#pragma once

#if defined(__linux) || defined(__linux__)
#include <linux/perf_event.h>

#include <map>
#include <stdexcept>
#include <string>

#include "perf_records/fixed_string.hpp"
#include "perf_records/linux_sys_perf_events.hpp"
#include "perf_records/namespace_name.hpp"

namespace PERF_RECORDS_NAMESPACE_NAME {

using PerfEventAttr_config_t = decltype(perf_event_attr{}.config);
using PerfEventAttr_type_t = decltype(perf_event_attr{}.type);
using CounterName_t = std::string;

struct PerfEventDesc {
  PerfEventAttr_type_t type{};
  PerfEventAttr_config_t config{};
  PerfEventAttr_config_t config1{};
  PerfEventAttr_config_t config2{};
};

using EventTypeName = impl::FixedString<32>;

template <EventTypeName event_type = "core">
PerfEventDesc RawEventConfig(PerfEventAttr_config_t event,
                             PerfEventAttr_config_t umask = 0,
                             PerfEventAttr_config_t msr_value = 0) {
  static_assert(event_type == "core" || event_type == "offcore",
                "only core and offcore event types are supported yet");

  const fs::path event_source_devices_path = "/sys/bus/event_source/devices/";
  const fs::path event_type_pmu_dir = "/sys/bus/event_source/devices/cpu";
  static const auto event_type_pmu_formats =
      read_pmu_formats(event_type_pmu_dir / "format");

  static const auto perf_type =
      [](const fs::path& dev_dir) -> PerfEventAttr_type_t {
    const auto type_parse = parse_pmu_device_type(dev_dir);
    if (!type_parse) {
      std::string err_msg = "could not parse type of ";
      err_msg += dev_dir;
      throw std::runtime_error(err_msg);
    }
    const auto pmu_type = type_parse.value();
    return pmu_type;
  }(event_type_pmu_dir);

  if (!event_type_pmu_formats.has_value()) {
    std::string err_msg =
        "failed to read event type PMU formats for event_type ";
    err_msg += event_type;
    err_msg += " RawEventConfig ";
    err_msg += event;
    throw std::runtime_error(err_msg);
  }

  const auto& pmu_formats = event_type_pmu_formats.value();

  const auto find_term_format =
      [&pmu_formats, &event_type_pmu_dir](const std::string& term_name) {
        auto fmt_it = pmu_formats.find(term_name);
        if (fmt_it == pmu_formats.end()) {
          std::string err_msg = "Could not find '";
          err_msg += term_name + "' format in ";
          err_msg += event_type_pmu_dir / "format";
          throw std::runtime_error(err_msg);
        }
        return fmt_it->second;
      };

  static const TermFormat fmt_event = find_term_format("event");
  static const TermFormat fmt_umask = find_term_format("umask");

  const auto value_doesnt_fit = [](unsigned value,
                                   const TermFormat& tfmt) -> bool {
    return value >= (1ull << tfmt.total_bits);
  };

  // TODO: RawEventConfig should include the event name
  if (value_doesnt_fit(event, fmt_event))
    throw std::runtime_error("event value does not fit format");
  if (value_doesnt_fit(umask, fmt_umask))
    throw std::runtime_error("umask value does not fit format");

  const auto configs_event = shuffle_event_term_value(event, fmt_event);
  const auto configs_umask = shuffle_event_term_value(umask, fmt_umask);

  PerfEventAttr_config_t config = configs_event.config | configs_umask.config;
  // PerfEventAttr_config_t config_other_old = (event << 8) | umask;
  // PerfEventAttr_config_t config_old = (umask << 8) | event;
  // if (config != config_old) throw std::runtime_error("check fail");
  return {.type = perf_type, .config = config, .config1 = msr_value};
}

using PerfEventMap_t = const std::map<CounterName_t, PerfEventDesc>;

static PerfEventMap_t perf_events_basic = {
    {"PERF_COUNT_HW_CPU_CYCLES",
     {.type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_CPU_CYCLES}},
    {"PERF_COUNT_HW_INSTRUCTIONS",
     {.type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_INSTRUCTIONS}},
    {"PERF_COUNT_HW_CACHE_REFERENCES",
     {.type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_CACHE_REFERENCES}},
    {"PERF_COUNT_HW_CACHE_MISSES",
     {.type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_CACHE_MISSES}},
    {"PERF_COUNT_HW_BRANCH_INSTRUCTIONS",
     {.type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_BRANCH_INSTRUCTIONS}},
    {"PERF_COUNT_HW_BRANCH_MISSES",
     {.type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_BRANCH_MISSES}},
    {"PERF_COUNT_HW_BUS_CYCLES",
     {.type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_BUS_CYCLES}},
    {"PERF_COUNT_HW_STALLED_CYCLES_FRONTEND",
     {.type = PERF_TYPE_HARDWARE,
      .config = PERF_COUNT_HW_STALLED_CYCLES_FRONTEND}},
    {"PERF_COUNT_HW_STALLED_CYCLES_BACKEND",
     {.type = PERF_TYPE_HARDWARE,
      .config = PERF_COUNT_HW_STALLED_CYCLES_BACKEND}},
    {"PERF_COUNT_HW_REF_CPU_CYCLES",
     {.type = PERF_TYPE_HARDWARE, .config = PERF_COUNT_HW_REF_CPU_CYCLES}},

    {"PERF_COUNT_SW_CPU_CLOCK",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_CPU_CLOCK}},
    {"PERF_COUNT_SW_TASK_CLOCK",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_TASK_CLOCK}},
    {"PERF_COUNT_SW_PAGE_FAULTS",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_PAGE_FAULTS}},
    {"PERF_COUNT_SW_CONTEXT_SWITCHES",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_CONTEXT_SWITCHES}},
    {"PERF_COUNT_SW_CPU_MIGRATIONS",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_CPU_MIGRATIONS}},
    {"PERF_COUNT_SW_PAGE_FAULTS_MIN",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_PAGE_FAULTS_MIN}},
    {"PERF_COUNT_SW_PAGE_FAULTS_MAJ",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_PAGE_FAULTS_MAJ}},
    {"PERF_COUNT_SW_ALIGNMENT_FAULTS",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_ALIGNMENT_FAULTS}},
    {"PERF_COUNT_SW_EMULATION_FAULTS",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_EMULATION_FAULTS}},
    {"PERF_COUNT_SW_DUMMY",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_DUMMY}},
    {"PERF_COUNT_SW_BPF_OUTPUT",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_BPF_OUTPUT}},
    {"PERF_COUNT_SW_CGROUP_SWITCHES",
     {.type = PERF_TYPE_SOFTWARE, .config = PERF_COUNT_SW_CGROUP_SWITCHES}},
};
};  // namespace PERF_RECORDS_NAMESPACE_NAME
#endif
