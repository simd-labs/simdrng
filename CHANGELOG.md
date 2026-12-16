# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).
Pre-1.0, the public API may change between minor versions.

## [Unreleased]

### Added

- `ChaCha::result_index()` on the scalar generator, as on `ChaChaSIMD`.
- MWC64X/32: a new scalar generator (`MWC64X32` in `simdrng/mwc64x32.hpp`),
  ported from Vigna's MWC64X_32.c (public domain). 32-bit output, period about
  2^63, one 64-bit multiply per step, meant for register-scarce environments
  (e.g. GPUs). Seeded from a 64-bit seed via SplitMix64 (`c = 1`, `x` = the low
  32 bits of the first output). Offers `jump()` (2^32 steps), `long_jump()`
  (2^48 steps) and `jump(n)` for arbitrary offsets; the jump arithmetic is
  portable 64-bit modular multiplication (no `__int128`), so the header
  compiles for MSVC and CUDA device code.
- xoshiro256: arbitrary and power-of-two jump-ahead. `jump(n)` advances the state
  by exactly `n` calls to the generator (computing `x^n mod P(x)` on the fly via
  square-and-multiply in `GF(2)[x]`), addressing any stream offset in `[0, 2^64)`.
  `jump(pow2{e})` advances by `2^e` (via `x^(2^e) mod P(x)`), reaching strides
  beyond `2^64` with the same convention as the fixed jumps — `jump(pow2{128})`
  equals `jump()`. Both are available on `XoshiroScalar`, `XoshiroNative`, the
  dispatched `XoshiroSIMD`, and the Python bindings (`pow2` is exported there).
  The fixed `jump()`/`mid_jump()`/`long_jump()` strides are unchanged.
- Per-thread stream constructors for the scalar generators (`SplitMix::stream`,
  `XoshiroScalar::stream`, `MWC64X32::stream`, `Philox::stream`, `ChaCha::stream`):
  a `SIMDRNG_HD constexpr` factory `(seed, stream index)` that starts thread i at
  a disjoint stream in O(log i) (xoshiro: i × 2^128 jump, MWC: i × 2^32 jump,
  SplitMix: i × 2^32 Weyl steps, Philox: index in the top counter bits, ChaCha:
  index as the nonce), on host and CUDA device.
- CUDA device support for the five scalar generators (`SplitMix`, `XoshiroScalar`,
  `ChaCha`, `Philox`, `MWC64X32`): `macros.hpp` defines `SIMDRNG_HD`
  (`__host__ __device__` under nvcc/hipcc, empty otherwise) and every scalar
  member carries it, so the classes run in CUDA kernels; the `SIMDRNG_CUDA`
  CMake option (default `OFF`) enables the CUDA language and builds
  `tests/test_cuda.cu`, which requires device output to equal host output.
  `macros.hpp` has `simdrng::array`, a device-safe array type, and `simdrng::rotl`,
  a constexpr left-rotate function for unsigned types. In nvcc, `simdrng_bit_cast`
  uses `__builtin_bit_cast`. The headers compile in device code without
  `--expt-relaxed-constexpr`.

### Removed

- CodSpeed regression tracking: the `codspeed` workflow and CMake preset, the
  `SIMDRNG_ENABLE_CODSPEED` option, and the codspeed-cpp fetch. Benchmarks
  still run via Google Benchmark.
- The scalar-only build mode (`SIMDRNG_WITH_XSIMD=OFF`) and its dependency-free
  header install. xsimd and poet are now mandatory; the SIMD backends are always
  built. Consumers who only want a scalar generator can include
  `simdrng/xoshiro_scalar.hpp` directly.
- The self-contained scalar single-header (`simdrng-scalar.hpp`); only the
  SIMD-capable `simdrng.hpp` is published to the `single-header` branch.

### Changed

- C++17 is enough: `simdrng::simdrng` requires `cxx_std_17`, not `cxx_std_20`.
  The library sources still compile at the newest standard the compiler has;
  a `CMAKE_CXX_STANDARD` set by the user now applies to them too. CUDA builds
  use C++20 when nvcc has it, else C++17. `[[likely]]` and `[[unlikely]]` stay
  in C++17 on GCC, clang and nvcc, which accept them there.
- `XoshiroSIMD` and `XoshiroNative` run 8 lanes on every ISA. Lane i is the seed
  state jumped i times, and each step outputs lanes 0..7 in order. One seed now
  gives one stream on every CPU; before, the lane count was the SIMD width, so
  SSE2 (2 lanes) and AVX2 (4 lanes) streams differed from AVX-512 (8 lanes) ones.
  Streams on CPUs below AVX-512 (SSE2, AVX2, NEON, RVV) differ from earlier
  versions. The flat state (`get_flat_state`, Python `state["s"]`) is 32 words
  on every ISA.
- poet is now integrated via `add_subdirectory` (its `add_subdirectory` bug is
  fixed upstream) and pinned to release `v0.0.3`; xsimd is pinned to
  `xtensor-stack/xsimd` master 59d7384d (de-forked).
