# simdrng

[![CI](https://github.com/DiamonDinoia/simdrng/actions/workflows/ci.yml/badge.svg)](https://github.com/DiamonDinoia/simdrng/actions/workflows/ci.yml)
[![Docs](https://readthedocs.org/projects/simdrng/badge/?version=latest)](https://simdrng.readthedocs.io/en/latest/)
[![codecov](https://codecov.io/gh/DiamonDinoia/simdrng/branch/main/graph/badge.svg)](https://codecov.io/gh/DiamonDinoia/simdrng)
[![License: BSD-3-Clause-Attribution](https://img.shields.io/badge/License-BSD--3--Clause--Attribution-blue.svg)](LICENSE)

> `simdrng` is pre-1.0: the API can change between minor versions.

C++17 random number generators with scalar and SIMD implementations, and Python
bindings that return `numpy.random.Generator` objects.

- Xoshiro256++, ChaCha 8/12/20 and Philox have three types each: scalar,
  runtime-dispatched SIMD (`*SIMD`) and compile-time SIMD (`*Native`, for
  `-march=native` builds). SplitMix64 and MWC64X32 are scalar only.
- All generators meet `UniformRandomBitGenerator`, so `<random>` distributions
  accept them. Xoshiro, ChaCha and Philox also have `uniform()`, which returns a
  `double` in `[0, 1)`.
- Non-overlapping streams: the Xoshiro constructors take a thread and a cluster
  index, and each scalar generator has a `stream(seed, i)` factory (ChaCha takes
  a key in place of the seed). The scalar generators also run in CUDA device
  code.
- The scalar headers need only the standard library. The SIMD types need
  [xsimd](https://github.com/xtensor-stack/xsimd) and
  [poet](https://github.com/DiamonDinoia/poet); CMake fetches both.

The `*SIMD` types select the widest SIMD tier of the CPU at run time (for
example SSE2, AVX2 or AVX-512 on x86-64), so one binary runs on all CPUs of an
architecture. They need a library built with `SIMDRNG_DISPATCH=ON`. A top-level
build has it, because `SIMDRNG_BUILD_C_API` turns it on. The `*Native` types use
the ISA of the build flags.
`simdrng::Xoshiro` is `XoshiroSIMD` with dispatch, else `XoshiroNative`.

## Quick start

```cpp
#include <simdrng/xoshiro.hpp>

simdrng::Xoshiro rng(42);          // seed
std::uint64_t x = rng();           // next 64-bit value
double u = rng.uniform();          // double in [0, 1)
```

The SIMD types fill an internal cache with SIMD batches, so a call loop also
uses SIMD. Bulk calls write directly to the buffer and are faster:

```cpp
#include <simdrng/xoshiro.hpp>
#include <vector>

simdrng::Xoshiro rng(42);
std::vector<double> out(1'000'000);
rng.fill_uniform(out.data(), out.size());   // doubles in [0, 1)
```

Python:

```python
import simdrng

rng = simdrng.XoshiroSIMD(seed=42)   # a numpy.random.Generator
samples = rng.random(10_000_000)     # C++ bulk fill, GIL released
```

[`examples/`](examples/) has more C++ and Python programs. The
[`godbolt-links`](https://github.com/DiamonDinoia/simdrng/tree/godbolt-links)
branch has Compiler Explorer links.

## Generators

| Family               | Scalar | `*SIMD` | `*Native` | Python |
|----------------------|:------:|:-------:|:---------:|:------:|
| Xoshiro256++         | yes    | yes     | yes       | yes    |
| ChaCha 8/12/20       | yes    | yes     | yes       | yes    |
| Philox 2x/4x × 32/64 | yes    | yes     | yes       | yes    |
| SplitMix64           | yes    | no      | no        | yes    |
| MWC64X32             | yes    | no      | no        | no     |

`uniform()` is faster than `std::uniform_real_distribution`; see
<https://prng.di.unimi.it/#remarks> for the method. The
[guides](https://simdrng.readthedocs.io/en/latest/) tell which family to use.

## Parallel streams

The optional `thread_id` and `cluster_id` arguments of the Xoshiro types select
non-overlapping streams. Each cluster step is a `long_jump()` (2^192 steps). Each
thread step is a `jump()` (2^128 steps) in `XoshiroScalar` and a `mid_jump()`
(2^160 steps) in the SIMD types, because their 8 lanes start 2^128 steps apart:

```cpp
#include <simdrng/xoshiro.hpp>

simdrng::Xoshiro a(42, 1, 2);                            // seed, thread 1, cluster 2
simdrng::Xoshiro b(42, omp_get_thread_num());            // one stream per OpenMP thread
simdrng::Xoshiro c(42, omp_get_thread_num(), mpi_rank);  // per thread and MPI rank
```

The scalar `stream(seed, i)` factories give stream `i` in O(1) or O(log i), with
no coordination between threads. See
[`examples/cpp/threaded_openmp.cpp`](examples/cpp/threaded_openmp.cpp).

## GPU streams

The scalar generators (`SplitMix`, `XoshiroScalar`, `MWC64X32`, `Philox`,
`ChaCha`) compile in CUDA device code without `--expt-relaxed-constexpr`.
`macros.hpp` marks their members `__host__ __device__`. It also has
`simdrng::array`, an array type for host and device, and `simdrng_bit_cast`,
which uses `__builtin_bit_cast` in nvcc.

### Per-thread streams

Each scalar class has a `constexpr` factory `stream(seed, i)`; ChaCha takes a
key in place of the seed. Stream `i` does not overlap other streams. XoshiroScalar and MWC64X32 make the state in
O(log i) steps; the other three use O(1).

| Generator       | Start of stream i               | Values in one stream | Max streams |
|-----------------|---------------------------------|----------------------|-------------|
| `SplitMix`      | state = seed + i × 2^32 × gamma | 2^32                 | 2^32        |
| `XoshiroScalar` | i × 2^128 outputs               | 2^128                | 2^128       |
| `MWC64X32`      | i × 2^32 outputs                | 2^32                 | 2^31        |
| `Philox4x32`    | i in the top 64 counter bits    | 2^64 blocks = 2^65   | 2^64        |
| `Philox2x64`    | i in the top counter word       | 2^64 blocks = 2^65   | 2^64        |
| `Philox4x64`    | i in the top counter word       | 2^192 blocks = 2^194 | 2^64        |
| `ChaCha`        | i as the nonce                  | 2^64 blocks = 2^67   | 2^64        |

`Philox2x32` puts `i` in the top 32 counter bits. Its streams have 2^32 blocks
(2^32 values), and an index of 2^32 or more wraps to `i mod 2^32`.

```cpp
#include <simdrng/xoshiro_scalar.hpp>
#include <cuda_runtime.h>

__global__ void fill(std::uint64_t seed, std::uint64_t *out) {
  const auto tid = static_cast<std::uint64_t>(blockIdx.x * blockDim.x + threadIdx.x);
  auto g = simdrng::XoshiroScalar::stream(seed, tid);
  out[tid] = g();
}
```

### Multi-node streams

The `(seed, thread_id, cluster_id)` constructor of `XoshiroScalar` does
`thread_id` jumps and `cluster_id` long jumps:

```cpp
simdrng::XoshiroScalar rng(42, omp_get_thread_num(), mpi_rank);
```

`long_jump()` equals 2^192 calls to `next()`. This gives 2^64 process bases;
each base gives 2^64 threads of 2^128 values. For MWC64X32, a process base uses
at most 2^15 `long_jump()` calls, and thread `t` calls `jump(t * 2^32)` on it:
at most 2^16 threads of 2^32 values.

### Limits

Take n streams of length L that start at random points of a period P. They
overlap with a probability of at most n^2 × L / P
(<https://prng.di.unimi.it/#period>).
MWC64X32 has a 64-bit state and a period of about 2^63; Vigna calls such a state
too small for parallel use. It is for hardware with few registers, such as GPUs.
For bulk CPU fill, use XoshiroSIMD.

### CUDA test

`SIMDRNG_CUDA` (default OFF) builds `test_cuda`, which needs the CUDA toolkit.
The test requires device output to equal host output for all scalar classes,
including `stream()`:

```sh
cmake -S . -B build -DSIMDRNG_CUDA=ON
cmake --build build
ctest --test-dir build -R test_cuda
```

CMake sets `CMAKE_CUDA_ARCHITECTURES` to the host GPU unless you set it.

## Install

```sh
git clone https://github.com/DiamonDinoia/simdrng.git
cd simdrng
cmake --preset release
cmake --build build/release
ctest --preset test
```

The [install guide](https://simdrng.readthedocs.io/en/latest/install.html) has
the requirements, the CMake options, `find_package` and FetchContent use, the
single header and the Python build.

## Benchmarks

CI runs the benchmarks and puts the charts on the
[`benchmark-results`](https://github.com/DiamonDinoia/simdrng/tree/benchmark-results)
branch. The chart shows `u64` bulk throughput, scalar loop against SIMD
`generate()`. The [benchmarks page](https://simdrng.readthedocs.io/en/latest/benchmarks.html)
has per-call latency, `double` output and memory use.

![Buffer-fill throughput, scalar vs SIMD (gcc-15)](https://raw.githubusercontent.com/DiamonDinoia/simdrng/benchmark-results/charts/gcc-15/throughput.svg)

## Documentation

<https://simdrng.readthedocs.io/> has the guides, the C++ and Python API
reference and the references.

## Contributing

[pre-commit](https://pre-commit.com/) runs the formatters and linters
(clang-format, gersemi, darker/ruff, shfmt, markdownlint):

```sh
pip install pre-commit && pre-commit install
git config blame.ignoreRevsFile .git-blame-ignore-revs   # skip the bulk-format commit in blame
```

## References

The [references page](https://simdrng.readthedocs.io/en/latest/references.html)
has the periods, the seeding and the `uniform()` method.

- Xoshiro256++ and SplitMix64: D. Blackman and S. Vigna, *Scrambled Linear
  Pseudorandom Number Generators*, ACM TOMS (2021),
  <https://vigna.di.unimi.it/papers.php#BlVSLPNG>; S. Vigna,
  <https://prng.di.unimi.it/>.
- ChaCha 8/12/20: D. J. Bernstein, *ChaCha, a variant of Salsa20*,
  <https://cr.yp.to/chacha.html>. The tests compare ChaCha20 with
  [Monocypher](https://monocypher.org/).
- Philox: J. K. Salmon et al., *Parallel Random Numbers: As Easy as 1, 2, 3*,
  SC '11.

The tests use the reference `splitmix64.c` and `xoshiro256plusplus.c` from
<https://prng.di.unimi.it/>, public-domain (CC0) code by the authors.

## License

BSD-3-Clause-Attribution. See [`LICENSE`](LICENSE).
