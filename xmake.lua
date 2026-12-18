set_project("coost-examples")
set_languages("c++17")

local coost = "../coost"
add_includedirs(path.join(coost, "include"))

if is_plat("mingw") then
    add_defines("_WIN32_WINNT=0x0600")
end

includes(path.join(coost, "src", "xmake.lua"))

local examples = {
    "hello_coost",
    "flags_config",
    "strings_and_numbers",
    "json_roundtrip",
    "logging",
    "crash_report"
}

for _, example in ipairs(examples) do
    target(example)
        set_kind("binary")
        add_deps("libco")
        add_files(path.join("examples", example .. ".cc"))
        set_rundir("$(projectdir)")
    target_end()
end
