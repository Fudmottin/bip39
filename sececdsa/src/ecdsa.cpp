#include "ecdsa.hpp"

namespace sececdsa {

Signature ecdsa_sign(const boost_bigint& secret_key,
                     const boost_bigint& message_hash,
                     const boost_bigint& nonce, bool normalize_s) {

   // Preconditions from the header contract: 1 <= d < n and 1 <= k < n.
   // Reject explicitly instead of letting inv_mod throw a misleading
   // "cannot invert zero" (or, for k >= n, silently signing with a
   // nonce outside its valid range).
   if (secret_key < 1 || secret_key >= N) {
      throw std::invalid_argument{"Secret key must satisfy 1 <= d < n"};
   }
   if (nonce < 1 || nonce >= N) {
      throw std::invalid_argument{"Nonce must satisfy 1 <= k < n"};
   }

   Signature sig{};

   // 1. Compute R = nonce * G
   Point R = scalar_mult(Point{GX, GY}, nonce);

   if (R.infinity) {
      throw std::runtime_error{"Nonce produced point at infinity"};
   }

   // 2. r = R.x mod n
   boost_bigint r = R.x % N;
   if (r == 0) {
      throw std::runtime_error{"r is zero, retry with different nonce"};
   }

   // 3. s = nonce^-1 * (z + r * d) mod n
   // All scalar arithmetic is mod n (scalar_*), never the mod-p field
   // operations: reducing mod p first and only then mod n is not
   // equivalent to reducing mod n directly.
   boost_bigint nonce_inv = inv_mod(nonce, N);
   boost_bigint z_plus_rd = scalar_add(message_hash, scalar_mul(r, secret_key));
   boost_bigint s = scalar_mul(nonce_inv, z_plus_rd);

   if (s == 0) {
      throw std::runtime_error{"s is zero, retry with different nonce"};
   }

   if (normalize_s && s > N / 2) {
      s = N - s;
   }

   sig.r = r;
   sig.s = s;
   return sig;
}

bool ecdsa_verify(const Signature& sig, const Point& public_key,
                  const boost_bigint& message_hash) {

   // Range-check before inverting: inv_mod throws on a zero residue,
   // and verification must return false (not throw) for out-of-range
   // inputs such as s == N, which is 0 mod N.
   if (sig.r == 0 || sig.r >= N || sig.s == 0 || sig.s >= N) {
      return false;
   }
   if (public_key.infinity || !is_on_curve(public_key)) {
      return false;
   }

   // 1. w = s^-1 mod n
   boost_bigint w = inv_mod(sig.s, N);

   // 2. u1 = z * w mod n, u2 = r * w mod n (scalar arithmetic, mod n)
   boost_bigint u1 = scalar_mul(message_hash, w);
   boost_bigint u2 = scalar_mul(sig.r, w);

   // 3. R = u1 * G + u2 * Q
   // (u1 multiplies the generator, u2 the public key: then
   // R = w(z + r*d) * G = k * G, since s = k^-1 (z + r*d) mod n.)
   Point G_times_u1 = scalar_mult(Point{GX, GY}, u1);
   Point Q_times_u2 = scalar_mult(public_key, u2);

   Point R = add_points(G_times_u1, Q_times_u2);

   if (R.infinity) {
      return false;
   }

   // 4. Check if x(R) mod n == r
   boost_bigint x_mod_n = R.x % N;
   return x_mod_n == sig.r;
}

} // namespace sececdsa
