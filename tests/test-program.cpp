// The behaviour common to both programs
#include "check.h"
#include "core/version.h"
#include "mbpoll2/mbpoll2.h"
#include "mbpollctl/mbpollctl.h"

#include <sstream>

namespace {

  struct Result {
    int code;
    std::string out;
    std::string err;
  };

  template <class T>
  Result run (std::vector<const char *> arguments) {
    std::ostringstream out, err;
    arguments.insert (arguments.begin(), "/some/path/program");
    const int code = T (out, err).run (static_cast<int> (arguments.size()), arguments.data());
    return {code, out.str(), err.str()};
  }

  bool contains (const std::string &text, const std::string &part) {
    return text.find (part) != std::string::npos;
  }

  template <class T>
  void testCommon (const std::string &name) {
    for (const char *option : {"-V", "--version"}) {
      const Result r = run<T> ({option});
      CHECK (r.code == 0);
      CHECK (r.out == MBPOLL_VERSION "\n");
      CHECK (r.err.empty());
    }
    for (const char *option : {"-h", "--help"}) {
      const Result r = run<T> ({option});
      CHECK (r.code == 0);
      CHECK (contains (r.out, "usage: " + name + " "));
      CHECK (contains (r.out, "--version"));
      CHECK (r.err.empty());
    }
    {
      const Result r = run<T> ({"-w"});
      CHECK (r.code == 0);
      CHECK (contains (r.out, "WITHOUT ANY"));
    }
    // An error: nothing on the standard output, which only contains results
    for (const char *option : {"-Z", "--unknown"}) {
      const Result r = run<T> ({option});
      CHECK (r.code == 1);
      CHECK (r.out.empty());
      CHECK (r.err.compare (0, name.size() + 2, name + ": ") == 0);
      CHECK (contains (r.err, "Try -h for help."));
    }
    const Result r = run<T> ({});
    CHECK (r.code == 1);
    CHECK (r.out.empty());
    CHECK (contains (r.err, "missing"));
  }
}

int main() {
  testCommon<mbpoll::Mbpoll2> ("mbpoll2");
  testCommon<mbpoll::Mbpollctl> ("mbpollctl");
  return 0;
}
