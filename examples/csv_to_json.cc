#include "utility_io.h"
#include "co/flag.h"
#include "co/json.h"
#include "co/rand.h"

DEF_string(input, "examples/data/jobs.csv", "Unquoted job records");
DEF_string(output, "", "New JSON file (default: a unique file under build)");
DEF_string(separator, ",", "Field separator: comma or semicolon");

static int invalid(size_t line, const char* reason) {
    co::println("Line ", line, ": ", reason);
    return 2;
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    if (FLG_separator != "," && FLG_separator != ";") return invalid(1, "unsupported separator");
    const char sep = FLG_separator[0];
    co::string text;
    const int status = utility::read_text(FLG_input, text);
    if (status != 0) return status;

    auto rows = json::array();
    const auto lines = co::split(text, '\n');
    if (lines.empty()) return invalid(1, "missing header");
    for (size_t i = 0; i < lines.size(); ++i) {
        auto line = lines[i];
        line.remove_suffix("\r");
        if (line.contains('"')) return invalid(i + 1, "quoted fields are unsupported");
        if (line.contains('\r')) return invalid(i + 1, "unexpected carriage return");
        auto fields = co::split(line, sep, 4);
        // split omits a trailing empty field. Restore it before checking width.
        if (line.ends_with(sep)) fields.emplace_back("");
        if (fields.size() != 4) return invalid(i + 1, "expected four fields");
        for (auto& field : fields) field.trim(" \t");
        if (i == 0) {
            if (fields[0] != "name" || fields[1] != "retries" ||
                fields[2] != "enabled" || fields[3] != "note") return invalid(1, "wrong header");
            continue;
        }
        if (fields[0].empty()) return invalid(i + 1, "missing name");
        int error = 0;
        const int retries = co::stoi(fields[1], &error);
        if (error || retries < 0 || retries > 10 || co::to_string(retries) != fields[1]) {
            return invalid(i + 1, "expected retries 0..10");
        }
        const bool enabled = co::stob(fields[2], &error);
        if (error) return invalid(i + 1, "invalid enabled flag");
        auto job = json::object();
        job.add_member("name", fields[0]).add_member("retries", retries)
           .add_member("enabled", enabled).add_member("note", fields[3]);
        rows.push_back(job);
    }
    if (rows.array_size() == 0) return invalid(2, "missing data");

    auto output = FLG_output;
    if (output.empty()) {
        if (!fs::isdir("build") && !fs::mkdir("build")) {
            co::println("Cannot create output directory");
            return 1;
        }
        output = co::string("build/jobs-") + co::randstr(12) + ".json";
    }
    if (fs::exists(output)) {
        co::println("Output already exists: ", output);
        return 2;
    }
    const auto encoded = rows.str();
    if (!utility::write_file(output, encoded)) return 1;
    fs::file saved(output, 'r');
    json::any copy;
    if (!saved || !copy.parse_from(saved.read(encoded.size() + 1)) ||
        copy.array_size() != rows.array_size() || copy.str() != encoded) {
        co::println("JSON read-back failed");
        return 1;
    }
    co::println("rows=", copy.array_size(), " roundtrip=true output=", output);
}
