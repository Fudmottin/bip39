// Jacobian coordinate tests: differential checks against the affine
// implementation, which remains the reference.
// Run via CTest:  ctest --test-dir build-debug -R jacobian_tests

#include "jacobian.hpp"
#include "point.hpp"
#include "test_util.hpp"

#include <exception>

using testutil::check;
using testutil::throws_invalid_argument;

namespace {

bool same_affine(const sececdsa::Point& a, const sececdsa::Point& b) {
   return a.infinity == b.infinity && a.x == b.x && a.y == b.y;
}

void test_jacobian() {
   using namespace sececdsa;
   const Point G{GX, GY};

   check(same_affine(jacobian_to_affine(JacobianPoint{G}), G),
         "jacobian_to_affine(G) == G");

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
   const Point jac_2g = jacobian_to_affine(jacobian_double(JacobianPoint{G}));
   check(jac_2g.x == expected_2g_x && jac_2g.y == expected_2g_y,
         "jacobian_double(G) has the expected coordinates");
   const Point jac_add_gg = jacobian_to_affine(jacobian_add(JacobianPoint{G}, JacobianPoint{G}));
   check(same_affine(jac_add_gg, jac_2g), "jacobian_add(G, G) == jacobian_double(G)");

   const Point neg_g{GX, (P - GY) % P};
   check(jacobian_add(JacobianPoint{G}, JacobianPoint{neg_g}).infinity,
         "jacobian_add(G, -G) is infinity");
   check(jacobian_to_affine(jacobian_add(JacobianPoint{G}, JacobianPoint{})).x == GX,
         "jacobian_add(G, infinity) == G");

   // Order-2-style inputs (Y == 0): must give infinity, not throw.
   const JacobianPoint y_zero{boost_bigint{0}, boost_bigint{0}, boost_bigint{1}};
   check(jacobian_double(y_zero).infinity, "jacobian_double(Y==0) is infinity");

   // Differential checks: Jacobian vs. affine scalar multiplication.
   const boost_bigint big_k = (boost_bigint{1} << 255) + 12345;
   const boost_bigint scalars[] = {boost_bigint{0}, boost_bigint{1}, boost_bigint{2},
                                   boost_bigint{3},   boost_bigint{10}, boost_bigint{42},
                                   boost_bigint{1000}, big_k,          boost_bigint{N - 1},
                                   boost_bigint{N}};
   for (const boost_bigint& k : scalars) {
      check(same_affine(jacobian_scalar_mult(G, k), scalar_mult(G, k)),
            "jacobian_scalar_mult == scalar_mult");
   }
   // n * G is the point at infinity; (n-1) * G is -G.
   check(jacobian_scalar_mult(G, N).infinity, "n*G is infinity (Jacobian)");
   check(same_affine(jacobian_scalar_mult(G, N - 1), neg_g), "(n-1)*G == -G (Jacobian)");

   check(throws_invalid_argument([&] { (void)jacobian_scalar_mult(G, boost_bigint{-1}); }),
         "jacobian_scalar_mult rejects a negative scalar");
}

} // namespace

int main() {
   try {
      test_jacobian();
   } catch (const std::exception& error) {
      std::cerr << "Unexpected exception: " << error.what() << '\n';
      return 2;
   }
   return testutil::report_and_exit();
}
