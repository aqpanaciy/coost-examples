#include "co/defer.h"
#include "co/fs.h"
#include "co/path.h"
#include "co/print.h"
#include "co/rand.h"

#include <filesystem>
#include <string_view>
#ifdef _WIN32
#include <windows.h>
#endif

bool exercise(const co::string& dir, bool link) {
    const auto source = path::join(dir, path::clean("./draft/../sample.bin"));
    const auto target = path::join(dir, "saved.bin");
    const auto alias = path::join(dir, "alias.bin");
    if (path::base(source) != "sample.bin") return false;

    const co::string data("a\0b", 3);
    fs::file file;
    if (!file.open(source, 'w')) return false;
    defer(fs::rm(source));
    defer(fs::rm(target));
    defer(fs::rm(alias));
    defer(file.close());
    if (file.write(data) != data.size()) return false;
    file.close();
    if (!fs::mv(source, target) || fs::exists(source)) return false;
    co::println(target, " bytes=", fs::fsize(target), " modified=", fs::mtime(target));
    if (fs::fsize(target) != 3 || fs::mtime(target) <= 0) return false;

    if (link && !fs::symlink(target, alias)) {
#ifdef _WIN32
        const auto error = GetLastError();
        if (error == ERROR_PRIVILEGE_NOT_HELD || error == ERROR_NOT_SUPPORTED) {
            co::println("SKIP symlink, Windows error ", error);
            return true;
        }
#endif
        return false;
    }
    if (!file.open(link ? alias : target, 'r') || file.read(4) != data) return false;
    co::println(link ? "symlink read verified" : "binary read verified");
    return true;
}

int main(int argc, char** argv) {
    const bool link = argc == 2 && std::string_view(argv[1]) == "--symlink";
    if (argc > 1 && !link) return 2;
    const auto temp = std::filesystem::temp_directory_path().generic_u8string();
    const auto dir = path::join(temp.c_str(), co::string("coost-") + co::randstr(16));
    if (!fs::mkdir(dir)) return 1;
    bool ok;
    {
        defer(fs::rm(dir));
        ok = fs::isdir(dir) && exercise(dir, link);
    }
    co::println("cleanup=", !fs::exists(dir));
    return ok && !fs::exists(dir) ? 0 : 1;
}
