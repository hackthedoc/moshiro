target("moshiro-tests")
    set_kind("binary")
    set_default(false)

    add_deps("Moshiro")

    add_sysincludedirs("../vendors")
    add_files("Unit/**.cpp")

    local fixturesDir = path.join(os.scriptdir(), "Fixtures"):gsub("\\", "/")

    add_defines('MOSHIRO_FIXTURES_DIR="' .. fixturesDir .. '"')

    add_tests("unit")
target_end()
