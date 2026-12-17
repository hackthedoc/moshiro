 target("moshc")
    set_kind("binary")
    set_default(true)

    add_deps("Moshiro")

    add_files("src/**.cpp")
target_end()
  