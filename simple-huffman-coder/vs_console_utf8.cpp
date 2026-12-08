#include <cstdio>
#include <windows.h>

namespace {

struct ConsoleOutputEncoding {
    ConsoleOutputEncoding() : previous(GetConsoleOutputCP()) {
        if (previous != 0 && previous != CP_UTF8) {
            changed = SetConsoleOutputCP(CP_UTF8) != 0;
        }
    }

    ~ConsoleOutputEncoding() {
        if (changed) {
            std::fflush(stdout);
            SetConsoleOutputCP(previous);
        }
    }

    UINT previous;
    bool changed = false;
};

ConsoleOutputEncoding console_output_encoding;

} // namespace
