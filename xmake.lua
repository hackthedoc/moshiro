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

includes("compiler")
includes("tools/moshc")
includes("tests")
