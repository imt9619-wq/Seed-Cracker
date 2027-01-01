add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {outputdir = "."})

add_repositories("levimc-repo https://github.com/LiteLDev/xmake-repo.git")

option("target_type")
    set_default("client")
    set_showmenu(true)
    set_values("server", "client")
option_end()

-- add_requires("levilamina x.x.x") for a specific version
-- add_requires("levilamina develop") to use develop version
-- please note that you should add bdslibrary yourself if using dev version
add_requires("levilamina", {configs = {target_type = get_config("target_type")}})
add_requires("imgui", {configs = {win32 = true, dx11 = true}})

add_requires("readerwriterqueue")
add_requires("levibuildscript")

-- 26.3 biome generation, fetched at configure time. The commit matches the
-- cubiomes sources this cracker was checked against.
package("cubiomes")
    set_homepage("https://github.com/nsyout/cubiomes")
    set_description("C library that mimics Minecraft biome generation")
    set_license("MIT")
    add_urls("https://github.com/nsyout/cubiomes.git")
    add_versions("26.3", "4c2406e0ff1d9362b035269536478bf3732a4066")

    on_install(function (package)
        io.writefile("xmake.lua", [[
            add_rules("mode.debug", "mode.release")
            set_languages("c11")
            target("cubiomes")
                set_kind("static")
                add_files("biomenoise.c", "noise.c", "layers.c", "biomes.c", "generator.c")
                add_headerfiles("*.h", "tables/*.h")
                add_includedirs(".", {public = true})
                if is_plat("windows") then
                    add_cxflags("/fp:precise")
                else
                    add_cxflags("-ffp-contract=off", "-fwrapv")
                end
        ]])
        import("package.tools.xmake").install(package)
        -- xmake flattens tables/*.h into include/. The sources include them as tables/btree263.h.
        local includedir = package:installdir("include")
        local tabledir = path.join(includedir, "tables")
        os.mkdir(tabledir)
        for _, header in ipairs(os.files(path.join(includedir, "btree*.h"))) do
            os.cp(header, tabledir)
        end
    end)

    on_test(function (package)
        assert(package:has_cfuncs("setupGenerator", {includes = "generator.h"}))
    end)
package_end()

add_requires("cubiomes 26.3")

-- Official xmake-repo OpenCL packages are too old for CL/opencl.hpp on this
-- toolchain. Fetch the Khronos sources that match the 2026.05.29 headers.
add_requires("opencl-headers v2026.05.29")

package("opencl-clhpp")
    set_kind("library", {headeronly = true})
    set_homepage("https://github.com/KhronosGroup/OpenCL-CLHPP")
    set_description("Khronos OpenCL C++ bindings")
    set_license("Apache-2.0")
    add_urls("https://github.com/KhronosGroup/OpenCL-CLHPP.git")
    add_versions("2026.05.29", "5661a0efc215b1e05d3b90315c64f670101fdbde")
    add_deps("opencl-headers")

    on_install(function (package)
        local includedir = path.join(package:installdir(), "include", "CL")
        os.mkdir(includedir)
        os.cp("include/CL/*.hpp", includedir)
    end)

    on_test(function (package)
        assert(os.isfile(path.join(package:installdir(), "include", "CL", "opencl.hpp")))
    end)
package_end()

package("opencl-icd-loader")
    set_homepage("https://github.com/KhronosGroup/OpenCL-ICD-Loader")
    set_description("Khronos OpenCL ICD loader")
    set_license("Apache-2.0")
    add_urls("https://github.com/KhronosGroup/OpenCL-ICD-Loader.git")
    add_versions("2026.05.29", "b7bd2803acc779c03d96588e9ca9e9568a18698a")
    add_deps("cmake", "opencl-headers")

    on_install(function (package)
        local configs = {
            "-DBUILD_SHARED_LIBS=ON",
            "-DOPENCL_ICD_LOADER_BUILD_SHARED_LIBS=ON",
            "-DOPENCL_ICD_LOADER_HEADERS_DIR=" .. package:dep("opencl-headers"):installdir("include"),
            "-DENABLE_OPENCL_LAYERINFO=OFF",
            "-DOPENCL_ICD_LOADER_BUILD_TESTING=OFF"
        }
        import("package.tools.cmake").install(package, configs)
        package:add("links", "OpenCL")
    end)

    on_test(function (package)
        assert(package:has_cfuncs("clGetPlatformIDs", {includes = "CL/cl.h"}))
    end)
package_end()

add_requires("opencl-clhpp 2026.05.29", "opencl-icd-loader 2026.05.29")

if not has_config("vs_runtime") then
    set_runtimes("MD")
end

target("Levi-Seed-Cracker") -- Change this to your mod name.
    add_rules("@levibuildscript/linkrule")
    add_rules("@levibuildscript/modpacker")
    if is_plat("windows") then
        add_defines("NOMINMAX", "UNICODE", "_HAS_CXX23=1")
        set_exceptions("none") -- To avoid conflicts with /EHa.
        add_cxflags( "/EHa", "/utf-8", "/W4", "/w44265", "/w44289", "/w44296", "/w45263", "/w44738", "/w45204")
        add_cxflags(
            "/EHs",
            "-Wno-microsoft-cast",
            "-Wno-invalid-offsetof",
            "-Wno-c++2b-extensions",
            "-Wno-microsoft-include",
            "-Wno-overloaded-virtual",
            "-Wno-ignored-qualifiers",
            "-Wno-missing-field-initializers",
            "-Wno-potentially-evaluated-expression",
            "-Wno-pragma-system-header-outside-header",
            {tools = {"clang_cl"}}
        )
        set_toolchains("clang-cl")
    end
    add_packages("levilamina", "imgui", "readerwriterqueue", "cubiomes", "opencl-headers", "opencl-clhpp", "opencl-icd-loader")
    add_syslinks("d3d11", "d3d12", "dxgi", "dxguid", "d3dcompiler", "user32", "ole32")
    add_includedirs("src/mod/seed-cracker/seed-search")
    local function embed_kernel(target)
        local kernel = io.readfile(path.join(os.projectdir(), "src/mod/seed-cracker/seed-search/kernel/MT19937.cl"))
        if kernel:find(")KERNEL\"", 1, true) then
            raise("MT19937.cl contains the raw-string terminator")
        end
        -- Keep the generated header next to Host.cpp so the IDE can resolve KERNEL_SOURCE.
        io.writefile(path.join(os.projectdir(), "src/mod/seed-cracker/seed-search/kernel_source.h"), table.concat({
            "#pragma once",
            "inline constexpr char KERNEL_SOURCE[] = R\"KERNEL(",
            kernel,
            ")KERNEL\";",
            ""
        }, "\n"))
    end
    on_config(embed_kernel)
    before_build(embed_kernel)
    add_includedirs("src/mod/seed-cracker")
    set_kind("shared")
    set_languages("c++20")
    set_symbols("debug")
    add_headerfiles("src/**.h")
    add_files("src/**.cpp")
    add_includedirs("src")
    if is_config("target_type", "server") then
    --  add_includedirs("src-server")
    --  add_files("src-server/**.cpp")
    else
    --  add_includedirs("src-client")
    --  add_files("src-client/**.cpp")
    end
