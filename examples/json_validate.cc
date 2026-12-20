#include "utility_io.h"
#include "co/flag.h"
#include "co/json.h"

DEF_string(input, "examples/data/job.json", "A job object or a nonempty array of jobs");

static int validate(const json::any& job, const co::string& path) {
    if (!job.is_object()) {
        co::println(path, ": expected object");
        return 1;
    }

    // Visit fields in schema order, regardless of the input key order.
    int errors = 0;
    auto error = [&](const char* key, const char* message) {
        co::println(path, ".", key, ": ", message);
        ++errors;
    };
    const auto& name = job.get("name");
    if (!job.has_member("name")) error("name", "required");
    else if (!name.is_string() || name.string_size() == 0) error("name", "expected nonempty string");

    const auto& retries = job.get("retries");
    if (!job.has_member("retries")) error("retries", "required");
    else if (!retries.is_int()) error("retries", "expected integer");
    else if (retries.as_int64() < 0 || retries.as_int64() > 10) error("retries", "expected 0..10");

    if (!job.has_member("enabled")) error("enabled", "required");
    else if (!job.get("enabled").is_bool()) error("enabled", "expected boolean");
    if (job.has_member("note") && !job.get("note").is_string()) error("note", "expected string");
    return errors;
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    co::string text;
    const int status = utility::read_text(FLG_input, text);
    if (status != 0) return status;
    json::any doc;
    if (!doc.parse_from(text)) {
        co::println("$: invalid JSON");
        return 2;
    }

    int errors = 0;
    if (doc.is_array()) {
        if (doc.array_size() == 0) {
            co::println("$: expected at least one job");
            return 2;
        }
        for (uint32 i = 0; i < doc.array_size(); ++i) {
            errors += validate(doc.get(i), co::string("$[") + co::to_string(i) + "]");
        }
    } else {
        errors = validate(doc, "$");
    }
    co::println("jobs=", doc.is_array() ? doc.array_size() : 1, " errors=", errors);
    return errors == 0 ? 0 : 2;
}
