#include <array>

#include "field.hpp"

namespace sececdsa {

namespace {

// Build a 256-bit value from its four 64-bit limbs, most-significant first.
// Each limb fits in an unsigned long long, avoiding cpp_int's (unavailable)
// string-with-base constructor.
boost_bigint from_limbs(const std::array<unsigned long long, 4>& limbs) {
   boost_bigint value{0};
   for (unsigned long long limb : limbs) {
      value = (value << 64) | static_cast<boost_bigint>(limb);
   }
   return value;
}

} // namespace

// p = 2^256 - 2^32 - 977.  Defined arithmetically to avoid transcribing
// a 64-digit hex string.
const boost_bigint P = (boost_bigint{1} << 256) - (boost_bigint{1} << 32) - 977;

const boost_bigint N = from_limbs({
   0xFFFFFFFFFFFFFFFFULL,
   0xFFFFFFFFFFFFFFFEULL,
   0xBAAEDCE6AF48A03BULL,
   0xBFD25E8CD0364141ULL,
});

const boost_bigint GX = from_limbs({
   0x79BE667EF9DCBBACULL,
   0x55A06295CE870B07ULL,
   0x029BFCDB2DCE28D9ULL,
   0x59F2815B16F81798ULL,
});

const boost_bigint GY = from_limbs({
   0x483ADA7726A3C465ULL,
   0x5DA4FBFC0E1108A8ULL,
   0xFD17B448A6855419ULL,
   0x9C47D08FFB10D4B8ULL,
});

} // namespace sececdsa
