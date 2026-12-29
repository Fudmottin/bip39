// ECDSA sign/verify tests (fixed nonce, no hashing or key generation).
// Run via CTest:  ctest --test-dir build-debug -R ecdsa_tests

#include "ecdsa.hpp"
#include "point.hpp"
#include "test_util.hpp"

#include <exception>

using testutil::check;
using testutil::throws_invalid_argument;

namespace {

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
   check(!ecdsa_verify(sig, Point{}, z), "verification rejects the point at infinity as Q");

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
      test_ecdsa();
   } catch (const std::exception& error) {
      std::cerr << "Unexpected exception: " << error.what() << '\n';
      return 2;
   }
   return testutil::report_and_exit();
}
