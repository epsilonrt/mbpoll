// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpollctl/service-commands.h"
#include "core/files.h"
#include "core/number.h"
#include "mbpollctl/control-client.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <ostream>
#include <sstream>
#include <thread>

namespace mbpoll {

  using nlohmann::json;

  namespace {

    // The link is closed at once, but the program may then wait for a busy disk to remove its files:
    // 13 s were seen on an SD card, after a build
    constexpr std::chrono::seconds EndTime (60);

    void pause() {
      std::this_thread::sleep_for (std::chrono::milliseconds (100));
    }

    std::streamoff fileSize (const std::string &path) {
      return std::ifstream (path, std::ios::binary | std::ios::ate).tellg();
    }

    // From this position to the end. Returns the next position.
    std::streamoff printFile (std::ostream &os, const std::string &path, std::streamoff position) {
      std::ifstream file (path, std::ios::binary);
      char data[4096];

      file.seekg (position);
      while (file.read (data, sizeof (data)), file.gcount() > 0) {
        // On Windows, the lines of the file end with \r\n, and "os" adds the \r again
        os.write (data, std::remove (data, data + file.gcount(), '\r') - data);
        position += file.gcount();
      }
      os.flush();
      return position;
    }

    std::string slaves (const json &status) {
      return toText (status.at ("slaves").get<std::vector<int>>());
    }
  }

  ListCommand::ListCommand (std::ostream &out, std::ostream &err)
    : Program ("mbpollctl list", "", "Lists the running servers and routers of this user.", out, err) {}

  int ListCommand::execute (const std::vector<std::string> &arguments) {
    const Registry registry;
    int code = EXIT_SUCCESS;

    refuseArguments (arguments);
    const std::vector<int> numbers = registry.running();
    if (numbers.empty()) {
      err() << "No server nor router is running." << std::endl;
    }
    for (const int number : numbers) {
      try {
        // Much longer than the longest request of a router
        const json s = ControlClient (registry, number).request ("status");
        out() << number << "  " << s.at ("type").get<std::string>() << "  "
              << s.at ("link").get<std::string>() << "  slaves " << slaves (s) << "  "
              << s.at ("file").get<std::string>() << std::endl;
      }
      catch (const std::exception &e) { // the others may answer. It may also have just ended.
        if (registry.isRunning (number)) {
          err() << number << "  " << e.what() << std::endl;
          code = EXIT_FAILURE;
        }
      }
    }
    return code;
  }

  StatusCommand::StatusCommand (std::ostream &out, std::ostream &err)
    : Command ("status", "", "Displays the state of a server or of a router.", out, err) {}

  int StatusCommand::execute (int number, const std::vector<std::string> &arguments) {
    refuseArguments (arguments);
    const json s = ControlClient (registry(), number).request ("status");
    const auto text = [&s] (const char *key) { return s.at (key).get<std::string>(); };
    const std::string name = text ("name"), log = text ("log");

    out() << "Number....: " << number << ", " << text ("type")
          << "\nProgram...: mbpoll2 " << text ("program") << ", process " << s.at ("pid")
          << "\nStarted...: " << localTime (s.at ("start").get<std::time_t>())
          << "\nFile......: " << text ("file") << (name.empty() ? "" : ", " + name)
          << "\nLog.......: " << (log.empty() ? "standard error" : log)
          << "\nLink......: " << text ("link")
          << "\nSlaves....: " << slaves (s);
    for (const json &master : s.value ("masters", json::array())) {
      out() << "\nMaster....: " << master.at ("name").get<std::string>() << ", "
            << master.at ("link").get<std::string>() << ", slaves " << slaves (master);
    }
    for (const std::string link : s.at ("lost-links")) {
      out() << "\nLost link.: " << link;
    }
    out() << "\nClients...: " << s.at ("clients")
          << "\nRequests..: " << s.at ("requests") << ", " << s.at ("failed-requests") << " failed"
          << std::endl;
    return EXIT_SUCCESS;
  }

  ConfigCommand::ConfigCommand (std::ostream &out, std::ostream &err)
    : Command ("config", "[options] [name]",
               "Displays the configuration of a server or of a router, or changes it. The new one is\n"
               "checked, then the link is opened again. If this fails, the previous one comes back.\n"
               "Without --save, the change is lost when it restarts.\n\n"
               "  name       with --load: that of the object, if the file describes several ones",
               out, err) {}

