// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "check.h"
#include "core/number.h"
#include "throws.h"

using namespace mbpoll;
using List = std::vector<int>;

int main() {
  // Integers, with the bases of mbpoll 1
  CHECK (parseInteger ("x", "42", 0, 100) == 42);
  CHECK (parseInteger ("x", "-42", -100, 100) == -42);
  CHECK (parseInteger ("x", "0x1F", 0, 100) == 31);
  CHECK (parseInteger ("x", "010", 0, 100) == 8);
  CHECK (parseInteger ("x", "010", 0, 100, 10) == 10);
  CHECK (refused ([] { parseInteger ("size", "abc", 0, 9); }, "Illegal size value: abc"));
  CHECK (refused ([] { parseInteger ("size", "", 0, 9); }));
  CHECK (refused ([] { parseInteger ("size", "5.7", 0, 9); }, "Illegal size value: 5.7"));
  CHECK (refused ([] { parseInteger ("size", "10", 0, 9); }, "size out of range (10)"));
  CHECK (refused ([] { parseInteger ("size", "99999999999999999999", INT64_MIN, INT64_MAX); },
                  "out of range"));
  CHECK (parseUnsigned ("x", "18446744073709551615") == UINT64_MAX);
  CHECK (refused ([] { parseUnsigned ("x", "18446744073709551616"); }, "out of range"));
  CHECK (refused ([] { parseUnsigned ("x", "-1"); }, "out of range"));

  // Reals
  CHECK (parseReal ("x", "0.25", 0, 1) == 0.25);
  CHECK (parseReal ("x", "1e-2", 0, 1) == 0.01);
  for (const char *text : {"", "a", "0.5s", "inf", "nan", "1.5", "-1", "1e999"}) {
    CHECK (refused ([text] { parseReal ("x", text, 0, 1); }));
  }

  // Lists
  CHECK (parseNumberList ("x", "12") == List ({12}));
  CHECK (parseNumberList ("x", "32,33,34,36:40") == List ({32, 33, 34, 36, 37, 38, 39, 40}));
  CHECK (parseNumberList ("x", "40:36,1") == List ({36, 37, 38, 39, 40, 1}));
  CHECK (parseNumberList ("x", "0x10,010") == List ({16, 8}));
  CHECK (parseNumberList ("x", "5:5, 7,") == List ({5, 7}));
  CHECK (parseNumberList ("x", "0:65535").size() == 65536);
  for (const char *text : {"", ",", "1,,2", "1:", ":1", "1:2:3", "1;2", "a", "1-3"}) {
    CHECK (refused ([text] { parseNumberList ("x", text); }));
  }
  CHECK (refused ([] { parseNumberList ("slave address", "0:2000000000"); }, "Too many values"));
  CHECK (refused ([] { parseNumberList ("x", "1:65536,1"); }, "Too many values"));

  CHECK (toText (List ({1})) == "[1]");
  CHECK (toText (List ({1, 2, -3})) == "[1,2,-3]");
  return 0;
}
