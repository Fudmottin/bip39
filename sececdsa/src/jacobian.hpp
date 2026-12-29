#ifndef SECECDSA_JACOBIAN_HPP
#define SECECDSA_JACOBIAN_HPP

#include "point.hpp"

namespace sececdsa {

// A point in Jacobian coordinates: the affine point is
//   (X / Z^2, Y / Z^3).
// Point addition and doubling in these coordinates need no modular
// inversions; a single inversion converts back to affine coordinates.
// The affine implementation in point.cpp remains the reference for
// teaching and testing; this module is a parallel, faster path.
struct JacobianPoint {
   boost_bigint X;
   boost_bigint Y;
   boost_bigint Z;
   bool infinity;

   JacobianPoint()
      : X{0}
      , Y{0}
      , Z{0}
      , infinity{true} {}
   // Promote an affine point: Z = 1.
   explicit JacobianPoint(const Point& affine)
      : X{affine.x}
      , Y{affine.y}
      , Z{1}
      , infinity{affine.infinity} {}
   JacobianPoint(const boost_bigint& X, const boost_bigint& Y, const boost_bigint& Z)
      : X{X}
      , Y{Y}
      , Z{Z}
      , infinity{Z == 0} {}
};

// Convert to affine coordinates (one modular inversion).
Point jacobian_to_affine(const JacobianPoint& pt);

// Jacobian point doubling. Doubling the point at infinity, or a point
// with Y == 0 (order 2), gives the point at infinity.
JacobianPoint jacobian_double(const JacobianPoint& pt);

// General Jacobian + Jacobian addition. If the points are negatives
// of each other the result is infinity; if they are equal, this
// delegates to jacobian_double().
JacobianPoint jacobian_add(const JacobianPoint& p1, const JacobianPoint& p2);

// Scalar multiplication by double-and-add, internally in Jacobian
// coordinates; returns the result in affine coordinates.
// Throws std::invalid_argument for a negative scalar.
Point jacobian_scalar_mult(const Point& pt, const boost_bigint& k);

} // namespace sececdsa

#endif // SECECDSA_JACOBIAN_HPP
