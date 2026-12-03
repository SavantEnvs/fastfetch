# Additive wrapper project: pulls in upstream's CMakeLists as a subdirectory so the fuzz harnesses
# link the real `libfastfetch` OBJECT library with exactly upstream's compile definitions.
cmake_minimum_required(VERSION 3.21.0)
project(fastfetch_mayhem LANGUAGES C)
set(CMAKE_C_STANDARD 23) # as upstream (CMakeLists.txt), for the harness and main TUs

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. fastfetch)

set(FF_ENGINE_FLAGS "-fsanitize=fuzzer" CACHE STRING "link flags for the libFuzzer binaries")
set(FF_STANDALONE_MAIN "" CACHE FILEPATH "run-once driver source for the -standalone reproducers")
set(FF_LSAN_OFF "${CMAKE_CURRENT_SOURCE_DIR}/lsan_off.c" CACHE FILEPATH "TU defining __lsan_is_turned_off")
set(FF_HARNESSES fuzz_http fuzz_format fuzz_edid fuzz_pciids fuzz_properties fuzz_elf)

foreach(h ${FF_HARNESSES})
    add_executable(${h} ${CMAKE_CURRENT_SOURCE_DIR}/${h}.c ${FF_LSAN_OFF})
    target_link_libraries(${h} PRIVATE libfastfetch)
    separate_arguments(FF_ENGINE_LIST UNIX_COMMAND "${FF_ENGINE_FLAGS}")
    target_link_options(${h} PRIVATE ${FF_ENGINE_LIST})
    if(FF_STANDALONE_MAIN)
        add_executable(${h}-standalone ${CMAKE_CURRENT_SOURCE_DIR}/${h}.c ${FF_LSAN_OFF} ${FF_STANDALONE_MAIN})
        target_link_libraries(${h}-standalone PRIVATE libfastfetch)
    endif()
endforeach()

# The config/CLI target: upstream's own main (src/fastfetch.c) plus a shim that makes process
# spawning fail, so a fuzzed config cannot run shell commands (command logos, `command` module).
add_executable(fastfetch-mayhem ${CMAKE_CURRENT_SOURCE_DIR}/../../src/fastfetch.c
    ${CMAKE_CURRENT_SOURCE_DIR}/nospawn.c ${FF_LSAN_OFF})
target_compile_definitions(fastfetch-mayhem PRIVATE FASTFETCH_TARGET_BINARY_NAME=fastfetch)
target_link_libraries(fastfetch-mayhem PRIVATE libfastfetch)

# The command-line target: upstream's main renamed, driven by argv_main.c (one argument per line).
add_executable(fastfetch-argv ${CMAKE_CURRENT_SOURCE_DIR}/fastfetch_main_renamed.c
    ${CMAKE_CURRENT_SOURCE_DIR}/argv_main.c ${CMAKE_CURRENT_SOURCE_DIR}/nospawn.c ${FF_LSAN_OFF})
target_compile_definitions(fastfetch-argv PRIVATE FASTFETCH_TARGET_BINARY_NAME=fastfetch)
target_link_libraries(fastfetch-argv PRIVATE libfastfetch)

# The config target: upstream's main renamed, driven by config_main.c, which passes the input to
# `-c` under a ".jsonc" name whatever the fuzzer called it.
add_executable(fastfetch-config ${CMAKE_CURRENT_SOURCE_DIR}/fastfetch_main_renamed.c
    ${CMAKE_CURRENT_SOURCE_DIR}/config_main.c ${CMAKE_CURRENT_SOURCE_DIR}/nospawn.c ${FF_LSAN_OFF})
target_compile_definitions(fastfetch-config PRIVATE FASTFETCH_TARGET_BINARY_NAME=fastfetch)
target_link_libraries(fastfetch-config PRIVATE libfastfetch)
