#pragma once

#include <cstdio>

// Minimal assertion helper: prints PASS/FAIL per check and counts failures.
// Each test's main() should end with `return test_result();` so CTest sees a
// non-zero exit code when any check fails.

inline int &test_failures() {
  static int failures = 0;
  return failures;
}

#define CHECK(cond, desc)                                                      \
  do {                                                                         \
    const bool ok_ = static_cast<bool>(cond);                                  \
    std::printf("%s  %s\n", ok_ ? "PASS" : "FAIL", desc);                      \
    if (!ok_)                                                                  \
      ++test_failures();                                                       \
  } while (0)

inline int test_result() {
  std::printf("%d failing\n", test_failures());
  return test_failures() == 0 ? 0 : 1;
}
