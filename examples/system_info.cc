#include "co/def.h"
#include "co/os.h"
#include "co/print.h"
#include "co/time.h"

#include <csignal>

volatile std::sig_atomic_t received = 0;

void on_signal(int number) {
    received = number;
}

int main() {
#ifdef __arch64
    constexpr int bits = 64;
#else
    constexpr int bits = 32;
#endif
#ifdef _WIN32
    constexpr auto platform = "Windows";
#else
    constexpr auto platform = "POSIX";
#endif
    co::println(platform, " ", bits, "-bit at ", co::now.str());
    co::println("pid=", os::pid(), " CPUs=", os::cpunum(), " page bytes=", os::pagesize());
    co::println("executable=", os::exepath(), " name=", os::exename());
    co::println("directory=", os::exedir(), " cwd=", os::cwd());
    if (os::pid() <= 0 || os::cpunum() <= 0 || !os::pagesize() ||
        os::exepath().empty() || os::exename().empty() || os::exedir().empty() ||
        os::cwd().empty()) return 1;

    const char* key = "COOST_EXAMPLE_STAGE";
    const auto old = os::env(key);
    if (!os::env(key, "demo")) return 1;
    const bool changed = os::env(key) == "demo";
    if (!os::env(key, old.empty() ? nullptr : old.c_str()) ||
        os::env(key) != old || !changed) return 1;

    const auto previous = os::signal(SIGTERM, on_signal);
    if (previous == SIG_ERR) return 1;
    const int result = std::raise(SIGTERM);
    if (os::signal(SIGTERM, previous) == SIG_ERR || result || received != SIGTERM) return 1;
    co::println("environment restored, SIGTERM handled");
    // On Windows the return value only reports whether the shell ran.
    return os::system("echo coost-local-command") ? 0 : 1;
}
