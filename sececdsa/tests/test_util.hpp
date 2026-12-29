#pragma once

// Minimal dependency-free test harness shared by the per-module test
// executables. Each executable has its own main(); check() reports
// PASS/FAIL and counts failures, which main() turns into an exit code
// that CTest inspects.

#include <iostream>
#include <stdexcept>

namespace testutil {

inline int& failure_count() {
   static int count = 0;
   return count;
}

inline void check(bool condition, const char* name) {
   std::cout << (condition ? "PASS" : "FAIL") << ": " << name << '\n';
   if (!condition) {
      ++failure_count();
   }
}

template <typename F>
bool throws_invalid_argument(F&& f) {
   try {
      f();
   } catch (const std::invalid_argument&) {
      return true;
   } catch (...) {
      return false;
   }
   return false;
}

inline int report_and_exit() {
   if (failure_count() != 0) {
      std::cerr << failure_count() << " test(s) failed\n";
      return 1;
   }
   std::cout << "All tests passed\n";
   return 0;
}

} // namespace testutil
