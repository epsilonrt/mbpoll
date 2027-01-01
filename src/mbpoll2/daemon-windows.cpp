// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Windows has no fork(): the program is started again, with the same command line and a pipe
// whose handle is given by a variable of the environment.
#include "mbpoll2/daemon.h"
#include "core/files.h"

#include <cstdlib>
#include <stdexcept>
#include <system_error>
#include <vector>
#include <windows.h>

namespace mbpoll {

  namespace {

    const char Variable[] = "MBPOLL_DAEMON_PIPE";

    [[noreturn]] void fail (const std::string &what, DWORD error) {
      throw std::runtime_error ("Cannot start in the background, " + what + ": " +
                                std::system_category().message (static_cast<int> (error)));
    }

    HANDLE native (intptr_t handle) {
      return reinterpret_cast<HANDLE> (handle);
    }

    struct Handle {
      HANDLE value = INVALID_HANDLE_VALUE;
      ~Handle() {
        if (value != INVALID_HANDLE_VALUE) {
          ::CloseHandle (value);
        }
      }
    };

    // The child only has these handles. With that of the output of this program, a script that
    // reads it would wait for the end of the server.
    class InheritedHandles {
      public:
        explicit InheritedHandles (std::vector<HANDLE> handles) : m_handles (std::move (handles)) {
          SIZE_T size = 0;
          ::InitializeProcThreadAttributeList (nullptr, 1, 0, &size);
          m_buffer.resize (size);
          if (!::InitializeProcThreadAttributeList (list(), 1, 0, &size) ||
              !::UpdateProcThreadAttribute (list(), 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, m_handles.data(),
                                            m_handles.size() * sizeof (HANDLE), nullptr, nullptr)) {
            fail ("handles", ::GetLastError());
          }
        }
        ~InheritedHandles() { ::DeleteProcThreadAttributeList (list()); }
        InheritedHandles (const InheritedHandles &) = delete;
        InheritedHandles &operator= (const InheritedHandles &) = delete;

        LPPROC_THREAD_ATTRIBUTE_LIST list() {
          return reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST> (m_buffer.data());
        }

      private:
        std::vector<HANDLE> m_handles; // used until the start of the child
        std::vector<char> m_buffer;
    };

    void startChild (HANDLE pipe, HANDLE null) {
      InheritedHandles handles ({pipe, null});
      char program[32768];
      std::string commandLine = ::GetCommandLineA();
      STARTUPINFOEXA info {};
      PROCESS_INFORMATION child {};

      info.StartupInfo.cb = sizeof (info);
      info.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
      info.StartupInfo.hStdInput = info.StartupInfo.hStdOutput = info.StartupInfo.hStdError = null;
      info.lpAttributeList = handles.list();
      ::GetModuleFileNameA (nullptr, program, sizeof (program));
      ::SetEnvironmentVariableA (Variable, std::to_string (reinterpret_cast<intptr_t> (pipe)).c_str());

      // Out of the job of ssh or of a terminal, if they allow it: its end would stop the server
      BOOL ok = FALSE;
      for (const DWORD breakaway : {static_cast<DWORD> (CREATE_BREAKAWAY_FROM_JOB), static_cast<DWORD> (0)}) {
        ok = ::CreateProcessA (program, &commandLine[0], nullptr, nullptr, TRUE,
                               DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP | EXTENDED_STARTUPINFO_PRESENT |
                               breakaway, nullptr, nullptr, &info.StartupInfo, &child);
        if (ok || ::GetLastError() != ERROR_ACCESS_DENIED) {
          break;
        }
      }
      const DWORD error = ::GetLastError();
      ::SetEnvironmentVariableA (Variable, nullptr);
      if (!ok) {
        fail ("process", error);
      }
      ::CloseHandle (child.hThread);
      ::CloseHandle (child.hProcess);
    }
  }

  Daemon::Daemon() {
    const std::string handle = environment (Variable);

    if (!handle.empty()) {
      m_isChild = true;
      m_pipe = static_cast<intptr_t> (std::stoll (handle));
      ::SetHandleInformation (native (m_pipe), HANDLE_FLAG_INHERIT, 0);
      ::_putenv_s (Variable, "");
      return;
    }

    SECURITY_ATTRIBUTES inheritable {sizeof (inheritable), nullptr, TRUE};
    Handle reader, writer, null;
    if (!::CreatePipe (&reader.value, &writer.value, &inheritable, 0)) {
      fail ("pipe", ::GetLastError());
    }
    null.value = ::CreateFileA ("NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                &inheritable, OPEN_EXISTING, 0, nullptr);
    if (null.value == INVALID_HANDLE_VALUE) {
      fail ("NUL", ::GetLastError());
    }
    startChild (writer.value, null.value);
    m_pipe = reinterpret_cast<intptr_t> (reader.value);
    reader.value = INVALID_HANDLE_VALUE;
  }

  bool Daemon::send (const std::string &text) {
    DWORD n;
    return ::WriteFile (native (m_pipe), text.data(), static_cast<DWORD> (text.size()), &n, nullptr) != 0;
  }

  std::string Daemon::receive() {
    std::string text;
    char data[256];
    DWORD n;

    while (::ReadFile (native (m_pipe), data, sizeof (data), &n, nullptr) && n > 0) {
      text.append (data, n);
    }
    return text;
  }

  void Daemon::closePipe() {
    if (m_pipe != None) {
      ::CloseHandle (native (m_pipe));
      m_pipe = None;
    }
  }
}
