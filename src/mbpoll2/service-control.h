// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/registry.h"
#include "mbpoll2/control-server.h"
#include "mbpoll2/service.h"

namespace mbpoll {

  // Executes the commands of mbpollctl on the service
  class ServiceControl {
    public:
      // Throws a std::runtime_error
      ServiceControl (Service &service, const Registry &registry, int number);

      // To be called between two requests of the Modbus clients
      void poll() { m_server.poll(); }

    private:
      nlohmann::json execute (const nlohmann::json &request);
      nlohmann::json status() const;
      nlohmann::json read (const nlohmann::json &request);
      nlohmann::json write (const nlohmann::json &request);
      nlohmann::json config (const nlohmann::json &request);

      Service &m_service;
      const int m_number;
      ControlServer m_server;
  };
}
