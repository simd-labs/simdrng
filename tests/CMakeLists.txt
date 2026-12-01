cpmaddpackage(
        NAME Catch2
        GITHUB_REPOSITORY catchorg/Catch2
        VERSION 3.15.2
        GIT_SHALLOW YES
        GIT_PROGRESS YES
        EXCLUDE_FROM_ALL YES
        SYSTEM
)

#Google Benchmark.Linux builds enable libpfm for hardware counters
#(IPC / cache - miss / branch - miss) to match the columns we previously
#surfaced via nanobench.
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    #Detect libpfm4(header +.so).When both are present, enable hardware
    #counters in Google Benchmark; otherwise fall back silently so local
    #builds without libpfm4 - dev still work.
    find_path(PFM_INCLUDE_DIR perfmon/pfmlib.h)
    find_library(PFM_LIBRARY pfm)
    if(PFM_INCLUDE_DIR AND PFM_LIBRARY)
        set(BENCHMARK_ENABLE_LIBPFM ON CACHE BOOL "" FORCE)
        message(
            STATUS
            "libpfm4 found; Google Benchmark hardware counters enabled"
        )
    else()
        message(
            STATUS
            "libpfm4 not found; hardware counters disabled (install libpfm4-dev)"
        )
    endif()
endif()

cpmaddpackage(
        NAME benchmark
        GITHUB_REPOSITORY google/benchmark
        VERSION 1.9.5
        GIT_SHALLOW YES
        GIT_PROGRESS YES
        EXCLUDE_FROM_ALL YES
        SYSTEM
)
list(APPEND CMAKE_MODULE_PATH ${Catch2_SOURCE_DIR}/contrib)

enable_language(C)

#-- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -
#Reference generators from https: // prng.di.unimi.it/ (public domain / CC0).
#Used by the SplitMix / Xoshiro tests and benchmarks as a ground - truth oracle.
#
#Cache them in the CPM source cache when one is configured(so CI restores
#them alongside xsimd / poet / Catch2 / ...), else in a stable build - tree dir.The
#download is STATUS - checked with a short retry and is a HARD ERROR on failure:
#a silent empty include previously surfaced as `s`/`next` undeclared in the
#benchmark build.ChaCha uses Monocypher
#(fetched via CPM below), not a downloaded reference.
#-- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -
if(DEFINED ENV{CPM_SOURCE_CACHE})
    set(TEST_INCLUDE_DIR "$ENV{CPM_SOURCE_CACHE}/simdrng-reference")
else()
    set(TEST_INCLUDE_DIR "${CMAKE_BINARY_DIR}/_refcache")
endif()
file(MAKE_DIRECTORY ${TEST_INCLUDE_DIR})

function(simdrng_fetch_reference url dest)
    if(EXISTS "${dest}")
        return()
    endif()
    set(_msg "no attempt made")
    foreach(attempt RANGE 1 3)
        file(DOWNLOAD "${url}" "${dest}" STATUS _st TLS_VERIFY ON)
        list(GET _st 0 _code)
        list(GET _st 1 _msg)
        if(_code EQUAL 0)
            return()
        endif()
        message(
            STATUS
            "Reference download attempt ${attempt}/3 for ${url} failed: ${_msg}"
        )
        file(REMOVE "${dest}")
    endforeach()
    message(
        FATAL_ERROR
        "Failed to download reference file ${url} after 3 attempts: ${_msg}"
    )
endfunction()

