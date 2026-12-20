#pragma once

#include "co/fs.h"
#include "co/print.h"

namespace utility {

// Keep the text examples small enough to read and parse in memory.
inline int read_text(const co::string& path, co::string& text) {
    fs::file file(path, 'r');
    if (!file) {
        co::println("Cannot open input: ", path);
        return 2;
    }
    const auto size = file.size();
    if (size > 1024 * 1024) {
        co::println("Input exceeds 1 MiB: ", path);
        return 2;
    }
    if (size >= 0) text = file.read(static_cast<size_t>(size));
    if (size < 0 || text.size() != static_cast<size_t>(size)) {
        co::println("Cannot read input: ", path);
        return 1;
    }
    if (text.contains('\0')) {
        co::println("Unexpected zero byte: ", path);
        return 2;
    }
    return 0;
}

inline bool write_file(const co::string& path, const co::string& data) {
    fs::file file(path, 'w');
    if (file && file.write(data) == data.size()) return true;
    co::println("Cannot write file: ", path);
    return false;
}

} // namespace utility
