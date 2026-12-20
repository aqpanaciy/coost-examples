set_project("coost-examples")
set_languages("c++17")

local coost = "../coost"
add_includedirs(path.join(coost, "include"))

if is_plat("windows") then
    add_cxflags("/utf-8", "/EHsc")
elseif is_plat("mingw") then
    add_defines("_WIN32_WINNT=0x0600")
end

includes(path.join(coost, "src", "xmake.lua"))
includes(path.join(coost, "gen", "xmake.lua"))

local generated = path.join(get_config("builddir") or get_config("buildir") or "build", "generated")
target("generate_messages")
    set_kind("phony")
    set_policy("build.fence", true)
    set_default(false)
    add_deps("gen")
    on_build(function (target)
        import("core.base.option")
        local generator = path.absolute(target:dep("gen"):targetfile())
        local schema = path.absolute("examples/data/messages.proto")
        local header = path.join(generated, "messages.h")
        if not os.isfile(header) or os.mtime(header) < os.mtime(schema)
            or os.mtime(header) < os.mtime(generator) or option.get("rebuild") then
            os.mkdir(generated)
            os.tryrm(header)
            os.vrunv(generator, {schema}, {curdir = generated})
            assert(os.isfile(header), "coost gen did not produce messages.h")
        end
    end)
target_end()

local examples = {
    "hello_coost",
    "flags_config",
    "config_reload",
    "cli_skeleton",
    "checksum_manifest",
    "csv_to_json",
    "json_validate",
    "strings_and_numbers",
    "text_parsing",
    "json_roundtrip",
    "json_inspect",
    "logging",
    "log_sink",
    "crash_report",
    "coroutines_basic",
    "coroutines_sync",
    "coroutines_advanced",
    "worker_pool",
    "resource_pool",
    "coroutine_timeout",
    "coroutines_sleep",
    "coroutines_scale",
    "threads_and_atomics",
    "timers_and_jobs",
    "socket_tcp",
    "tcp_echo",
    "tcp_lifecycle",
    "retry_backoff",
    "binary_protocol",
    "udp_echo",
    "rpc_manual",
    "rpc_multi_service",
    "rpc_timeout",
    "rpc_generated",
    "json_struct",
    "files_and_paths",
    "fs_deep_dive",
    "system_info",
    "encoding_and_hashes",
    "hash_streaming",
    "random_values",
    "memory_and_containers",
    "unitest_example",
    "unitest_async",
    "benchmark_example",
    "json_service",
    "metrics_service"
}

for _, example in ipairs(examples) do
    target(example)
        set_kind("binary")
        add_deps("libco")
        if example == "rpc_generated" or example == "json_struct" then
            add_deps("generate_messages")
            add_includedirs(generated)
        end
        add_files(path.join("examples", example .. ".cc"))
        set_rundir("$(projectdir)")
    target_end()
end
