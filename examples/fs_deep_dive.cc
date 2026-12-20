#include "co/defer.h"
#include "co/fs.h"
#include "co/path.h"
#include "co/print.h"
#include "co/rand.h"

#include <algorithm>
#include <filesystem>
#include <string_view>

static bool check_modes(const co::string& name) {
    fs::file file(name, 'w');
    if (!file || file.write("obsolete", 8) != 8) return false;
    if (!file.open(name, 'w') || file.write("abcd", 4) != 4) return false;
    if (!file.open(name, 'a') || file.write("ef", 2) != 2) return false;
    if (!file.open(name, 'r') || file.read(10) != "abcdef") return false;

    // Modify the middle without truncating the tail.
    if (!file.open(name, 'm') || !file.seek(2) || file.write("XY", 2) != 2) return false;
    if (!file.open(name, '+') || file.read(4) != "abXY") return false;
    if (!file.seek(-1, fs::file::seek_end) || file.write("!", 1) != 1) return false;
    if (!file.seek(1) || file.read(3) != "bXY") return false;
    co::println("partial=bXY");
    return true;
}

static bool check_entries(const co::string& root) {
    // Use separate handles because enumeration advances the directory cursor.
    co::vector<co::string> entries;
    for (const auto& name : fs::dir(root)) entries.push_back(name);
    auto all = fs::dir(root).all();
    if (entries.size() != 2 || all.size() != 2) return false;
    std::sort(entries.begin(), entries.end());
    std::sort(all.begin(), all.end());
    return entries[0] == "drafts" && entries[1] == "saved.txt" &&
           all[0] == entries[0] && all[1] == entries[1];
}

static int exercise(const co::string& root, bool missing) {
    const auto drafts = path::join(root, "drafts");
    const auto source = path::join(drafts, "note.txt");
    const auto target = path::join(root, "saved.txt");
    if (!fs::mkdir(drafts) || !check_modes(source)) return 1;
    if (!fs::mv(source, target) || fs::exists(source)) return 1;
    const auto parts = path::split(target);
    if (parts.first != root + "/" || parts.second != "saved.txt" ||
        path::dir(target) != root || path::ext(target) != ".txt") return 1;
    if (!check_entries(root)) return 1;
    co::println("entries=drafts,saved.txt");

    fs::file input(missing ? source : target, 'r');
    if (!input) {
        co::println("Cannot open ", missing ? "drafts/note.txt" : "saved.txt");
        return missing ? 2 : 1;
    }
    const auto data = input.read(10);
    co::println("saved.txt=", data);
    return data == "abXYe!" ? 0 : 1;
}

int main(int argc, char** argv) {
    const bool missing = argc == 2 && std::string_view(argv[1]) == "--missing";
    if (argc > 1 && !missing) {
        co::println("Usage: fs_deep_dive [--missing]");
        return 2;
    }
    const auto temp = std::filesystem::temp_directory_path().generic_u8string();
    const auto root = path::join(temp.c_str(), co::string("coost-tree-") + co::randstr(16));
    if (!fs::mkdir(root)) {
        co::println("Cannot create temporary directory");
        return 1;
    }
    int result;
    {
        defer(fs::rm(root, true));
        result = exercise(root, missing);
    }
    const bool cleaned = !fs::exists(root);
    co::println("cleanup=", cleaned);
    return cleaned ? result : 1;
}
