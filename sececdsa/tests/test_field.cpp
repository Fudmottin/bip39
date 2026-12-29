// Field arithmetic (mod p) and scalar arithmetic (mod n) tests.
// Run via CTest:  ctest --test-dir build-debug -R field_tests

#include "field.hpp"
#include "test_util.hpp"

#include <exception>

using testutil::check;

namespace {

void test_field_arithmetic() {
   using namespace sececdsa;
   check(mul_mod(GX, inv_mod(GX, P)) == 1, "Gx * Gx^-1 mod p == 1");
   check(mul_mod(P - 1, P - 1) == 1, "(p-1)^2 mod p == 1");
   check(sub_mod(0, 1) == P - 1, "0 - 1 mod p == p - 1");
   check(inv_mod(3, boost_bigint{7}) == 5, "3^-1 mod 7 == 5");
}

void test_scalar_arithmetic() {
   using namespace sececdsa;
   check(scalar_add(N - 1, 1) == 0, "(n-1) + 1 mod n == 0");
   check(scalar_sub(0, 1) == N - 1, "0 - 1 mod n == n - 1");
   check(scalar_mul(N - 1, 2) == N - 2, "(n-1) * 2 mod n == n - 2");
   // Inputs are reduced first, so unreduced values are handled.
   check(scalar_mul(3, N + 5) == 15, "3 * (n+5) mod n == 15");
   check(scalar_add(N + 1, N + 2) == 3, "(n+1) + (n+2) mod n == 3");
}

} // namespace

int main() {
   try {
      test_field_arithmetic();
      test_scalar_arithmetic();
   } catch (const std::exception& error) {
      std::cerr << "Unexpected exception: " << error.what() << '\n';
      return 2;
   }
   return testutil::report_and_exit();
}
