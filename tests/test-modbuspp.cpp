// A server and a master in the same program
#include "check.h"

#include <modbuspp.h>

int main() {
  const std::string port ("15120");
  Modbus::Server server (Modbus::Tcp, "127.0.0.1", port);
  Modbus::BufferedSlave &data = server.addSlave (10);
  data.setBlock (Modbus::HoldingRegister, 4);
  CHECK (data.writeRegister (1, 1234) == 1);
  CHECK (server.open());
  CHECK (server.run());

  Modbus::Master master (Modbus::Tcp, "127.0.0.1", port);
  Modbus::Slave &slave = master.addSlave (10);
  std::uint16_t value = 0;
  CHECK (master.open());
  CHECK (slave.readRegisters (1, &value) == 1);
  CHECK (value == 1234);
  return 0;
}
