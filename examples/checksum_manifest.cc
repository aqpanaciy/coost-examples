#include "utility_io.h"
#include "co/defer.h"
#include "co/flag.h"
#include "co/json.h"
#include "co/md5.h"
#include "co/path.h"
#include "co/rand.h"
#include "co/sha256.h"

#include <algorithm>
#include <vector>

DEF_string(scenario, "clean", "Sample tree after writing the manifest: clean, changed or missing");

static co::string hex_bytes(const uint8* bytes, size_t count) {
    constexpr char digits[] = "0123456789abcdef";
    co::string hex;
    for (size_t i = 0; i < count; ++i) {
        hex += digits[bytes[i] >> 4];
        hex += digits[bytes[i] & 15];
    }
    return hex;
}

static bool hash_file(const co::string& path, json::any& entry) {
    fs::file file(path, 'r');
    if (!file) return false;
    co::md5_ctx_t md5;
    co::sha256_ctx_t sha;
    co::md5_init(&md5);
    co::sha256_init(&sha);
    char buffer[64];
    int64 total = 0;
    while (const size_t n = file.read(buffer, sizeof(buffer))) {
        co::md5_update(&md5, buffer, n);
        co::sha256_update(&sha, buffer, n);
        total += n;
    }
    if (total != file.size()) return false;
    uint8 a[16], b[32];
    co::md5_final(&md5, a);
    co::sha256_final(&sha, b);
    entry.add_member("md5", hex_bytes(a, sizeof(a)));
    entry.add_member("sha256", hex_bytes(b, sizeof(b)));
    return true;
}

// Only walk the private tree created below. Store paths relative to its root.
static void collect(const co::string& root, const co::string& prefix, std::vector<co::string>& paths) {
    for (const auto& name : fs::dir(path::join(root, prefix))) {
        const auto relative = prefix + name;
        if (relative == "manifest.json") continue;
        if (fs::isdir(path::join(root, relative))) collect(root, relative + "/", paths);
        else paths.push_back(relative);
    }
}

static bool snapshot(const co::string& root, json::any& entries) {
    std::vector<co::string> paths;
    collect(root, "", paths);
    std::sort(paths.begin(), paths.end());
    for (const auto& relative : paths) {
        auto entry = json::object();
        entry.add_member("path", relative);
        if (!hash_file(path::join(root, relative), entry)) return false;
        entries.push_back(entry);
    }
    return true;
}

static int exercise(const co::string& root) {
    const auto binary = path::join(root, "data/payload.bin");
    const auto manifest = path::join(root, "manifest.json");
    co::string bytes(130, 'x');
    bytes[64] = '\0';
    if (!fs::mkdir(path::join(root, "data")) ||
        !utility::write_file(path::join(root, "z.txt"), "last\n") ||
        !utility::write_file(binary, bytes) ||
        !utility::write_file(path::join(root, "a.txt"), "")) return 1;

    auto entries = json::array();
    if (!snapshot(root, entries) || entries.array_size() != 3 ||
        entries.get(0, "path") != "a.txt" || entries.get(1, "path") != "data/payload.bin" ||
        entries.get(2, "path") != "z.txt" || entries.get(1, "md5") != co::md5sum(bytes) ||
        entries.get(1, "sha256") != co::sha256sum(bytes)) return 1;

    const auto encoded = entries.str();
    if (!utility::write_file(manifest, encoded)) return 1;
    fs::file saved(manifest, 'r');
    json::any expected;
    if (!saved || !expected.parse_from(saved.read(encoded.size() + 1)) || expected.str() != encoded) return 1;
    co::println(encoded);

    if (FLG_scenario == "changed") {
        bytes[129] = 'y';
        if (!utility::write_file(binary, bytes)) return 1;
    } else if (FLG_scenario == "missing" && !fs::rm(binary)) {
        return 1;
    }

    auto actual = json::array();
    if (!snapshot(root, actual)) return 1;
    for (const auto& item : expected) {
        const auto name = item.get("path").as_string();
        if (!fs::exists(path::join(root, name))) {
            co::println("Missing: ", name);
            return 2;
        }
    }
    if (actual.array_size() != expected.array_size()) return 1;
    for (uint32 i = 0; i < expected.array_size(); ++i) {
        if (actual.get(i).str() != expected.get(i).str()) {
            co::println("Changed: ", expected.get(i, "path").as_string());
            return 2;
        }
    }
    co::println("files=3 manifest_verified=true");
    return 0;
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    if (FLG_scenario != "clean" && FLG_scenario != "changed" && FLG_scenario != "missing") {
        co::println("Use --scenario=clean|changed|missing");
        return 2;
    }
    const auto root = co::string("build/manifest-") + co::randstr(16);
    if (!fs::mkdir(root, true)) return 1;
    int status;
    {
        defer(fs::rm(root, true));
        status = exercise(root);
    }
    const bool cleaned = !fs::exists(root);
    co::println("cleanup=", cleaned);
    if (status == 1) co::println("Manifest creation or verification failed");
    return cleaned ? status : 1;
}