  void ConfigCommand::addOptions (popl::OptionParser &parser) {
    m_load = parser.add<popl::Value<std::string>> ("l", "load", "use the configuration of this JSON file");
    m_set = parser.add<popl::Value<std::string>> ("s", "set",
            "change a value, e.g. --set response-timeout=1000,\n"
            "--set rtu.rts=down or --set masters.0.settings=9600E1.\n"
            "This option may be repeated");
    m_save = parser.add<popl::Switch> ("S", "save",
                                       "write the configuration in the JSON file of the server. Its\n"
                                       "keys are sorted; the previous file is kept as .bak");
  }

  int ConfigCommand::execute (int number, const std::vector<std::string> &arguments) {
    json request = json::object();

    if (!arguments.empty() && !m_load->is_set()) {
      throw SyntaxError ("a name needs --load: " + arguments.front());
    }
    if (arguments.size() > 1) {
      throw SyntaxError ("unexpected argument: " + arguments[1]);
    }
    if (m_load->is_set()) {
      const std::string file = m_load->value (m_load->count() - 1);
      const std::ifstream stream (file);
      std::ostringstream text;
      if (!stream) {
        throw std::runtime_error ("Cannot open " + file);
      }
      text << stream.rdbuf();
      request["text"] = text.str();
      request["name"] = arguments.empty() ? "" : arguments.front();
    }
    for (size_t i = 0; i < m_set->count(); i++) {
      request["set"].push_back (m_set->value (i));
    }
    if (m_save->is_set()) {
      request["save"] = true;
    }
    const json reply = ControlClient (registry(), number).request ("config", request);
    printWarnings (reply);
    if (request.contains ("text") || request.contains ("set")) {
      err() << "The new configuration is in use." << std::endl;
    }
    if (m_save->is_set()) {
      err() << "Saved in " << reply.at ("file").get<std::string>() << "." << std::endl;
    }
    if (!request.contains ("text") && !request.contains ("set") && !m_save->is_set()) {
      out() << reply.at ("text").get<std::string>() << std::endl;
    }
    return EXIT_SUCCESS;
  }

  RestartCommand::RestartCommand (std::ostream &out, std::ostream &err)
    : Command ("restart", "", "Reads the JSON file again, and opens the link again. The values of the slaves are\n"
               "again those of the file. The number does not change.", out, err) {}

  int RestartCommand::execute (int number, const std::vector<std::string> &arguments) {
    refuseArguments (arguments);
    printWarnings (ControlClient (registry(), number).request ("restart"));
    return EXIT_SUCCESS;
  }

  StopCommand::StopCommand (std::ostream &out, std::ostream &err)
    : Command ("stop", "", "Stops a server or a router, and waits for its end.", out, err) {}

  int StopCommand::execute (int number, const std::vector<std::string> &arguments) {
    refuseArguments (arguments);
    ControlClient (registry(), number).request ("stop");
    const auto end = std::chrono::steady_clock::now() + EndTime;
    while (registry().isRunning (number)) {
      if (std::chrono::steady_clock::now() > end) {
        throw std::runtime_error ("number " + std::to_string (number) + ": it was asked to stop, but its program has not ended yet");
      }
      pause();
    }
    return EXIT_SUCCESS;
  }

  LogCommand::LogCommand (std::ostream &out, std::ostream &err)
    : Command ("log", "[-f]", "Displays the log of a server or of a router, if it is in a file.", out, err) {}

  void LogCommand::addOptions (popl::OptionParser &parser) {
    m_follow = parser.add<popl::Switch> ("f", "follow", "also display the new messages, until Ctrl-C or until the\n"
                                         "end of the server");
  }

  int LogCommand::execute (int number, const std::vector<std::string> &arguments) {
    refuseArguments (arguments);
    // That of a stopped server can still be read, until its number is used again
    std::string path = registry().logPath (number);
    if (registry().isRunning (number)) {
      path = ControlClient (registry(), number).request ("status").at ("log");
      if (path.empty()) {
        throw std::runtime_error ("number " + std::to_string (number) + " writes its log on its standard error");
      }
    }
    if (!std::ifstream (path)) {
      throw std::runtime_error ("there is no log for the number " + std::to_string (number));
    }
    if (path == registry().logPath (number)) {
      printFile (out(), Registry::oldLog (path), 0);
    }
    for (std::streamoff position = 0;;) {
      const bool isLast = !m_follow->is_set() || !registry().isRunning (number);
      const std::streamoff size = fileSize (path); // negative if it was removed

      if (size >= 0 && size < position) { // it has started again: the rest is in the other file
        printFile (out(), Registry::oldLog (path), position);
        position = 0;
      }
      position = printFile (out(), path, position);
      if (isLast) {
        return EXIT_SUCCESS;
      }
      pause();
    }
  }
}