simdrng_fetch_reference(https://prng.di.unimi.it/splitmix64.c ${TEST_INCLUDE_DIR}/splitmix64.c)
simdrng_fetch_reference(https://prng.di.unimi.it/xoshiro256plusplus.c ${TEST_INCLUDE_DIR}/xoshiro256plusplus.c)
#xoshiro256plusplus.c #includes "f2x.c"(Vigna's F2[x] polynomial-jump reference).
simdrng_fetch_reference(https://prng.di.unimi.it/f2x.c ${TEST_INCLUDE_DIR}/f2x.c)
#Vigna's MWC64X/32 reference (multiply-with-carry, 32-bit output; testMWC64X32 oracle).
simdrng_fetch_reference(https://prng.di.unimi.it/MWC64X_32.c ${TEST_INCLUDE_DIR}/MWC64X_32.c)
# MWC64X_32.c #includes "mp.c" (Vigna's minimal modular-arithmetic library).
simdrng_fetch_reference(https://prng.di.unimi.it/mp.c ${TEST_INCLUDE_DIR}/mp.c)

#Use Monocypher for ChaCha20(fetched via CPM)
cpmaddpackage(
    NAME monocypher
    GITHUB_REPOSITORY LoupVaillant/Monocypher
    GIT_TAG master
    GIT_SHALLOW YES
    GIT_PROGRESS YES
    EXCLUDE_FROM_ALL YES
)
if(NOT TARGET monocypher)
    add_library(monocypher STATIC ${monocypher_SOURCE_DIR}/src/monocypher.c)
    target_include_directories(monocypher PUBLIC ${monocypher_SOURCE_DIR}/src)
    set_target_properties(monocypher PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

include(CTest)
enable_testing()

#Scalar tests build with or without xsimd.
add_executable(testSplitMix splitmix_tests.cpp)
target_link_libraries(testSplitMix PRIVATE simdrng Catch2::Catch2WithMain)
target_include_directories(testSplitMix SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
add_test(NAME testSplitMix COMMAND testSplitMix)

add_executable(testBitHelpers test_bit_helpers.cpp)
target_link_libraries(testBitHelpers PRIVATE simdrng Catch2::Catch2WithMain)
target_include_directories(testBitHelpers SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
add_test(NAME testBitHelpers COMMAND testBitHelpers)

add_executable(testXoshiro test_xoshiro.cpp)
target_link_libraries(testXoshiro PRIVATE simdrng Catch2::Catch2WithMain)
target_include_directories(testXoshiro SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
add_test(NAME testXoshiro COMMAND testXoshiro)

add_executable(testMWC64X32 test_mwc64x32.cpp)
target_link_libraries(testMWC64X32 PRIVATE simdrng Catch2::Catch2WithMain)
target_include_directories(testMWC64X32 SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
add_test(NAME testMWC64X32 COMMAND testMWC64X32)

#Same source, forced onto the no - __int128 u128 shim so the MSVC fallback
#path is compiled and exercised on every host.
add_executable(testMWC64X32Shim test_mwc64x32.cpp)
target_compile_definitions(testMWC64X32Shim PRIVATE SIMDRNG_TEST_U128_SHIM)
target_link_libraries(testMWC64X32Shim PRIVATE simdrng Catch2::Catch2WithMain)
target_include_directories(testMWC64X32Shim SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
add_test(NAME testMWC64X32Shim COMMAND testMWC64X32Shim)
add_executable(testMWC64X32Mulmod test_mwc64x32_mulmod.cpp)
target_link_libraries(testMWC64X32Mulmod PRIVATE simdrng Catch2::Catch2WithMain)
target_include_directories(
    testMWC64X32Mulmod
    SYSTEM
    PRIVATE ${TEST_INCLUDE_DIR}
)
add_test(NAME testMWC64X32Mulmod COMMAND testMWC64X32Mulmod)

#Same source, forced onto the no - __int128 u128 shim so the MSVC fallback
#path is compiled and exercised on every host.
add_executable(testMWC64X32MulmodShim test_mwc64x32_mulmod.cpp)
target_compile_definitions(
    testMWC64X32MulmodShim
    PRIVATE SIMDRNG_TEST_U128_SHIM
)
target_link_libraries(
    testMWC64X32MulmodShim
    PRIVATE simdrng Catch2::Catch2WithMain
)
target_include_directories(
    testMWC64X32MulmodShim
    SYSTEM
    PRIVATE ${TEST_INCLUDE_DIR}
)
add_test(NAME testMWC64X32MulmodShim COMMAND testMWC64X32MulmodShim)

add_executable(testChaCha test_chacha.cpp)
target_link_libraries(
    testChaCha
    PRIVATE simdrng monocypher Catch2::Catch2WithMain
)
add_test(NAME testChaCha COMMAND testChaCha)

add_executable(testPhilox test_philox.cpp)
target_link_libraries(testPhilox PRIVATE simdrng Catch2::Catch2WithMain)
add_test(NAME testPhilox COMMAND testPhilox)

#Thread - safety smoke test(also the ThreadSanitizer target).
find_package(Threads REQUIRED)
add_executable(testThreadSafety test_thread_safety.cpp)
target_link_libraries(
    testThreadSafety
    PRIVATE simdrng Catch2::Catch2WithMain Threads::Threads
)
add_test(NAME testThreadSafety COMMAND testThreadSafety)

#Out - of - range stream levels : one subprocess per level field.The probe
#re - executes itself per case and requires the child to die hard(abort) in
#every build type instead of aliasing another stream; a surviving child fails
#the test with its "survived" line on stdout.The value is the first past the
#field, from the width table in stream_levels.hpp.A 64 - bit field holds every
#std::uint64_t and gets no case.
add_executable(testStreamLevelsOOB stream_levels_oob_probe.cpp)
target_link_libraries(testStreamLevelsOOB PRIVATE simdrng)
simdrng_enable_warnings(testStreamLevelsOOB)
set(SIMDRNG_OOB_CASES
    splitmix-node
    splitmix-gpu
    splitmix-thread
    mwc64x32-node
    mwc64x32-gpu
    mwc64x32-thread
    philox2x32-node
    philox2x32-gpu
    philox2x32-thread
    philox4x32-node
    philox4x32-gpu
    philox4x32-thread
    philox2x64-node
    philox2x64-gpu
    philox2x64-thread
    chacha-node
    chacha-gpu
    chacha-thread
    xoshiro-gpu
    xoshiro-thread
    xoshirosimd-gpu
    xoshirosimd-thread
    xoshironative-gpu
    xoshironative-thread
)
foreach(_case IN LISTS SIMDRNG_OOB_CASES)
    add_test(
        NAME testStreamLevelsOOB-${_case}
        COMMAND testStreamLevelsOOB ${_case}
    )
endforeach()

#CUDA device test : scalar generator output on device equals host output.
if(SIMDRNG_CUDA)
    add_executable(test_cuda test_cuda.cu)
    target_link_libraries(test_cuda PRIVATE simdrng Catch2::Catch2WithMain)
    add_test(NAME test_cuda COMMAND test_cuda)
endif()

set(SIMDRNG_SCALAR_TEST_TARGETS
    testSplitMix
    testBitHelpers
    testXoshiro
    testMWC64X32
    testMWC64X32Mulmod
    testChaCha
    testPhilox
    testThreadSafety
)
#Link tests with - fno - lto under GCC.The library ships fat LTO objects(machine
#code + bytecode; see the top - level CMakeLists), so the tests consume the machine
#code directly and keep lto - wrapper out of the test link — sidestepping a GCC
#aarch64 LTO ICE(in lto_tag_to_tree_code) hit while streaming the dispatch
#template instantiations that only testBulkAPI pulls in.The library and the
#benchmarks deliberately keep full LTO.
foreach(_t IN LISTS SIMDRNG_SCALAR_TEST_TARGETS)
    simdrng_enable_warnings(${_t})
    target_link_options(${_t} PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fno-lto>)
endforeach()

#SIMD tests and benchmarks.
add_executable(testXoshiroSIMD test_xoshiro_simd.cpp)
target_link_libraries(testXoshiroSIMD PRIVATE simdrng Catch2::Catch2WithMain)
target_include_directories(testXoshiroSIMD SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(testXoshiroSIMD PRIVATE xsimd)
add_test(NAME testXoshiroSIMD COMMAND testXoshiroSIMD)

add_executable(testChaChaSIMD test_chacha_simd.cpp)
target_link_libraries(
    testChaChaSIMD
    PRIVATE simdrng xsimd Catch2::Catch2WithMain
)
target_include_directories(testChaChaSIMD SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
add_test(NAME testChaChaSIMD COMMAND testChaChaSIMD)

add_executable(testPhiloxSIMD test_philox_simd.cpp)
target_link_libraries(
    testPhiloxSIMD
    PRIVATE simdrng xsimd Catch2::Catch2WithMain
)
target_include_directories(testPhiloxSIMD SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
add_test(NAME testPhiloxSIMD COMMAND testPhiloxSIMD)

add_executable(testBulkAPI test_bulk_api.cpp)
target_link_libraries(testBulkAPI PRIVATE simdrng xsimd Catch2::Catch2WithMain)
add_test(NAME testBulkAPI COMMAND testBulkAPI)

#C ABI test — drives include / simdrng / capi.h through the self - contained static
#lib(the surface every non - Python binding links).Only when the C API is built.
if(TARGET simdrng_c_static)
    add_executable(testCApi test_capi.cpp)
    target_link_libraries(
        testCApi
        PRIVATE simdrng::simdrng_c_static Catch2::Catch2WithMain
    )
    simdrng_enable_warnings(testCApi)
    target_link_options(testCApi PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fno-lto>)
    add_test(NAME testCApi COMMAND testCApi)
endif()

add_executable(benchmarks benchmarks.cpp)
target_include_directories(benchmarks SYSTEM PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(
    benchmarks
    PRIVATE simdrng xsimd benchmark::benchmark_main
)

if(SIMDRNG_MARCH_NATIVE)
    target_compile_options(benchmarks PRIVATE -march=native)
endif()

foreach(
    _t
    IN
    ITEMS testXoshiroSIMD testChaChaSIMD testPhiloxSIMD testBulkAPI benchmarks
)
    simdrng_enable_warnings(${_t})
endforeach()

#Tests link with - fno - lto(see the scalar - test note above); benchmarks keep LTO.
foreach(_t IN ITEMS testXoshiroSIMD testChaChaSIMD testPhiloxSIMD testBulkAPI)
    target_link_options(${_t} PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fno-lto>)
endforeach()

#Convenience target to run the benchmarks with hardware counters enabled.
add_custom_target(
    run_benchmarks
    COMMAND
        benchmarks
        --benchmark_perf_counters=CYCLES,INSTRUCTIONS,CACHE-MISSES,BRANCH-MISSES,BRANCHES
    DEPENDS benchmarks
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Running benchmarks..."
    VERBATIM
)
