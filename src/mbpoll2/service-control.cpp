// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/service-control.h"
#include "core/control-protocol.h"
#include "core/files.h"
#include "core/version.h"
#include "mbpoll2/slave-access.h"

#include <stdexcept>

namespace mbpoll {

  using nlohmann::json;

  ServiceControl::ServiceControl (Service &service, const Registry &registry, int number)
    : m_service (service), m_number (number), m_server (registry.socketPath (number),
  [this] (const json & request) { return execute (request); }) {}

  json ServiceControl::execute (const json &request) {
    const std::string command = request.at ("command");

    if (command == "status") {
      return status();
    }
    if (command == "read") {
      return read (request);
    }
    if (command == "write") {
      return write (request);
    }
    if (command == "config") {
      return config (request);
    }
    if (command == "restart") {
      return {{"warnings", m_service.restart()}};
    }
    if (command == "stop") {
      m_service.stop();
      return json::object();
    }
    throw std::runtime_error ("unknown command: " + command);
  }

  json ServiceControl::status() const {
    json answer = m_service.status();

    answer["number"] = m_number;
    answer["pid"] = processId();
    answer["program"] = MBPOLL_VERSION;
    return answer;
  }

  json ServiceControl::read (const json &request) {
    SlaveAccess slave (m_service.server(), request.at ("slave"));

    return {{"values", slave.read (tableFromName (request.at ("table")), request.at ("address"),
                                   request.at ("count"))}};
  }

  json ServiceControl::write (const json &request) {
    const Table table = tableFromName (request.at ("table"));
    std::vector<uint16_t> values;

    for (const json &value : request.at ("values")) {
      // Otherwise, 65537 would become 1
      if (!value.is_number_unsigned() || value.get<uint64_t>() > (isBits (table) ? 1u : 0xFFFFu)) {
        throw std::runtime_error ("illegal value: " + value.dump());
      }
      values.push_back (value);
    }
    SlaveAccess (m_service.server(), request.at ("slave")).write (table, request.at ("address"), values);
    return json::object();
  }

  json ServiceControl::config (const json &request) {
    Configuration configuration = m_service.configuration();
    std::vector<std::string> warnings;
    const bool isNew = request.contains ("text") || request.contains ("set");

    if (request.contains ("text")) {
      // libmodbuspp checks the whole text, before the choice of an object
      configuration = m_service.parse (request["text"], request.value ("name", ""));
    }
    for (const json &assignment : request.value ("set", json::array())) {
      configuration.set (assignment);
    }
    if (isNew) {
      warnings = m_service.reconfigure (configuration);
    }
    if (request.value ("save", false)) {
      m_service.saveConfiguration();
    }
    return {{"text", m_service.configuration().text()}, {"file", m_service.file()}, {"warnings", warnings}};
  }
}
