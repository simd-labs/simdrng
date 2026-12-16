if(NOT SKBUILD)
    message(
        WARNING
        "\
  This CMake file is meant to be executed using 'scikit-build'. Running
  it directly will almost certainly not produce the desired result. If
  you are a user trying to install this package, please use the command
  below, which will install all necessary build dependencies, compile
  the package in an isolated environment, and then install it.
  =====================================================================
   $ pip install .
  =====================================================================
  If you are a software developer, and this is your own package, then
  it is usually much more efficient to install the build dependencies
  in your environment once and use the following command that avoids
  a costly creation of a new virtual environment at every compilation:
  =====================================================================
   $ pip install nanobind scikit-build-core[pyproject]
   $ pip install --no-build-isolation -ve .
  =====================================================================
  You may optionally add -Ceditable.rebuild=true to auto-rebuild when
  the package is imported. Otherwise, you need to re-run the above
  after editing C++ files."
    )
endif()

find_package(
    Python
    REQUIRED
    COMPONENTS Interpreter Development.Module NumPy
    OPTIONAL_COMPONENTS Development.SABIModule
)

set(NANOBIND_VERSION 3.1.0)

cpmaddpackage(
    NAME nanobind
    GITHUB_REPOSITORY wjakob/nanobind
    VERSION ${NANOBIND_VERSION}
)

# No LTO keyword: the extension TU is thin nanobind glue and the SIMD codegen
# lives in the simdrng static lib (built with IPO + -ffat-lto-objects), so
# cross-module LTO here buys little — and GCC's LTO streamer ICEs on it under
# musl (internal compiler error in lto_tag_to_tree_code, the same GCC LTO bug
# worked around for the test link in the top-level CMakeLists).
nanobind_add_module(simdrng_ext NB_STATIC STABLE_ABI FREE_THREADED NOMINSIZE simdrng.cpp)
target_link_libraries(simdrng_ext PRIVATE simdrng Python::NumPy)
target_compile_options(simdrng_ext PRIVATE ${COMPILE_OPTIONS})
target_link_options(simdrng_ext PRIVATE ${LINK_OPTIONS})
target_compile_features(simdrng_ext PRIVATE cxx_std_${SUPPORTED_CXX_STANDARD})
install(TARGETS simdrng_ext LIBRARY DESTINATION .)
