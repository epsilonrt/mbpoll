// Minimal test helper, without any dependency
// This test code is in the public domain.
#pragma once
#include <cerrno>
#include <cstdlib>
#include <iostream>

// Stays active in Release mode, unlike assert()
#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::cerr << __FILE__ << ":" << __LINE__ << ": failed: " #cond           \
                << " (errno " << errno << ")" << std::endl;                    \
      std::exit (EXIT_FAILURE);                                                \
    }                                                                          \
  } while (0)
