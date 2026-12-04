// SPDX-FileCopyrightText: 2026 Oleksii Toldaiev
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <optional>

#include "perf_records/counters.hpp"

using counter_t = perf_records::CountersDataType<unsigned>;
using TestCounterUnsigned = perf_records::Counters<"main", counter_t>;
[[maybe_unused]] perf_records::CountersDisabler<
    "disabled_branch", counter_t, TestCounterUnsigned> disable_branch;

using counter_opt_t = perf_records::CountersDataType<std::optional<unsigned>>;
using TestCounterUnsignedOpt = perf_records::Counters<"main", counter_opt_t>;

static unsigned a_count = 0;
using counter_w_current_getter_t =
    perf_records::CountersDataType<unsigned, {.current_count_getter = []() {
                                     return a_count++;
                                   }}>;
using TestCounterUnsignedCurrent =
    perf_records::Counters<"main", counter_w_current_getter_t>;

using counter_w_input_processing =
    perf_records::CountersDataType<unsigned, {.input_proc = [](int increment) {
                                     return increment >= 0 ? increment
                                                           : -increment;
                                   }}>;
using TestCounterUnsignedProcessed =
    perf_records::Counters<"main", counter_w_input_processing>;

TEST_CASE("increment", "[unit][counters]") {
  REQUIRE(TestCounterUnsigned::get() == 0);
  TestCounterUnsigned::increment(1);
  TestCounterUnsigned::increment(1);
  TestCounterUnsigned::increment(1);
  REQUIRE(TestCounterUnsigned::get() == 3);

  REQUIRE(TestCounterUnsignedOpt::get().has_value() == false);
  TestCounterUnsignedOpt::increment(53);
  REQUIRE(TestCounterUnsignedOpt::get().has_value() == true);
  REQUIRE(TestCounterUnsignedOpt::get().value() == 53);

  REQUIRE(TestCounterUnsignedProcessed::get() == 0);
  TestCounterUnsignedProcessed::increment(-1);
  TestCounterUnsignedProcessed::increment(-2);
  TestCounterUnsignedProcessed::increment(-3);
  REQUIRE(TestCounterUnsignedProcessed::get() == 6);
}

TEST_CASE("Current count", "[unit][counters]") {
  REQUIRE(TestCounterUnsignedCurrent::get() == 0);
  REQUIRE(TestCounterUnsignedCurrent::get_current() == 0);
  REQUIRE(TestCounterUnsignedCurrent::get_current() == 1);
  REQUIRE(TestCounterUnsignedCurrent::get_current() == 2);
  REQUIRE(TestCounterUnsignedCurrent::get() == 0);

  {
    auto timepoint_count = a_count;
    a_count += 5;
    TestCounterUnsignedCurrent::increment_current_diff(timepoint_count);
    REQUIRE(TestCounterUnsignedCurrent::get() == 5);
  }

  {
    // a scope
    [[maybe_unused]] TestCounterUnsignedCurrent::counter<
        "ScopeCounter">::ScopeCounter _scope{a_count};
    a_count += 5;
  }
  REQUIRE(TestCounterUnsignedCurrent::counter<"ScopeCounter">::get() == 5);

  {
    // a tricky scope
    // it calls the current counter
    // which in this case increments the underlying counter by extra one
    [[maybe_unused]] TestCounterUnsignedCurrent::counter<
        "AutoScopeCounter">::ScopeCounter _scope{};
    a_count += 3;
  }
  REQUIRE(TestCounterUnsignedCurrent::counter<"AutoScopeCounter">::get() ==
          3 + 1);

  auto runtime_procedure = [](bool runtime_condition) {
    const auto cur_count =
        TestCounterUnsignedCurrent::counter<"ConditionalScopeCounter">::get();
    const unsigned count_increment = 33;

    {
      [[maybe_unused]] TestCounterUnsignedCurrent::counter<
          "ConditionalScopeCounter">::ScopeCounterConditional<> _scope{
          runtime_condition, a_count};
      a_count += count_increment;
    }

    if (runtime_condition) {
      REQUIRE(TestCounterUnsignedCurrent::counter<
                  "ConditionalScopeCounter">::get() == cur_count + count_increment);
    }

    else {
      REQUIRE(TestCounterUnsignedCurrent::counter<
                  "ConditionalScopeCounter">::get() == cur_count);
    }
  };

  runtime_procedure(true);
  runtime_procedure(false);
}

TEST_CASE("Disabler", "[unit][counters]") {
  TestCounterUnsigned::counter<"branch">::increment(1);
  TestCounterUnsigned::counter<"branch">::counter<"nest">::increment(2);
  TestCounterUnsigned::counter<"branch">::counter<"nest">::counter<
      "nest">::increment(3);

  TestCounterUnsigned::counter<"disabled_branch">::increment(1);
  TestCounterUnsigned::counter<"disabled_branch">::counter<"nest">::increment(
      2);
  TestCounterUnsigned::counter<"disabled_branch">::counter<"nest">::counter<
      "nest">::increment(3);

  REQUIRE(TestCounterUnsigned::get() == 0);

  REQUIRE(TestCounterUnsigned::counter<"branch">::get() == 1);
  REQUIRE(TestCounterUnsigned::counter<"branch">::counter<"nest">::get() == 2);
  REQUIRE(TestCounterUnsigned::counter<"branch">::counter<"nest">::counter<
              "nest">::get() == 3);

  REQUIRE(TestCounterUnsigned::counter<"disabled_branch">::get() == 0);
  REQUIRE(
      TestCounterUnsigned::counter<"disabled_branch">::counter<"nest">::get() ==
      0);
  REQUIRE(TestCounterUnsigned::counter<"disabled_branch">::counter<
              "nest">::counter<"nest">::get() == 0);
}
