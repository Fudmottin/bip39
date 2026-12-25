# Secp256k1 from Scratch: A Gentle Tutorial

**Goal:** Build your own secp256k1 ECDSA implementation from high-school-level math to a working Bitcoin-compatible signing/verification system.

**Target audience:** Someone with basic algebra, comfortable with exponents and modular arithmetic, but rusty on the details.

---

## Table of Contents

1. [What is secp256k1?](#1-what-is-secp256k1)
2. [The Math You Need](#2-the-math-you-need)
3. [The Curve Parameters](#3-the-curve-parameters)
4. [Field Arithmetic (mod p)](#4-field-arithmetic-mod-p)
5. [Scalar Arithmetic (mod n)](#5-scalar-arithmetic-mod-n)
6. [Elliptic Curve Point Operations](#6-elliptic-curve-point-operations)
7. [Point Addition (Affine Formulas)](#7-point-addition-affine-formulas)
8. [Point Doubling](#8-point-doubling)
9. [Jacobian Coordinates (Why They Matter)](#9-jacobian-coordinates-why-they-matter)
10. [Scalar Multiplication (Double-and-add)](#10-scalar-multiplication-double-and-add)
11. [ECDSA Signing](#11-ecdsa-signing)
12. [ECDSA Verification](#12-ecdsa-verification)
13. [Putting It Together: A Roadmap](#13-putting-it-together-a-roadmap)
14. [Bitcoin-Specific Details](#14-bitcoin-specific-details)
15. [Recommended Standards Documents](#15-recommended-standards-documents)
16. [Step-by-Step Implementation Plan](#16-step-by-step-implementation-plan)
17. [Example: Computing 2·G by Hand](#17-example-computing-2g-by-hand)

---

## 1. What is secp256k1?

**secp256k1** is an elliptic curve defined over a finite field. It is:

```
y² = x³ + 7   (mod p)
```

The curve is used by **Bitcoin** for its ECDSA digital signatures. The curve has:

- **256-bit** field size (numbers up to ~2²⁵⁶)
- A **large prime** field modulus **p**
- A **large prime** group order **n** (number of points on the curve)
- A well-known base point **G** (the "generator")

The security comes from the **elliptic curve discrete log problem**: given Q = d·G, it's hard to find d.

---

## 2. The Math You Need

### Finite Fields (Modular Arithmetic)

A finite field of size **p** (prime) contains the integers {0, 1, ..., p−1}.

**Addition:** (a + b) mod p  
**Subtraction:** (a − b) mod p  
**Multiplication:** (a · b) mod p  
**Modular Inverse:** a⁻¹ such that a · a⁻¹ ≡ 1 (mod p)

**Key property:** Every non-zero element has a unique modular inverse.

### Elliptic Curves over Finite Fields

A curve y² = x³ + ax + b over a finite field Fₚ has points (x, y) satisfying the equation.

For secp256k1: **a = 0, b = 7**

### Points at Infinity

The curve has a special point called the **"point at infinity"** (∞), which acts as the identity element for addition (like 0 for regular addition).

### Curve Group Properties

The set of all points on the curve (including ∞) forms an **abelian group** under point addition:
- **Identity:** ∞
- **Inverse:** (x, y)⁻¹ = (x, −y mod p)
- **Associativity, commutativity, identity, inverses** all hold

---

## 3. The Curve Parameters

| Parameter | Symbol | Value | Description |
|-----------|--------|-------|-------------|
| Field modulus | p | 2²⁵⁶ − 0x1000003D1 | ~1.15 × 10⁷⁷ |
| Group order | n | 0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141 | Number of points on the curve |
| Curve coefficient | a | 0 | y² = x³ + 0·x + 7 |
| Curve coefficient | b | 7 | y² = x³ + 7 |
| Generator x | Gx | 0x79BE667EF9DCBBAC55A06295CE870B07029BFCDB2DCE28D959F2815B16F81798 | x-coordinate of G |
| Generator y | Gy | 0x483ADA7726A3C4655DA4FBFC0E1108A8FD17B448A68554199C47D08FFB10D4B8 | y-coordinate of G |

**Check:** G lies on the curve:
```
Gy² ≡ Gx³ + 7 (mod p)  ✓
```

---

## 4. Field Arithmetic (mod p)

### Normal Addition
```
(a + b) mod p
```

### Normal Multiplication
```
(a · b) mod p
```

### Modular Inverse (using Fermat's Little Theorem)
Since p is prime:
```
a⁻¹ ≡ a^(p−2) (mod p)
```

**Why this works:** By Fermat's Little Theorem, for any a ≠ 0 (mod p):
```
a^(p−1) ≡ 1 (mod p)
```
Dividing both sides by a:
```
a^(p−2) · a ≡ 1 (mod p)
```
So a^(p−2) is the modular inverse.

### Example
Find 3⁻¹ mod 7:
```
3⁻¹ ≡ 3^(7−2) ≡ 3⁵ ≡ 243 ≡ 5 (mod 7)
Check: 3 · 5 = 15 ≡ 1 (mod 7) ✓
```

---

## 5. Scalar Arithmetic (mod n)

Scalars are integers modulo **n** (the group order). All scalar operations wrap around n:

```
(a + b) mod n
(a · b) mod n
```

**Important:** Unlike field arithmetic (mod p), scalar arithmetic uses **n**, not p. The order n is slightly smaller than p:
```
n = p − 0x14551231950b75fc4402da1722fc9baee
```

---

## 6. Elliptic Curve Point Operations

### Affine Coordinates
Points are stored as (x, y).

### Point Addition (Affine Formulas)

Given two points P₁ = (x₁, y₁) and P₂ = (x₂, y₂) on the curve:

**If x₁ ≠ x₂** (points are not vertically aligned):
```
s = (y₂ − y₁) · (x₂ − x₁)⁻¹  mod p
x₃ = s² − x₁ − x₂          mod p
y₃ = s · (x₁ − x₃) − y₁  mod p
```

**If x₁ = x₂** (points are vertically aligned or same point):
- If y₁ = y₂: **Point Doubling** (see below)
- If y₁ = −y₂: Result is ∞ (point at infinity)

### Point Doubling

Given P = (x₁, y₁):

```
s = (3 · x₁² + a) · (2 · y₁)⁻¹  mod p
x₃ = s² − 2 · x₁               mod p
y₃ = s · (x₁ − x₃) − y₁       mod p
```

For secp256k1 (a = 0):
```
s = (3 · x₁²) · (2 · y₁)⁻¹  mod p
```

### Point at Infinity
∞ + P = P for any point P.  
∞ + ∞ = ∞.

---

## 7. Point Addition (Affine Formulas)

Let me write the full formulas clearly:

**Addition (P₁ ≠ ±P₂):**
```
λ = (y₂ − y₁) / (x₂ − x₁)   mod p
x₃ = λ² − x₁ − x₂          mod p
y₃ = λ(x₁ − x₃) − y₁      mod p
```

**Doubling (P₁ = P₂):**
```
λ = (3x₁² + a) / (2y₁)    mod p
x₃ = λ² − 2x₁            mod p
y₃ = λ(x₁ − x₃) − y₁    mod p
```

**Inverse of (x₂ − x₁):** Compute (x₂ − x₁)⁻¹ mod p using Fermat's Little Theorem.

---

## 8. Point Doubling

For secp256k1 (a = 0):

```
λ = (3 · x₁²) · (2 · y₁)⁻¹   mod p
x₃ = λ² − 2 · x₁           mod p
y₃ = λ · (x₁ − x₃) − y₁   mod p
```

**Example:** Doubling G would require computing 3·Gx² and 2·Gy, then modular inverses.

---

## 9. Jacobian Coordinates (Why They Matter)

**The Problem with Affine Coordinates:**
Every point addition requires a modular inverse (computing (x₂−x₁)⁻¹ mod p). Modular inverses are **slow** compared to addition/multiplication.

**The Solution: Jacobian Coordinates**
Store points as (X, Y, Z) where the actual affine point is:
```
X_affine = X / Z²
Y_affine = Y / Z³
```

In Jacobian coordinates, **point addition does NOT require modular inversion!**

### Jacobian Addition Formulas

Given P₁ = (X₁, Y₁, Z₁) and P₂ = (X₂, Y₂, Z₂):

```
U₁ = X₁ · Z₂²
U₂ = X₂ · Z₁²
S₁ = Y₁ · Z₂³
S₂ = Y₂ · Z₁³

if U₁ = U₂:
    if S₁ ≠ S₂: result is ∞ (the points are negatives of each other)
    else: the points are equal — use the Jacobian **doubling** formulas
           (addition and doubling are separate formulas; doubling is not
           the same as addition with U₁ = U₂)
else:
    H = U₂ − U₁
    R = S₂ − S₁
    X₃ = R² − H³ − 2U₁H²
    Y₃ = R(U₁H² − X₃) − S₁H³
    Z₃ = H · Z₁ · Z₂
```

**Key insight:** No modular inverses needed! Just multiplications and additions modulo p.

---

## 10. Scalar Multiplication (Double-and-add)

To compute k·G (k times adding G to itself):

**Binary method (double-and-add):**
```
result = ∞
for each bit of k (from MSB to LSB):
    result = result + result  (double)
    if bit == 1:
        result = result + G  (add G)
```

**Example: 13 = 1101₂**
```
result = ∞
bit 1: result = ∞ + ∞ = ∞, then result = ∞ + G = G
bit 1: result = G + G = 2G, then result = 2G + G = 3G
bit 0: result = 3G + 3G = 6G
bit 1: result = 6G + 6G = 12G, then result = 12G + G = 13G
```

**Faster methods exist** (windowed methods, wNAF, Shamir's trick) but double-and-add is the simplest to understand.

---

## 11. ECDSA Signing

### Given:
- Secret key **d** (random, 1 ≤ d < n)
- Message hash **z** (256-bit number, typically SHA-256 of message)
- Nonce **k** (random, 1 ≤ k < n, used once)

### Algorithm:
```
1. R = k · G                    (compute k times generator)
2. r = R.x mod n              (x-coordinate of R, modulo group order)
3. If r = 0: retry with different k
4. s = k⁻¹ · (z + r · d) mod n
   — every operation here is mod **n**, not mod p. In particular, do
     not compute (z + r·d) mod p and then reduce mod n; that is not
     the same value.
5. If s = 0: retry with different k
6. Signature = (r, s)
```

**Normalization (Bitcoin policy, not core ECDSA):** Bitcoin rejects
signatures with `s > n/2`. Signers therefore replace `s` by `n − s` in
that case, which is the other valid signature for the same `r`. This
low-`s` rule removes ECDSA's inherent `(r, n − s)` malleability; it
originated in BIP 62 and is enforced by Bitcoin Core (see §14).

---

## 12. ECDSA Verification

### Given:
- Signature (r, s)
- Public key Q = d · G
- Message hash z

### Algorithm:
```
1. If r = 0, r ≥ n, s = 0, or s ≥ n: invalid
   (in practice Bitcoin also requires `s ≤ n/2`, see §14)
2. w = s⁻¹ mod n
3. u1 = z · w mod n
4. u2 = r · w mod n
5. R = u1 · Q + u2 · G
6. If R = ∞: invalid
7. x = R.x
8. Check: x mod n == r
```

### Why it works:
The verification checks that the signature was created correctly by verifying the elliptic curve group equation.

---

## 13. Putting It Together: A Roadmap

### Phase 1: Field Arithmetic (Day 1-2)
- Implement mod p addition, subtraction, multiplication
- Implement mod p modular inverse (Fermat's Little Theorem)
- Test with small examples

### Phase 2: Scalar Arithmetic (Day 3)
- Implement mod n addition, multiplication
- Implement mod n modular inverse (Fermat's Little Theorem with n)

The group order **n** is prime, so modular inverses mod n also use Fermat's Little Theorem:
```
a⁻¹ mod n ≡ a^(n−2) mod n
```

Do not mix the two moduli: point coordinates are reduced mod **p**,
scalars (`d`, `k`, `r`, `s`, `u1`, `u2`) are reduced mod **n**. Reducing a
scalar computation mod `p` first and only then mod `n` is not equivalent
to reducing mod `n` directly.

### Phase 3: Point Addition (Day 4-5)
- Implement affine point addition
- Test with G, 2G, 3G, etc.
- Implement point doubling
- Verify points satisfy y² = x³ + 7 (mod p)

### Phase 4: Jacobian Coordinates (Day 6)
- Convert affine points to Jacobian (X, Y, Z)
- Implement Jacobian point addition (no inversions needed!)
- Test that Jacobian addition matches affine addition

### Phase 5: Scalar Multiplication (Day 7)
- Implement double-and-add scalar multiplication
- Compute k·G for various k
- Verify: 2·G, 3·G, etc.

### Phase 6: ECDSA Signing (Day 8-9)
- Generate random secret key d
- Generate random nonce k (using OpenSSL RAND_priv_bytes)
- Compute r = (k·G).x mod n
- Compute s = k⁻¹ · (z + r·d) mod n
- Output signature (r, s)

### Phase 7: ECDSA Verification (Day 10)
- Verify a signature using the public key
- Test against known Bitcoin signatures

### Phase 8: Integration & Testing (Day 11-12)
- Compare your implementation against the reference secp256k1 library
- Test with known test vectors
- Build your C++ program with Boost multiprecision

---

## 14. Bitcoin-Specific Details

### RFC 6979 (Deterministic ECDSA Nonces)
libsecp256k1's derandomized ECDSA uses **RFC 6979** to deterministically
generate the nonce `k` from the secret key and the message hash, using an
HMAC-DRBG seeded with `HMAC(x, 0x00)` and `HMAC(x, 0x01)` style inputs and
rejection sampling for values outside `[1, n−1]`. This makes signatures
reproducible and removes dependence on the RNG at signing time. (RFC 6979
is generic DSA/ECDSA, not Bitcoin-specific; FIPS 186-5 §6.3.2 adopts the
same procedure.)

### Bitcoin ECDSA rules: DER and low-`s`
These are Bitcoin network rules, not part of core ECDSA:

- **Strict DER** ([BIP 66](https://github.com/bitcoin/bips/blob/master/bip-0066.mediawiki)):
  signatures in transactions must be strict DER-encoded ASN.1
  (`0x30` length `0x02` … `0x02` … plus a sighash byte, which is *not*
  part of the DER encoding).
- **Low-`s`** (proposed in [BIP 62](https://github.com/bitcoin/bips/blob/master/bip-0062.mediawiki),
  enforced by Bitcoin Core): require `s ≤ n/2`; signers replace `s` by
  `n − s` otherwise. This removes the `(r, n − s)` malleability of ECDSA.

### Public Key Encodings
Public keys are **not** DER-encoded. They are raw curve-point encodings:

- **Uncompressed:** 65 bytes — `0x04 ‖ x (32 bytes) ‖ y (32 bytes)`
- **Compressed:** 33 bytes — `0x02` or `0x03` (indicating even/odd `y`)
  followed by the 32-byte `x` coordinate.

DER encoding applies to *signatures* in Bitcoin transactions, not keys.

### BIP 340 — a different scheme, not ECDSA
[BIP 340](https://github.com/bitcoin/bips/blob/master/bip-0340.mediawiki)
standardizes **Schnorr** signatures over secp256k1 (Taproot), with
fixed 64-byte signatures and 32-byte x-only public keys. It does **not**
specify RFC 6979, low-`s`, or DER — those belong to the ECDSA path
above. Do not confuse the two.

---

## 15. Recommended Standards Documents

| Standard | Type | Link | Purpose |
|----------|------|------|---------|
| **SEC 2** | PDF | [secg.org/sec2-v2.pdf](https://www.secg.org/sec2-v2.pdf) | Curve parameters: `p`, `a`, `b`, `G`, `n` |
| **SEC 1** | PDF | [secg.org/sec1-v2.pdf](https://www.secg.org/sec1-v2.pdf) | ECDSA generation/verification; point encodings |
| **FIPS 186-5** | PDF | [NIST.FIPS.186-5.pdf](https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.186-5.pdf) | ECDSA and deterministic ECDSA (§6.3.2, §6.4) |
| **RFC 6979** | Text | [rfc-editor.org/rfc/rfc6979.txt](https://www.rfc-editor.org/rfc/rfc6979.txt) | Deterministic ECDSA nonce generation |
| **FIPS 180-4** | PDF | [NIST.FIPS.180-4.pdf](https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.180-4.pdf) | SHA-256 |
| **X.690** | ITU page | [itu.int/rec/T-REC-X.690/en](https://www.itu.int/rec/T-REC-X.690/en) | BER/CER/DER encoding (signatures, per BIP 66) |
| **BIP 66** | Markdown | [bip-0066.mediawiki](https://github.com/bitcoin/bips/blob/master/bip-0066.mediawiki) | Strict DER signatures (deployed) |
| **BIP 62** | Markdown | [bip-0062.mediawiki](https://github.com/bitcoin/bips/blob/master/bip-0062.mediawiki) | Low-`s` rule (draft; enforced by Bitcoin Core) |
| **BIP 340** | Markdown | [bip-0340.mediawiki](https://github.com/bitcoin/bips/blob/master/bip-0340.mediawiki) | Schnorr signatures — **not** ECDSA |
| **libsecp256k1** | Repo | [github.com/bitcoin-core/secp256k1](https://github.com/bitcoin-core/secp256k1) | Reference implementation |

All links above were checked and resolve (not 404).

---

## 16. Step-by-Step Implementation Plan

### Step 1: Set Up Your Project
Your skeleton at `/Users/david/Projects/cpp/bip39/sececdsa/` already has:
- `CMakeLists.txt` (uses Boost program_options + OpenSSL Crypto)
- `build.sh` (debug/release build helper)
- `src/main.cpp` (skeleton with OpenSSL randomness)

### Step 2: Add Boost Multiprecision
Replace the optimized field/scalar code with `boost::multiprecision::cpp_int`:

```cpp
#include <boost/multiprecision/cpp_int.hpp>
using boost_bigint = boost::multiprecision::cpp_int;
```

### Step 3: Define Constants
Do **not** write these as `constexpr` hex literals with a `ULL` suffix:
`cpp_int` is not a literal type, and 256-bit values overflow `ULL`.
Declare them `extern const` in the header and define them once in a
`.cpp` file — e.g. `p` arithmetically as `(1<<256) − (1<<32) − 977`, and
`n`, `Gx`, `Gy` from four 64-bit limbs:
```cpp
// field.cpp
boost_bigint from_limbs(std::array<unsigned long long, 4> limbs) {
   boost_bigint value{0};
   for (auto limb : limbs) value = (value << 64) | static_cast<boost_bigint>(limb);
   return value;
}
const boost_bigint P = (boost_bigint{1} << 256) - (boost_bigint{1} << 32) - 977;
const boost_bigint N = from_limbs({0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFEULL,
                                   0xBAAEDCE6AF48A03BULL, 0xBFD25E8CD0364141ULL});
```

### Step 4: Implement Basic Operations
Field operations are fixed mod `p` (scalar operations, §5, reduce mod `n`
separately — see the warning in §11). For the inverse use `powm` from
`<boost/multiprecision/integer.hpp>`; neither `modpow` nor `mod_inverse`
exists in the installed Boost 1.92:
```cpp
boost_bigint add_mod(const boost_bigint& a, const boost_bigint& b) { return (a + b) % P; }
boost_bigint mul_mod(const boost_bigint& a, const boost_bigint& b) { return (a * b) % P; }
boost_bigint inv_mod(const boost_bigint& a, const boost_bigint& mod) {
    // Fermat's little theorem: mod is prime (p or n), so a^(mod-2) == a^-1 (mod mod)
    return boost::multiprecision::powm(a % mod, mod - 2, mod);
}
```

### Step 5: Implement Point Addition
```cpp
struct Point {
    boost_bigint x, y;
    bool is_infinity;
};

Point add_points(const Point& p1, const Point& p2) {
    if (p1.is_infinity) return p2;
    if (p2.is_infinity) return p1;
    if (p1.x == p2.x && p1.y == p2.y) {
        // Point doubling (declare lambda outside the branches!)
        boost_bigint lambda = (3 * p1.x * p1.x) * inv_mod(2 * p1.y, P);
        ...
    } else if (p1.x == p2.x) {
        // p1 == -p2: vertical line, result is the point at infinity
        return Point{};
    } else {
        // Point addition
        boost_bigint lambda = (p2.y - p1.y) * inv_mod(p2.x - p1.x, P);
    }
    // ... compute x3, y3 with all arithmetic mod p
    return {x3 % P, y3 % P, false};
}
// (In the real implementation lambda is declared before the if/else.)
```

### Step 6: Implement Scalar Multiplication
```cpp
Point scalar_mult(boost_bigint k, const Point& G) {
    Point result{0, 0, true}; // infinity
    
    while (k > 0) {
        if (k % 2 == 1) {
            result = add_points(result, G);
        }
        G = add_points(G, G);
        k /= 2;
    }
    
    return result;
}
```

### Step 7: Test Vectors
Compute and verify:
- 2·G, 3·G, 10·G
- Sign and verify a test message
- Compare with Bitcoin's reference implementation

---

## 17. Example: Computing 2·G by Hand

**Given:**
- Gx = 0x79BE667E...F81798
- Gy = 0x483ADA77...D4B8
- P = (Gx, Gy)

**Doubling formulas (a = 0):**
```
λ = (3 · Gx²) · (2 · Gy)⁻¹  mod p
x₃ = λ² − 2 · Gx            mod p
y₃ = λ · (Gx − x₃) − Gy     mod p
```

**Result:** 2·G = (x₃, y₃)

---

## Summary

This tutorial covers:
1. The curve parameters (p, n, G)
2. Field arithmetic (mod p)
3. Scalar arithmetic (mod n) — as a separate modulus; see the warning in §11
4. Point addition and doubling formulas (affine coordinates)
5. Jacobian coordinates — taught here, but not used in the current
   implementation, which stays affine for clarity
6. Scalar multiplication (double-and-add)
7. ECDSA signing algorithm
8. ECDSA verification algorithm
9. Standards documents (SEC 2, SEC 1, FIPS 186-5, RFC 6979, BIP 66, BIP 62;
   BIP 340 is Schnorr, not ECDSA — see §14)
10. Implementation roadmap

Implementation status lives in the project `README.md`; this document is
the teaching material, not a claim that every section above is built.
