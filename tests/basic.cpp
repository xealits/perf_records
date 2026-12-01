#include <catch2/catch_test_macros.hpp>

//#include "lib.hpp"

unsigned int Factorial(unsigned int number) {
  return number <= 1 ? number : Factorial(number - 1) * number;
}

TEST_CASE("Factorials are computed", "[factorial]") {
  REQUIRE(Factorial(1) == 1);
  REQUIRE(Factorial(2) == 2);
  REQUIRE(Factorial(3) == 6);
}

TEST_CASE("Big factorial is computed", "[factorial]") {
  REQUIRE(Factorial(10) == 3628800);
  REQUIRE(Factorial(11) == 39916800);
}

//TEST_CASE("My lib foo()", "[lib]") { REQUIRE(foo() == 5); }