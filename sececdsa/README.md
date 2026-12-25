# sececdsa

An educational, from-scratch implementation of ECDSA on the **secp256k1**
elliptic curve, written in C++23 to build understanding of how Bitcoin's
signature scheme works.

> **This is a learning project, not a production library.**
> It is **not** a substitute for
> [libsecp256k1](https://github.com/bitcoin-core/secp256k1), the reference
> implementation used by Bitcoin Core. This code is not constant-time,
> has no side-channel protections (no blinding, no constant-time modular
> inverses, no constant-memory-access point tables), has not been audited,
> and must not be used to sign real transactions or guard real keys.
> Use libsecp256k1 (or Bitcoin Core) for anything that matters.

## Why this exists

The production implementation in libsecp256k1 is deliberately optimized:
5×52-bit and 10×26-bit field limbs, safegcd-based inverses, Jacobian
coordinates, precomputed comb tables, wNAF/Shamir's-trick multiplications,
and constant-time conditional moves. That is excellent engineering, but
opaque if you are trying to learn the mathematics.

This project takes the opposite trade: plain, readable arithmetic on top of
Boost.Multiprecision's `cpp_int`, affine coordinates only, and a simple
double-and-add scalar multiplication. Every step is written out so it can be
checked against the formulas in the standards below.

## Current state

Implemented and exercised by the demo in `src/main.cpp`:

- Field arithmetic modulo `p` (`add_mod`, `sub_mod`, `mul_mod`) and modular
  inversion via Fermat's little theorem (`powm`).
- Curve parameters `p`, `n`, and generator `G` (defined in `src/field.cpp`).
- Affine point addition, doubling, and double-and-add scalar multiplication
  (`2·G` and `10·G` are printed and checked to lie on the curve).
- ECDSA signing and verification functions (`ecdsa_sign`, `ecdsa_verify`).

Not yet done — see the companion tutorial for the roadmap:

- Key generation and public-key derivation from a secret key.
- Hashing a message (SHA-256) before signing.
- Deterministic nonce generation per [RFC 6979](#standards).
- DER encoding of signatures and Bitcoin's strict-DER / low-`s` rules.
- Jacobian coordinates and any performance or side-channel hardening.
- Tests against known test vectors or against libsecp256k1.

## Building

Requires CMake 4.5 or later, a C++23 compiler, Boost
(`program_options`, `multiprecision`), and OpenSSL (Crypto).

```sh
./build.sh debug    # or: ./build.sh release
./build-debug/sececdsa --help
```

## Layout

| File | Contents |
|---|---|
| `src/field.hpp` / `src/field.cpp` | Field arithmetic mod `p`, curve constants |
| `src/point.hpp` / `src/point.cpp` | Affine point addition, doubling, scalar multiplication |
| `src/ecdsa.hpp` / `src/ecdsa.cpp` | ECDSA signing and verification (nonce and message hash supplied by caller) |
| `src/main.cpp` | Demo program: field arithmetic, `2·G`, `10·G` |

Randomness, when it is needed, comes from OpenSSL's `RAND_priv_bytes`
(see `generate_system_entropy` in `src/main.cpp`).

## Standards

All links below were checked and resolve. PDFs are marked as such.

### The curve and the signature scheme

- [SEC 2: Recommended Elliptic Curve Domain Parameters](https://www.secg.org/sec2-v2.pdf)
  (PDF) — the secp256k1 domain parameters: `p`, `a`, `b`, `G`, `n`.
- [SEC 1: Elliptic Curve Cryptography](https://www.secg.org/sec1-v2.pdf)
  (PDF) — ECDSA generation and verification, and point encodings
  (compressed / uncompressed).
- [FIPS 186-5: Digital Signature Standard (DSS)](https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.186-5.pdf)
  (PDF) — ECDSA and deterministic ECDSA (its §6.3.2 incorporates RFC 6979).

### Deterministic nonces and hashing

- [RFC 6979: Deterministic Usage of DSA and ECDSA](https://www.rfc-editor.org/rfc/rfc6979.txt)
  — deterministic per-message nonce `k` via HMAC-DRBG. Not yet implemented here.
- [FIPS 180-4: Secure Hash Standard (SHA-256)](https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.180-4.pdf)
  (PDF) — the hash function Bitcoin signs over. Not yet implemented here.

### Bitcoin-specific rules for ECDSA signatures

- [BIP 66: Strict DER signatures](https://github.com/bitcoin/bips/blob/master/bip-0066.mediawiki)
  — signatures in Bitcoin transactions must use strict DER encoding.
  DER itself is specified in
  [ITU-T X.690](https://www.itu.int/rec/T-REC-X.690/en) (BER/CER/DER).
- [BIP 62: Dealing with malleability](https://github.com/bitcoin/bips/blob/master/bip-0062.mediawiki)
  — the draft that proposed the low-`s` rule (`s ≤ n/2`, replacing `s` by
  `n − s` otherwise) to remove ECDSA signature malleability. The low-`s`
  rule is enforced by Bitcoin Core; strict DER itself was deployed via
  BIP 66.

### Related, but a different scheme

- [BIP 340: Schnorr Signatures for secp256k1](https://github.com/bitcoin/bips/blob/master/bip-0340.mediawiki)
  — **Schnorr** signatures (used by Taproot), *not* ECDSA. Same curve,
  different scheme, 64-byte fixed-length signatures and 32-byte public
  keys. Not implemented here; included only to prevent confusion with
  the ECDSA work in this repository.

## Reference implementations

- [libsecp256k1](https://github.com/bitcoin-core/secp256k1) — the
  production, high-assurance reference implementation for secp256k1.
- [Bitcoin Core](https://github.com/bitcoin/bitcoin) — the reference
  Bitcoin client; its consensus rules define what a valid ECDSA signature
  is on the network.

## License

No license has been chosen yet for this repository.
