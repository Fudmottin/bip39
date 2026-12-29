// Point arithmetic tests: addition, doubling, scalar multiplication.
// Run via CTest:  ctest --test-dir build-debug -R point_tests

#include "point.hpp"
#include "test_util.hpp"

#include <exception>

using testutil::check;
using testutil::throws_invalid_argument;

namespace {

void test_point_operations() {
   using namespace sececdsa;
   const Point G{GX, GY};

   // Independently recomputed from G and p (see git history / Python check).
   const auto from_limbs = [](unsigned long long a, unsigned long long b,
                              unsigned long long c, unsigned long long d) {
      boost_bigint v{0};
      for (unsigned long long limb : {a, b, c, d}) {
         v = (v << 64) | static_cast<boost_bigint>(limb);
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
   // (No such non-infinity point exists on secp256k1 itself, but the
   // functions should be total.)
   const Point y_zero{0, 0, false};
   check(double_point(y_zero).infinity, "double_point(y==0) is infinity");
   check(add_points(y_zero, y_zero).infinity, "add_points(y==0, y==0) is infinity");

   check(throws_invalid_argument([&] { (void)scalar_mult(G, boost_bigint{-1}); }),
         "scalar_mult rejects a negative scalar");
}

} // namespace

int main() {
   try {
      test_point_operations();
   } catch (const std::exception& error) {
      std::cerr << "Unexpected exception: " << error.what() << '\n';
      return 2;
   }
   return testutil::report_and_exit();
}
