# Project-wide compile options. This is the only place where the C++ standard
# is declared; every target links mm6r::options.
add_library(mm6r_options INTERFACE)
add_library(mm6r::options ALIAS mm6r_options)

target_compile_features(mm6r_options INTERFACE cxx_std_20)

if(MSVC)
    target_compile_options(mm6r_options INTERFACE /W4 $<$<BOOL:${MM6R_WARNINGS_AS_ERRORS}>:/WX> /permissive- /utf-8 /Zc:__cplusplus)
    target_compile_definitions(mm6r_options INTERFACE NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    target_compile_options(mm6r_options INTERFACE -Wall -Wextra -Wpedantic
                                                 $<$<BOOL:${MM6R_WARNINGS_AS_ERRORS}>:-Werror>)
    # No a * b + c rounded once where the processor can (ARM, not x86-64's
    # baseline): the simulation is the same on every platform.
    target_compile_options(mm6r_options INTERFACE -ffp-contract=off)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # Only the libraries that are called: SDL and bgfx load X11, Vulkan and
    # OpenGL at run time. Debian's linker does so of itself, Fedora's does not.
    target_link_options(mm6r_options INTERFACE LINKER:--as-needed)
endif()

# mm6r_add_module(<name> [SOURCES ...] [DEPS ...])
# Creates target mm6r_<name> with alias mm6r::<name>. Public headers live in
# src/<name>/include/mm6r/<name>/. A module without sources yet is an
# INTERFACE library, so stubs carry their dependency graph without empty
# translation units.
function(mm6r_add_module name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;DEPS")
    set(target mm6r_${name})
    if(arg_SOURCES)
        add_library(${target} STATIC ${arg_SOURCES})
        set(scope PUBLIC)
    else()
        add_library(${target} INTERFACE)
        set(scope INTERFACE)
    endif()
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_include_directories(${target} ${scope} ${CMAKE_CURRENT_SOURCE_DIR}/include)
    endif()
    target_link_libraries(${target} ${scope} mm6r::options ${arg_DEPS})
    add_library(mm6r::${name} ALIAS ${target})
endfunction()

# Dependency order matters: a module is added after everything it depends on.
add_subdirectory(core)
add_subdirectory(data)
add_subdirectory(rules)
add_subdirectory(assets)
add_subdirectory(game)
add_subdirectory(platform)
add_subdirectory(render)
add_subdirectory(audio)
add_subdirectory(ui)
add_subdirectory(app)
