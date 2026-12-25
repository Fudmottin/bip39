#ifndef SECECDSA_ECDSA_HPP
#define SECECDSA_ECDSA_HPP

#include "field.hpp"
#include "point.hpp"

namespace sececdsa {

/** ECDSA signature (r, s) */
struct Signature {
   boost_bigint r;
   boost_bigint s;
};

/** Generate an ECDSA signature */
Signature ecdsa_sign(const boost_bigint& secret_key,   // d
                     const boost_bigint& message_hash, // z (256-bit)
                     const boost_bigint& nonce,        // k (random, 1 <= k < n)
                     bool normalize_s = true); // if true, ensure s <= n/2

/** Verify an ECDSA signature */
bool ecdsa_verify(const Signature& sig,
                  const Point& public_key,           // Q = d*G
                  const boost_bigint& message_hash); // z

/** Clear a signature */
inline void clear_signature(Signature& sig) {
   sig.r = 0;
   sig.s = 0;
}

} // namespace sececdsa

#endif // SECECDSA_ECDSA_HPP
