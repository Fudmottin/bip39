#include "point.hpp"

namespace sececdsa {

bool is_on_curve(const Point& pt) {
   if (pt.infinity) {
      return true; // infinity is considered on the curve
   }
   boost_bigint lhs = mul_mod(pt.y, pt.y);
   boost_bigint rhs = add_mod(mul_mod(mul_mod(pt.x, pt.x), pt.x), 7); // x^3 + 7
   return lhs == rhs;
}

Point add_points(const Point& p1, const Point& p2) {
   if (p1.infinity) {
      return p2;
   }
   if (p2.infinity) {
      return p1;
   }

   boost_bigint lambda;
   if (p1.x == p2.x && p1.y == p2.y) {
      if (p1.y == 0) {
         // Point of order 2: doubling it gives the point at infinity
         // (the tangent is vertical). Without this guard the
         // denominator 2*y below would be zero and inv_mod would throw.
         return Point{0, 0, true};
      }
      // Point doubling
      lambda =
         mul_mod(add_mod(mul_mod(3, mul_mod(p1.x, p1.x)), 0), // 3*x^2 + a, a=0
                 inv_mod(mul_mod(2, p1.y), P));
   } else if (p1.x == p2.x) {
      // p1 == -p2: the joining line is vertical, so the sum is the
      // point at infinity. (Without this branch the denominator
      // p2.x - p1.x would be zero and inv_mod would throw.)
      return Point{0, 0, true};
   } else {
      // Point addition (p1 != p2, not vertically aligned)
      lambda = mul_mod(sub_mod(p2.y, p1.y), inv_mod(sub_mod(p2.x, p1.x), P));
   }

   boost_bigint x3 = sub_mod(sub_mod(mul_mod(lambda, lambda), p1.x), p2.x);
   boost_bigint y3 = sub_mod(mul_mod(lambda, sub_mod(p1.x, x3)), p1.y);

   return Point{x3, y3};
}

Point double_point(const Point& pt) {
   if (pt.infinity || pt.y == 0) {
      // Doubling infinity, or a point of order 2 (y == 0, vertical
      // tangent), gives the point at infinity.
      return Point{0, 0, true};
   }

   // For secp256k1, a = 0
   boost_bigint lambda =
      mul_mod(mul_mod(3, mul_mod(pt.x, pt.x)), inv_mod(mul_mod(2, pt.y), P));

   boost_bigint x3 = sub_mod(sub_mod(mul_mod(lambda, lambda), pt.x), pt.x);
   boost_bigint y3 = sub_mod(mul_mod(lambda, sub_mod(pt.x, x3)), pt.y);

   return Point{x3, y3};
}

Point scalar_mult(const Point& pt, const boost_bigint& k) {
   if (k < 0) {
      throw std::invalid_argument{"Scalar must be non-negative"};
   }
   if (k == 0 || pt.infinity) {
      return Point{0, 0, true};
   }

   Point result{0, 0, true}; // infinity
   Point addend = pt;

   // Process bits of k from LSB to MSB
   boost_bigint remaining = k;
   while (remaining > 0) {
      if (remaining % 2 == 1) {
         result = add_points(result, addend);
      }
      addend = double_point(addend);
      remaining /= 2;
   }

   return result;
}

} // namespace sececdsa
