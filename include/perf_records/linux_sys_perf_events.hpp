// SPDX-FileCopyrightText: 2026 Oleksii Toldaiev
// SPDX-License-Identifier: MIT

#pragma once
/// \file linux_sys_perf_events.hpp
/// \brief Read Linux /sys filesystem to build the map of available perf events

#if defined(__linux) || defined(__linux__)
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "namespace_name.hpp"

namespace PERF_RECORDS_NAMESPACE_NAME {

namespace fs = std::filesystem;

// One bit range of a term, e.g. the "32-35" part of "config:0-7,32-35".
struct TermRange {
  int config_index;  // 0 -> attr.config, 1 -> attr.config1, 2 -> attr.config2
  unsigned shift;    // low bit of the range within that field
  unsigned bits;     // width of the range
};

// A term's full layout: one or more ranges, in the order the kernel packs
// the value into them (lowest range consumes the low bits of the value first).
struct TermFormat {
  std::vector<TermRange> ranges;
  unsigned total_bits = 0;  // sum of range widths; max width of the value
};

struct PmuEventConfigs {
  uint64_t config = 0;
  uint64_t config1 = 0;
  uint64_t config2 = 0;
};

struct PmuEventInfo {
  std::string name;  // event name within its PMU, e.g. "instructions"
  PmuEventConfigs cfgs;
};

// A resolved event: enough to fill perf_event_attr directly.
struct PmuEvent : PmuEventInfo {
  std::string pmu;  // e.g. "cpu"
  uint64_t type;    // value for attr.type (from <pmu>/type)
};

namespace impl {

inline std::optional<std::string> read_small_file(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  if (!in) return std::nullopt;
  std::ostringstream ss;
  ss << in.rdbuf();
  std::string s = ss.str();
  // sysfs attributes are newline-terminated; trim trailing whitespace.
  while (!s.empty() &&
         (s.back() == '\n' || s.back() == ' ' || s.back() == '\t'))
    s.pop_back();
  return s;
}

// Parse "0x3c", "60" etc. Returns nullopt on garbage or on "?" (parameterized).
inline std::optional<uint64_t> parse_value(const std::string& v) {
  if (v.empty() || v == "?" || v == "$NETIF_IP")
    return std::nullopt;  // "?" needs a user-supplied value
  try {
    return std::stoull(v, nullptr, 0);
  } catch (...) {
    return std::nullopt;
  }
}

// Split an event file body into term=value pairs.
// Lines look like: "event=0x3c" or "umask=0x00" or "cmask=0x0,inv=0x1".
inline std::vector<std::pair<std::string, std::string>> split_event_file_terms(
    const std::string& body) {
  std::vector<std::pair<std::string, std::string>> out;
  std::string tok;
  std::istringstream ss(body);
  while (std::getline(ss, tok, ',')) {
    auto eq = tok.find('=');
    if (eq == std::string::npos) continue;
    std::string term = tok.substr(0, eq);
    std::string val = tok.substr(eq + 1);
    // trim spaces around both sides
    auto trim = [](std::string& s) {
      s.erase(0, s.find_first_not_of(" \t"));
      s.erase(s.find_last_not_of(" \t") + 1);
    };
    trim(term);
    trim(val);
    out.emplace_back(std::move(term), std::move(val));
  }
  return out;
}

// using std::expected is still a pain now on an Ubuntu 2024 LTS with GCC 13 and
// Clang 18 and glibc you have to install and configure stuff like libc:
// target_compile_options(perf_records_compile_settings INTERFACE
// -stdlib=libc++) target_link_options(perf_records_compile_settings INTERFACE
// -stdlib=libc++)
// let's just handroll a std::expected for some time until the old versions of
// GCC and Clang die out
template <typename PayloadT, typename UnexpectedT = std::string>
using MyExpected = std::variant<PayloadT, UnexpectedT>;
// the problem is that it is a part of the interface:
// inline impl::MyExpected<PmuEventInfo> parse_pmu_event_file
// but I am not done refactoring here - I might eliminate it from the interface

};  // namespace impl

using PMUFormats = std::unordered_map<std::string, TermFormat>;

// Read <pmu>/format/* into a term -> bit-layout table.
inline std::optional<PMUFormats> read_pmu_formats(const fs::path& fdir) {
  std::unordered_map<std::string, TermFormat> formats;
  std::error_code ec;
  if (!fs::exists(fdir, ec)) return std::nullopt;

  for (const auto& entry : fs::directory_iterator(fdir, ec)) {
    auto body = impl::read_small_file(entry.path());
    if (!body) continue;
    // body e.g. "config:0-7", "config1:10-23", "config:0-7,32-35"
    auto colon = body->find(':');
    if (colon == std::string::npos) continue;
    std::string field =
        body->substr(0, colon);  // "config" | "config1" | "config2"
    int idx = field == "config1" ? 1 : field == "config2" ? 2 : 0;
    TermFormat fmt;
    // Parse every comma-separated range, keeping their order: the kernel
    // packs the value's low bits into the first range, the next bits into
    // the second range, and so on.
    std::string ranges = body->substr(colon + 1);
    std::string r;
    std::istringstream rss(ranges);
    while (std::getline(rss, r, ',')) {
      unsigned lo = 0, hi = 0;
      auto dash = r.find('-');
      try {
        if (dash == std::string::npos) {
          lo = hi = std::stoul(r);
        } else {
          lo = std::stoul(r.substr(0, dash));
          hi = std::stoul(r.substr(dash + 1));
        }
      } catch (...) {
        continue;
      }
      fmt.ranges.push_back(TermRange{idx, lo, hi - lo + 1});
      fmt.total_bits += hi - lo + 1;
    }
    if (!fmt.ranges.empty())
      formats[entry.path().filename().string()] = std::move(fmt);
  }

  // for real events there must be an "event" term
  if (formats.find("event") == formats.end()) return std::nullopt;

  return formats;
}

inline PmuEventConfigs shuffle_event_term_value(uint64_t value,
                                                const TermFormat& tfmt) {
  auto remaining = value;
  PmuEventConfigs cfgs{};

  // Pack the value across the term's ranges, in order: the first
  // range takes the low bits of the value, the next range takes
  // the following bits, and so on (kernel behavior).
  for (const TermRange& range : tfmt.ranges) {
    uint64_t chunk = remaining & ((1ull << range.bits) - 1);
    remaining >>= range.bits;
    uint64_t shifted = chunk << range.shift;

    switch (range.config_index) {
      case 0:
        cfgs.config |= shifted;
        break;
      case 1:
        cfgs.config1 |= shifted;
        break;
      default:
        cfgs.config2 |= shifted;
        break;
    }
  }

  return cfgs;
}

inline impl::MyExpected<PmuEventInfo> parse_pmu_event_file(
    const fs::path& ev, const PMUFormats& formats) {
  auto body = impl::read_small_file(ev);
  if (!body) return "no event file body";

  PmuEventInfo event;
  event = {ev.filename().string(), {0, 0, 0}};

  const auto event_terms = impl::split_event_file_terms(*body);
  bool has_event_term = false;

  // Alias events reference other events ("name=..."); skip anything
  // whose terms we cannot fully resolve.
  for (const auto& [term, val] : event_terms) {
    if (term == "event") has_event_term = true;

    auto value = impl::parse_value(val);
    if (!value) {
      return std::string("event ") + event.name + " is ? or unparsable";
    }

    auto fmt_it = formats.find(term);
    if (fmt_it == formats.end()) {
      return std::string("event ") + event.name + " has unknown term " + term;
    }

    const TermFormat& tfmt = fmt_it->second;
    if (*value >= (1ull << tfmt.total_bits)) {
      return std::string("event ") + event.name +
             " has value wider that all format ranges combined";
    }

    PmuEventConfigs cfgs = shuffle_event_term_value(*value, tfmt);
    event.cfgs.config |= cfgs.config;
    event.cfgs.config1 |= cfgs.config1;
    event.cfgs.config2 |= cfgs.config2;
  }

  if (!has_event_term)
    return std::string("event ") + event.name +
           " has no 'event' term - it is partial or alias";

  return event;
}

inline std::optional<uint64_t> parse_pmu_device_type(const fs::path& dev_dir) {
  auto type_str = impl::read_small_file(dev_dir / "type");
  if (!type_str) return std::nullopt;  // not a usable PMU
  uint64_t pmu_type = std::stoull(*type_str, nullptr, 0);
  return pmu_type;
}

// Build the map: event name -> ready-to-use config, for every PMU in
// /sys/bus/event_source/devices/*.
// Key format is "<pmu>/<name>" (names alone are ambiguous across PMUs).
inline std::unordered_map<std::string, PmuEvent> build_pmu_event_map(
    const fs::path& devices_dir = "/sys/bus/event_source/devices") {
  std::unordered_map<std::string, PmuEvent> result;
  std::error_code ec;

  for (const auto& dev_dir_entry : fs::directory_iterator(devices_dir, ec)) {
    const fs::path dev_dir = dev_dir_entry.path();
    const std::string pmu = dev_dir.filename().string();

    const auto type_parse = parse_pmu_device_type(dev_dir);
    if (!type_parse) continue;  // not a usable PMU
    const auto pmu_type = type_parse.value();

    const auto formats_opt = read_pmu_formats(dev_dir / "format");
    if (!formats_opt.has_value()) continue;
    const auto& formats = formats_opt.value();

    fs::path edir = dev_dir / "events";
    if (!fs::exists(edir, ec)) continue;

    for (const auto& ev : fs::directory_iterator(edir, ec)) {
      const auto parsed_event_info = parse_pmu_event_file(ev.path(), formats);
      if (const auto* event = std::get_if<PmuEventInfo>(&parsed_event_info)) {
        const PmuEvent full_info = {
            //{event->name, {event->config, event->config1, event->config2}},
            *event, pmu, pmu_type};
        result.emplace(pmu + "/" + event->name, full_info);
      }
    }
  }
  return result;
}

};  // namespace PERF_RECORDS_NAMESPACE_NAME

#endif