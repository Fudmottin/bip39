#ifndef SECECDSA_POINT_HPP
#define SECECDSA_POINT_HPP

#include "field.hpp"

namespace sececdsa {

struct Point {
   boost_bigint x;
   boost_bigint y;
   bool infinity;

   Point()
      : x{0}
      , y{0}
      , infinity{true} {}
   Point(const boost_bigint& x, const boost_bigint& y)
      : x{x}
      , y{y}
      , infinity{false} {}
   Point(const boost_bigint& x, const boost_bigint& y, bool infinity)
      : x{x}
      , y{y}
      , infinity{infinity} {}
};

/** Check if a point is on the curve y^2 = x^3 + 7 (mod p) */
bool is_on_curve(const Point& pt);

/** Add two points (affine formulas) */
Point add_points(const Point& a, const Point& b);

/** Double a point (point doubling formulas) */
Point double_point(const Point& pt);

/** Multiply a point by a scalar k using double-and-add */
Point scalar_mult(const Point& pt, const boost_bigint& k);

/** Clear a point (prevent data leaks) */
inline void clear_point(Point& pt) {
   pt.x = 0;
   pt.y = 0;
   pt.infinity = true;
}

} // namespace sececdsa

#endif // SECECDSA_POINT_HPP
