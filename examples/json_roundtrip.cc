#include "co/fs.h"
#include "co/json.h"
#include "co/print.h"

#include <utility>

int main(int argc, char** argv) {
    if (argc > 2) {
        co::println("Usage: json_roundtrip [input.json]");
        return 2;
    }
    const char* path = argc == 2 ? argv[1] : "examples/data/job.json";
    fs::file input(path, 'r');
    if (!input) {
        co::println("Cannot open JSON file: ", path);
        return 2;
    }

    json::any job;
    const auto size = input.size();
    if (size < 0) {
        co::println("Cannot read JSON file: ", path);
        return 2;
    }
    const auto source = input.read(static_cast<size_t>(size));
    if (source.size() != static_cast<size_t>(size)) {
        co::println("Cannot read JSON file: ", path);
        return 2;
    }
    if (!job.parse_from(source)) {
        co::println("Invalid JSON: ", path);
        return 2;
    }
    if (!job.is_object()) {
        co::println("Expected a JSON object");
        return 2;
    }
    if (!job.has_member("name")) {
        co::println("Missing field: name");
        return 2;
    }
    if (!job.get("name").is_string() || !job.get("retries").is_int()) {
        co::println("Expected a string name and an integer retries");
        return 2;
    }

    const auto name = job.get("name").as_string();
    const auto retries = job.get("retries").as_int64();
    job["enabled"] = true;
    auto tags = json::array();
    tags.push_back("local").push_back("demo");
    auto metadata = json::object();
    metadata.add_member("tags", std::move(tags));
    job["metadata"] = std::move(metadata);

    const auto serialized = job.str();
    const auto copy = json::parse(serialized);
    if (copy.get("name") != name || copy.get("retries") != retries ||
        copy.get("enabled") != true || copy.get("metadata", "tags").array_size() != 2 ||
        copy.get("metadata", "tags", 0) != "local" || copy.get("metadata", "tags", 1) != "demo") {
        co::println("JSON round-trip changed the expected values");
        return 1;
    }
    co::println(serialized);
    co::println("JSON round-trip verified");
}