- The Python extension builds with nanobind 3.1.0 (was 2.13.0). The tests use
  Catch2 3.16.1 and Google Benchmark 1.10.0; CPM.cmake is 0.43.2.
- `XoshiroScalar::getState()`, `Philox::getKey()`, `Philox::getCounterForSerde()`, and `Philox::result_cache()` return a copy of the `std::array`, not a `const` reference. Code that keeps the reference or takes its address must store the value.

### Fixed

- Philox4x64 SIMD output was wrong with GCC 11 at `-O3` on AVX2, where the output
  block goes through a 4x4 transpose (`testPhiloxSIMD` failed). xsimd transposes
  integer batches through `batch<double>*` and `batch<float>*` casts, which break
  strict aliasing. The build now fetches xsimd master 59d7384d, which transposes
  without pointer casts.
- Builds with GCC 10. When the compiler has no `__builtin_bit_cast` (GCC 10),
  `simdrng_bit_cast` repacks arrays of unsigned words byte by byte,
  so the constexpr stream factories stay constexpr, and uses `std::memcpy` for
  other types. The x86-64 dispatch tiers get the x86-64-v3 and x86-64-v4 feature
  sets as `-m` flags, because `-march=x86-64-v3` needs GCC 11.
- Python: setting a Xoshiro SIMD state with the wrong `s` or `cache` length raises
  `ValueError`; before, it read past the end of a short list.
- `Philox` wrong output on CUDA devices: `single_round` indexed the static
  `constexpr` round-constant arrays with a runtime loop variable, which device
  code must not do because it takes the host object's address; the constants
  are now copied to `constexpr` locals first.
- GCC builds at `-O0` with AddressSanitizer took more than 20 minutes for one
  Philox dispatch TU; now the whole sanitizer build takes 32 s (6 jobs). GCC and clang
  force inlining (`SIMDRNG_ALWAYS_INLINE`, `SIMDRNG_FLATTEN`) only in optimized
  builds (`__OPTIMIZE__`) and in nvcc device code, as MSVC does at `/Od`.

## [0.0.1]

First tagged release. The project was renamed from `VectorXoshiro`/`prng` to
`simdrng` and hardened for distribution.

### Added

- Optional xsimd backend via `-DSIMDRNG_WITH_XSIMD` (default ON). With it `OFF`,
  the library is dependency-free and header-only, exposing only the scalar
  generators; `simdrng::Xoshiro` then aliases the scalar implementation.
- `VERSION` file plus a generated `include/simdrng/version.hpp`
  (`SIMDRNG_VERSION_*` / `SIMDRNG_VERSION_STRING`), produced by
  `cmake/GenerateVersion.cmake` with a git-aware `-dev.N+g<sha>` suffix.
- Installable CMake package: `find_package(simdrng CONFIG)` with an exported
  `simdrng::simdrng` target. The package config emits `find_dependency(xsimd)` /
  `find_dependency(poet)` only when built with xsimd.
- Single-header amalgamation (`tools/amalgamate.py`) publishing two variants to
  the `single-header` branch: a fully self-contained `simdrng-scalar.hpp` and a
  SIMD-capable `simdrng.hpp` (poet inlined, xsimd kept external).
- Working Compiler Explorer links for the single-header demos, published to the
  `godbolt-links` branch (the SIMD demo uses Compiler Explorer's vendored xsimd).
- `.clang-tidy`, a `cmake/dev_helpers.cmake` split (CPM bootstrap, warnings,
  sanitizers, static analysis, coverage), and a CI analysis job.
- Compiler Explorer link generation workflow.
- `Install & Consume` CI workflow that installs the library (xsimd and
  scalar-only matrices) and builds a downstream `find_package` consumer against it.

### Changed

- **Renamed** the public surface: include directory `random/` → `simdrng/`,
  namespace `prng::` → `simdrng::`, and macros `PRNG_*` → `SIMDRNG_*`. Downstream
  code now uses `#include <simdrng/...>` and `simdrng::`.
- Switched xsimd from a force-pushed personal fork to upstream
  `xtensor-stack/xsimd` (pinned by SHA); `mulhilo` is now the upstream
  `xsimd::mul_hilo`.
- Pinned `poet` to its `v0.0.0` release.
- AVX-512 runtime dispatch now targets `avx512bw` (x86-64-v4: F+CD+BW+DQ+VL)
  instead of `avx512f`, unlocking `vpmullq` (AVX512DQ) for Philox `mul_hilo`.
- Normalized all CMake options to the `SIMDRNG_*` prefix; `SIMDRNG_BUILD_PYTHON`
  now defaults to `OFF` (scikit-build enables it explicitly for wheels).
- Rewrote the Philox round (scalar and SIMD) as a single data-driven loop over
  `N/2` counter pairs (multipliers/Weyl increments/output permutation in
  `PhiloxConstants`) instead of `if constexpr (N == 4)` branches; adding a new N
  is now just a constants specialization. The SIMD round uses `poet::static_for`.

[Unreleased]: https://github.com/DiamonDinoia/simdrng/compare/v0.0.1...HEAD
[0.0.1]: https://github.com/DiamonDinoia/simdrng/releases/tag/v0.0.1
