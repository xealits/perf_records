
#include <catch2/catch_test_macros.hpp>

#include "perf_records/counters.hpp"

using counter_t = perf_records::CountersDataType<unsigned>;
using TestCounterUnsigned = perf_records::Counters<"main", counter_t>;
//[[maybe_unused]] TestCounterUnsigned::counter<"disabled_branch">::Disabler<void>
//    disable_branch;

[[maybe_unused]] perf_records::CountersDisabler<"disabled_branch", counter_t, TestCounterUnsigned> disable_branch;

TEST_CASE("increment", "[counters]") {
  REQUIRE(TestCounterUnsigned::get() == 0);
  TestCounterUnsigned::increment(1);
  TestCounterUnsigned::increment(1);
  TestCounterUnsigned::increment(1);
  REQUIRE(TestCounterUnsigned::get() == 3);
}

TEST_CASE("Disabler", "[counters]") {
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