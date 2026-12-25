// Tests for sececdsa, run via CTest:  ctest --test-dir build-debug
//
// Dependency-free on purpose: a tiny CHECK harness that prints PASS/FAIL
// per case and exits non-zero on any failure. Register new cases here
// (or in a new executable + add_test) as features land.

#include "ecdsa.hpp"
#include "field.hpp"
#include "point.hpp"

#include <exception>
#include <iostream>

namespace {

int failures = 0;

void check(bool condition, const char* name) {
   std::cout << (condition ? "PASS" : "FAIL") << ": " << name << '\n';
   if (!condition) {
      ++failures;
   }
}

template <typename F>
bool throws_invalid_argument(F&& f) {
   try {
      f();
   } catch (const std::invalid_argument&) {
      return true;
   } catch (...) {
      return false;
   }
   return false;
}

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

void test_point_operations() {
   using namespace sececdsa;
   const Point G{GX, GY};

   // Independently recomputed from G and p (see git history / Python check).
   const auto from_limbs = [](unsigned long long a, unsigned long long b,
                              unsigned long long c, unsigned long long d) {
      sececdsa::boost_bigint v{0};
      for (unsigned long long limb : {a, b, c, d}) {
         v = (v << 64) | static_cast<sececdsa::boost_bigint>(limb);
      }
      return v;
   };
   const boost_bigint expected_2g_x = from_limbs(0xC6047F9441ED7D6DULL, 0x3045406E95C07CD8ULL,
                                                 0x5C778E4B8CEF3CA7ULL, 0xABAC09B95C709EE5ULL);
   const boost_bigint expected_2g_y = from_limbs(0x1AE168FEA63DC339ULL, 0xA3C58419466CEAEEULL,
                                                 0xF7F632653266D0E1ULL, 0x236431A950CFE52AULL);
   const Point two_g = double_point(G);
   check(two_g.x == expected_2g_x && two_g.y == expected_2g_y,
         "2*G has the expected coordinates");
   check(add_points(G, G).x == two_g.x && add_points(G, G).y == two_g.y,
         "add_points(G, G) == double_point(G)");
   check(is_on_curve(two_g), "2*G is on the curve");
   check(is_on_curve(scalar_mult(G, 10)), "10*G is on the curve");

   const Point neg_g{GX, (P - GY) % P};
   check(add_points(G, neg_g).infinity, "G + (-G) is infinity");
   check(is_on_curve(neg_g), "-G is on the curve");

   // Order-2-style inputs (y == 0): must give infinity, not throw.
   const Point y_zero{0, 0, false};
   check(double_point(y_zero).infinity, "double_point(y==0) is infinity");
   check(add_points(y_zero, y_zero).infinity, "add_points(y==0, y==0) is infinity");

   check(throws_invalid_argument([&] { (void)scalar_mult(G, boost_bigint{-1}); }),
         "scalar_mult rejects a negative scalar");
}

void test_ecdsa() {
   using namespace sececdsa;
   const Point G{GX, GY};
   const boost_bigint d{7};
   const Point Q = scalar_mult(G, d);
   const boost_bigint z{0xdeadbeef};
   const boost_bigint k{42};

   const Signature sig = ecdsa_sign(d, z, k);
   check(sig.r != 0 && sig.s != 0, "sign produces non-zero r and s");
   check(sig.s <= N / 2, "sign normalizes s to the low half");
   check(ecdsa_verify(sig, Q, z), "sign/verify round-trip succeeds");
   check(!ecdsa_verify(sig, Q, z + 1), "verification fails for a different message hash");
   check(!ecdsa_verify(Signature{sig.r + 1, sig.s}, Q, z),
         "verification fails for a tampered r");
   check(!ecdsa_verify(Signature{sig.r, N}, Q, z),
         "verification returns false (no throw) for s == N");

   // A message hash >= n is reduced mod n by both sign and verify.
   const boost_bigint big_z = N + z;
   check(ecdsa_verify(ecdsa_sign(d, big_z, k), Q, big_z),
         "sign/verify agree for a message hash >= n");

   check(throws_invalid_argument([&] { (void)ecdsa_sign(d, z, 0); }),
         "sign rejects nonce 0");
   check(throws_invalid_argument([&] { (void)ecdsa_sign(d, z, N); }),
         "sign rejects nonce >= n");
   check(throws_invalid_argument([&] { (void)ecdsa_sign(0, z, k); }),
         "sign rejects secret key 0");
}

} // namespace

int main() {
   try {
      test_field_arithmetic();
      test_scalar_arithmetic();
      test_point_operations();
      test_ecdsa();
   } catch (const std::exception& error) {
      std::cerr << "Unexpected exception: " << error.what() << '\n';
      return 2;
   }

   if (failures != 0) {
      std::cerr << failures << " test(s) failed\n";
      return 1;
   }
   std::cout << "All tests passed\n";
   return 0;
}
