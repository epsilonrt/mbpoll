// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/values.h"

#include <string>

namespace mbpoll {

  // Names of the tables in the messages between mbpoll2 and mbpollctl: those of the JSON files of
  // libmodbuspp. The second one throws a std::runtime_error.
  std::string protocolName (Table table);
  Table tableFromName (const std::string &name);
}
