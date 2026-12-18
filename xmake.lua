set_project("coost-examples")
set_languages("c++17")

local coost = "../coost"
add_includedirs(path.join(coost, "include"))

if is_plat("mingw") then
    add_defines("_WIN32_WINNT=0x0600")
end

includes(path.join(coost, "src", "xmake.lua"))

target("hello_coost")
    set_kind("binary")
    add_deps("libco")
    add_files("examples/hello_coost.cc")
