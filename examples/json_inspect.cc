#include "co/json.h"
#include "co/print.h"

#include <string>
#include <string_view>

static bool check_embedded_zero() {
    const auto value = json::parse(R"("A\u0000B")");
    // A C string ends at the first zero. Use explicit lengths for all three bytes.
    const co::string bytes("A\0B", 3);
    const std::string text("A\0B", 3);
    const bool full = value.is_string() && value.string_size() == 3 &&
                      value.as_string() == bytes && value == bytes && value == text;
    const bool prefix = value == "A" || value == co::string("A") || value == std::string("A");
    const bool different = value != co::string("A\0C", 3) && value != std::string("A\0C", 3);
    co::println("full match=", full, " prefix match=", prefix, " suffix differs=", different);
    return full && !prefix && different;
}

static bool inspect(const json::any& job) {
    if (!job.is_object() || job.object_size() != 3) return false;
    for (auto it = job.begin(); it != job.end(); ++it) {
        const std::string_view key(it.key());
        const auto& value = it.value();
        if (key == "name") {
            if (!value.is_string() || value != "build") return false;
        } else if (key == "enabled") {
            if (!value.is_bool() || value != true) return false;
        } else if (key == "meta") {
            if (!value.is_object() || value.object_size() != 1) return false;
        } else {
            return false;
        }
    }
    const auto& ids = job.get("meta", "ids");
    return job.has_member("name") && job.has_member("enabled") &&
           ids.is_array() && ids.array_size() == 2 &&
           ids.get(0).is_int() && ids.get(0) == 7 && ids.get(1) == 9;
}

static bool check_debug_output() {
    const json::any short_value(co::string(512, 'x'));
    const json::any long_value(co::string(513, 'x'));
    const auto full = short_value.dbg();
    const auto preview = long_value.dbg();
    co::println("dbg(512) bytes=", full.size(), " dbg(513)=", preview);
    // The pinned revision keeps the first 32 bytes and adds three dots.
    return full == short_value.str() && full.size() == 514 &&
           preview == "\"xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx...\"" &&
           long_value.str().size() == 515;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--embedded-zero") {
        return check_embedded_zero() ? 0 : 1;
    }
    const bool malformed = argc == 2 && std::string_view(argv[1]) == "--invalid";
    if (argc > 1 && !malformed) {
        co::println("Usage: json_inspect [--embedded-zero | --invalid]");
        return 2;
    }
    json::any job;
    if (!job.parse_from(malformed ? R"({"name":)" :
                        R"({"name":"build","enabled":true,"meta":{"ids":[7,9]}})")) {
        co::println("Invalid JSON: incomplete object");
        return 2;
    }

    // Compare typed fields, including array order, independently of whitespace.
    const auto compact = job.str();
    const auto pretty = job.pretty();
    if (!inspect(job) || !inspect(json::parse(compact)) || !inspect(json::parse(pretty))) {
        co::println("Unexpected job fields");
        return 1;
    }
    co::println("compact and pretty verified: ", compact);
    if (!check_debug_output()) return 1;

    auto removed = json::parse("[1,2,3,4]");
    auto erased = json::parse("[1,2,3,4]");
    removed.remove(1);
    erased.erase(1);
    co::println("remove=", removed.str(), " erase=", erased.str());
    return removed.str() == "[1,4,3]" && erased.str() == "[1,3,4]" ? 0 : 1;
}
