target("Moshiro")
    set_kind("static")

    add_includedirs("include", { public = true })

    add_headerfiles("include/(Moshiro/**.hpp)")
    add_headerfiles("include/(Moshiro/**.def)")

    add_files("src/**.cpp")
target_end()
