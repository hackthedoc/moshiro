set_project("Moshiro")
set_version("0.1.0")

if is_host("windows") then
    set_defaultplat("mingw")
    set_defaultarchs("x86_64")
end

set_languages("c++23")
set_warnings("all", "extra")

set_allowedmodes("debug", "release")
set_defaultmode("debug")

add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {
    outputdir = "."
})

option("assertions")
    set_default("auto")
    set_values("auto", "on", "off")
    set_showmenu(true)
    set_description("Configure internal compiler assertions")
option_end()

local assertions = get_config("assertions") or "auto"

if assertions == "on" or (assertions == "auto" and is_mode("debug")) then
    add_defines("MOSHIRO_ENABLE_ASSERTS=1")
else
    add_defines("MOSHIRO_ENABLE_ASSERTS=0")
end

includes("compiler")
includes("tools/moshc")
includes("tests")
