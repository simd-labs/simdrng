Installation
============

Requirements
------------

- A C++17 compiler for code that uses the headers. CI builds the library with
  GCC 10, 11, 13 and 14, Clang 18 and 23, MSVC (Visual Studio 2022) and Apple
  Clang (macOS 15 and 26). The library compiles at the newest standard that the
  compiler supports.
- CMake 3.29 or newer.
- For the Python bindings: Python 3.10 or newer and numpy.

The scalar headers (``xoshiro_scalar.hpp``, ``splitmix.hpp``, ``mwc64x32.hpp``,
``philox.hpp``, ``chacha.hpp``) need only the standard library. The SIMD types
use `xsimd <https://github.com/xtensor-stack/xsimd>`_, pinned to master
``45f13a7c`` because no release has its transpose fix yet, and
`poet <https://github.com/DiamonDinoia/poet>`_ ``v0.0.3``. CMake fetches both at
configure time.

Build and test
--------------

.. code-block:: sh

   git clone https://github.com/DiamonDinoia/simdrng.git
   cd simdrng
   cmake --preset release
   cmake --build build/release
   ctest --preset test

Other presets in ``CMakePresets.json``: ``debug``, ``python``, ``docs``, ``ci``,
``bench``, ``sanitizers``, ``tsan``, ``valgrind``, ``static-analysis``,
``coverage``, ``c-api`` and ``bindings-*``.

Install and ``find_package``
----------------------------

.. code-block:: sh

   cmake --install build/release --prefix /path/to/prefix

.. code-block:: cmake

   find_package(simdrng CONFIG REQUIRED)
   target_link_libraries(my_target PRIVATE simdrng::simdrng)

The package config finds ``xsimd`` and ``poet`` with ``find_dependency``.

FetchContent
------------

.. code-block:: cmake

   include(FetchContent)
   FetchContent_Declare(
     simdrng
     GIT_REPOSITORY https://github.com/DiamonDinoia/simdrng.git
     GIT_TAG        main
   )
   FetchContent_MakeAvailable(simdrng)
   target_link_libraries(my_target PRIVATE simdrng::simdrng)

A FetchContent build is not the top-level project, so ``SIMDRNG_DISPATCH`` is
``OFF``: ``simdrng::Xoshiro`` is ``XoshiroNative`` and the ``*SIMD`` types do
not link. Set ``SIMDRNG_DISPATCH`` to ``ON`` before
``FetchContent_MakeAvailable`` to ship a portable binary.

Single header
-------------

The `single-header <https://github.com/DiamonDinoia/simdrng/tree/single-header>`_
branch has an amalgamated ``simdrng.hpp``. It contains poet but includes xsimd
as ``<xsimd/...>``, so the xsimd headers must be on the include path. The
``*Native`` types (``XoshiroNative``, ``Philox4x64Native``, ...) work from the
single header. The ``*SIMD`` types need the compiled library.

Python bindings
---------------

.. code-block:: sh

   pip install ./python                                    # from a clone of the repo
   pip install -e './python[test]' --no-build-isolation    # development

Options
-------

+--------------------------------+----------------+-----------------------------------------------+
| CMake option                   | Default        | Effect                                        |
+================================+================+===============================================+
| ``SIMDRNG_DISPATCH``           | OFF            | Build every SIMD tier and select one at run   |
|                                |                | time. ``simdrng::Xoshiro`` is ``XoshiroSIMD`` |
|                                |                | when ON, else ``XoshiroNative``.              |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_BUILD_C_API``        | top level      | Build the C ABI for the language bindings.    |
|                                |                | Sets ``SIMDRNG_DISPATCH`` to ON.              |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_BUILD_TESTS``        | top level      | Build the Catch2 tests and the benchmarks     |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_INSTALL``            | top level      | Make the install and export rules             |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_BUILD_PYTHON``       | OFF            | Build the nanobind Python extension           |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_BUILD_EXAMPLES``     | OFF            | Build the C++ examples in ``examples/cpp``    |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_BUILD_DOCS``         | OFF            | Build the Sphinx and Doxygen documentation    |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_MARCH_NATIVE``       | OFF            | Build the benchmarks with ``-march=native``   |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_CUDA``               | OFF            | Build the CUDA device test                    |
+--------------------------------+----------------+-----------------------------------------------+
| ``SIMDRNG_USE_SANITIZERS``     | OFF            | ``ON``: ASan and UBSan. ``TSAN``:             |
|                                |                | ThreadSanitizer.                              |
+--------------------------------+----------------+-----------------------------------------------+

"top level" means ON when simdrng is the top-level CMake project, else OFF.
``SIMDRNG_BUILD_MATLAB``, ``SIMDRNG_BUILD_FORTRAN``, ``SIMDRNG_BUILD_JULIA`` and
``SIMDRNG_BUILD_JS`` (all OFF) build the other language bindings.
