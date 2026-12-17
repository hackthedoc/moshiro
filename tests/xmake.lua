target("moshiro-test")
    set_kind("binary")
    set_default(false)

    add_deps("Moshiro")
    add_packages("doctest")

    add_includedirs("../vendors")
    add_files("Unit/**.cpp")

    add_tests("unit")
target_end()
