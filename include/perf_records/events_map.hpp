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
  PerfEventAttr_config_t perf_config{};
  PerfEventAttr_type_t perf_type{};
};

using EventTypeName = impl::FixedString<32>;

template <EventTypeName event_type = "core">
constexpr PerfEventDesc RawEventConfig(unsigned event, unsigned umask = 0) {
  static_assert(event_type == "core" || event_type == "offcore",
                "only core and offcore event types are supported yet");

  static const fs::path event_source_devices_path =
      "/sys/bus/event_source/devices/";
  static const fs::path event_type_pmu_dir =
      "/sys/bus/event_source/devices/cpu";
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

  const auto find_term_format = [&pmu_formats](const std::string& term_name) {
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
  return {config, perf_type};
}

using PerfEventMap_t = const std::map<CounterName_t, PerfEventDesc>;

static PerfEventMap_t perf_events_basic = {
    {"PERF_COUNT_HW_CPU_CYCLES",
     {.perf_config = PERF_COUNT_HW_CPU_CYCLES,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_INSTRUCTIONS",
     {.perf_config = PERF_COUNT_HW_INSTRUCTIONS,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_CACHE_REFERENCES",
     {.perf_config = PERF_COUNT_HW_CACHE_REFERENCES,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_CACHE_MISSES",
     {.perf_config = PERF_COUNT_HW_CACHE_MISSES,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_BRANCH_INSTRUCTIONS",
     {.perf_config = PERF_COUNT_HW_BRANCH_INSTRUCTIONS,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_BRANCH_MISSES",
     {.perf_config = PERF_COUNT_HW_BRANCH_MISSES,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_BUS_CYCLES",
     {.perf_config = PERF_COUNT_HW_BUS_CYCLES,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_STALLED_CYCLES_FRONTEND",
     {.perf_config = PERF_COUNT_HW_STALLED_CYCLES_FRONTEND,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_STALLED_CYCLES_BACKEND",
     {.perf_config = PERF_COUNT_HW_STALLED_CYCLES_BACKEND,
      .perf_type = PERF_TYPE_HARDWARE}},
    {"PERF_COUNT_HW_REF_CPU_CYCLES",
     {.perf_config = PERF_COUNT_HW_REF_CPU_CYCLES,
      .perf_type = PERF_TYPE_HARDWARE}},

    {"PERF_COUNT_SW_CPU_CLOCK",
     {.perf_config = PERF_COUNT_SW_CPU_CLOCK, .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_TASK_CLOCK",
     {.perf_config = PERF_COUNT_SW_TASK_CLOCK,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_PAGE_FAULTS",
     {.perf_config = PERF_COUNT_SW_PAGE_FAULTS,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_CONTEXT_SWITCHES",
     {.perf_config = PERF_COUNT_SW_CONTEXT_SWITCHES,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_CPU_MIGRATIONS",
     {.perf_config = PERF_COUNT_SW_CPU_MIGRATIONS,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_PAGE_FAULTS_MIN",
     {.perf_config = PERF_COUNT_SW_PAGE_FAULTS_MIN,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_PAGE_FAULTS_MAJ",
     {.perf_config = PERF_COUNT_SW_PAGE_FAULTS_MAJ,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_ALIGNMENT_FAULTS",
     {.perf_config = PERF_COUNT_SW_ALIGNMENT_FAULTS,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_EMULATION_FAULTS",
     {.perf_config = PERF_COUNT_SW_EMULATION_FAULTS,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_DUMMY",
     {.perf_config = PERF_COUNT_SW_DUMMY, .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_BPF_OUTPUT",
     {.perf_config = PERF_COUNT_SW_BPF_OUTPUT,
      .perf_type = PERF_TYPE_SOFTWARE}},
    {"PERF_COUNT_SW_CGROUP_SWITCHES",
     {.perf_config = PERF_COUNT_SW_CGROUP_SWITCHES,
      .perf_type = PERF_TYPE_SOFTWARE}},
};
};  // namespace PERF_RECORDS_NAMESPACE_NAME
#endif
