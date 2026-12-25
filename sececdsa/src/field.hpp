#ifndef SECECDSA_FIELD_HPP
#define SECECDSA_FIELD_HPP

#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/integer.hpp> // boost::multiprecision::powm

#include <stdexcept>

namespace sececdsa {

using boost_bigint = boost::multiprecision::cpp_int;

/** Field modulus p = 2^256 - 0x1000003D1 */
extern const boost_bigint P;

/** Group order n (prime) */
extern const boost_bigint N;

/** Generator point G coordinates */
extern const boost_bigint GX;
extern const boost_bigint GY;

/** Clear a bigint to prevent data leaks */
inline void clear_bigint(boost_bigint& x) { x = boost_bigint{0}; }

/** Modular inverse using Fermat's Little Theorem (requires prime modulus) */
inline boost_bigint inv_mod(const boost_bigint& a, const boost_bigint& mod) {
   if (a % mod == 0) {
      throw std::runtime_error{"Cannot invert zero modulo field/order"};
   }
   // Fermat's little theorem: mod is prime (p or n), so a^(mod-2) == a^-1 (mod
   // mod).
   return boost::multiprecision::powm(a % mod, mod - 2, mod);
}

/** Add two field elements modulo p */
inline boost_bigint add_mod(const boost_bigint& a, const boost_bigint& b) {
   return (a + b) % P;
}

/** Subtract two field elements modulo p */
inline boost_bigint sub_mod(const boost_bigint& a, const boost_bigint& b) {
   boost_bigint result = a - b;
   if (result < 0) {
      result += P;
   }
   return result;
}

/** Multiply two field elements modulo p */
inline boost_bigint mul_mod(const boost_bigint& a, const boost_bigint& b) {
   return (a * b) % P;
}

/** Check if a field element is zero */
inline bool is_zero(const boost_bigint& a) { return a == 0; }

} // namespace sececdsa

#endif // SECECDSA_FIELD_HPP
