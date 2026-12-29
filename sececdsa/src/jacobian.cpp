#include "jacobian.hpp"

#include <stdexcept>

namespace sececdsa {

Point jacobian_to_affine(const JacobianPoint& pt) {
   if (pt.infinity) {
      return Point{0, 0, true};
   }
   const boost_bigint zi = inv_mod(pt.Z, P);
   const boost_bigint zi2 = mul_mod(zi, zi);
   const boost_bigint zi3 = mul_mod(zi2, zi);
   return Point{mul_mod(pt.X, zi2), mul_mod(pt.Y, zi3)};
}

JacobianPoint jacobian_double(const JacobianPoint& pt) {
   if (pt.infinity || pt.Y == 0) {
      // Doubling infinity, or a point of order 2 (vertical tangent),
      // gives the point at infinity.
      return JacobianPoint{};
   }

   // Formulas for a = 0 (see tutorial §9).
   const boost_bigint A = mul_mod(pt.X, pt.X);
   const boost_bigint B = mul_mod(pt.Y, pt.Y);
   const boost_bigint C = mul_mod(B, B);
   const boost_bigint s = add_mod(pt.X, B);
   const boost_bigint D = mul_mod(2, sub_mod(sub_mod(mul_mod(s, s), A), C));
   const boost_bigint E = mul_mod(3, A);
   const boost_bigint F = mul_mod(E, E);
   const boost_bigint X3 = sub_mod(F, mul_mod(2, D));
   const boost_bigint Y3 = sub_mod(mul_mod(E, sub_mod(D, X3)), mul_mod(8, C));
   const boost_bigint Z3 = mul_mod(mul_mod(2, pt.Y), pt.Z);
   return JacobianPoint{X3, Y3, Z3};
}

JacobianPoint jacobian_add(const JacobianPoint& p1, const JacobianPoint& p2) {
   if (p1.infinity) {
      return p2;
   }
   if (p2.infinity) {
      return p1;
   }

   const boost_bigint Z1Z1 = mul_mod(p1.Z, p1.Z);
   const boost_bigint Z2Z2 = mul_mod(p2.Z, p2.Z);
   const boost_bigint U1 = mul_mod(p1.X, Z2Z2);
   const boost_bigint U2 = mul_mod(p2.X, Z1Z1);
   const boost_bigint S1 = mul_mod(mul_mod(p1.Y, Z2Z2), p2.Z);
   const boost_bigint S2 = mul_mod(mul_mod(p2.Y, Z1Z1), p1.Z);

   if (U1 == U2) {
      if (S1 != S2) {
         // p1 == -p2: vertical line, sum is infinity.
         return JacobianPoint{};
      }
      // p1 == p2: use the doubling formulas.
      return jacobian_double(p1);
   }

   const boost_bigint H = sub_mod(U2, U1);
   const boost_bigint H2 = mul_mod(H, H);
   const boost_bigint H3 = mul_mod(H2, H);
   const boost_bigint R = sub_mod(S2, S1);
   const boost_bigint X3 = sub_mod(sub_mod(mul_mod(R, R), H3), mul_mod(2, mul_mod(U1, H2)));
   const boost_bigint Y3 = sub_mod(mul_mod(R, sub_mod(mul_mod(U1, H2), X3)), mul_mod(S1, H3));
   const boost_bigint Z3 = mul_mod(H, mul_mod(p1.Z, p2.Z));
   return JacobianPoint{X3, Y3, Z3};
}

Point jacobian_scalar_mult(const Point& pt, const boost_bigint& k) {
   if (k < 0) {
      throw std::invalid_argument{"Scalar must be non-negative"};
   }
   if (k == 0 || pt.infinity) {
      return Point{0, 0, true};
   }

   JacobianPoint result;
   JacobianPoint addend{pt};
   boost_bigint remaining = k;
   while (remaining > 0) {
      if (remaining % 2 == 1) {
         result = jacobian_add(result, addend);
      }
      addend = jacobian_double(addend);
      remaining /= 2;
   }
   return jacobian_to_affine(result);
}

} // namespace sececdsa
