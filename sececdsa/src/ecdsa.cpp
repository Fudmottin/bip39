#include "ecdsa.hpp"

namespace sececdsa {

Signature ecdsa_sign(const boost_bigint& secret_key,
                     const boost_bigint& message_hash,
                     const boost_bigint& nonce, bool normalize_s) {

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
   boost_bigint nonce_inv = inv_mod(nonce, N);
   boost_bigint z_plus_rd = add_mod(message_hash, mul_mod(r, secret_key));
   boost_bigint s = mul_mod(nonce_inv, z_plus_rd);
   s %= N;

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

   // 1. w = s^-1 mod n
   boost_bigint w = inv_mod(sig.s, N);

   // 2. u1 = z * w mod n, u2 = r * w mod n
   boost_bigint u1 = mul_mod(message_hash, w) % N;
   boost_bigint u2 = mul_mod(sig.r, w) % N;

   // 3. R = u1 * Q + u2 * G
   Point Q_times_u1 = scalar_mult(public_key, u1);
   Point G_times_u2 = scalar_mult(Point{GX, GY}, u2);

   Point R = add_points(Q_times_u1, G_times_u2);

   if (R.infinity) {
      return false;
   }

   // 4. Check if x(R) mod n == r
   boost_bigint x_mod_n = R.x % N;
   return x_mod_n == sig.r;
}

} // namespace sececdsa
