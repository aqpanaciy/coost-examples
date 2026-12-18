#include "co/path.h"
#include "co/unitest.h"

DEF_bool(demo_failure, false, "Report one intentional failure in the paths group");

DEF_test(paths) {
    DEF_case(normalize);
    EXPECT_EQ(path::clean("logs/../data"), "data");

    DEF_case(extension);
    const auto ext = path::ext("job.json");
    EXPECT_EQ(ext, ".json");
    if (FLG_demo_failure) {
        DEF_case(wrong_extension);
        EXPECT_EQ(ext, ".txt");
    }
}

DEF_test(strings) {
    DEF_case(embedded_zero);
    const co::string bytes("a\0b", 3);
    EXPECT_EQ(bytes.size(), 3u);
    EXPECT(bytes[1] == '\0');
}

int main(int argc, char** argv) {
    flag::parse(argc, argv);
    return co::run_unitests();
}
