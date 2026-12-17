Benchmarks
==========

The benchmarks use Google Benchmark, with hardware counters from libpfm on Linux.
Each push to ``main`` runs them with several compilers and commits the JSON
results and the SVG charts to the orphan ``benchmark-results`` branch.

The latest charts (gcc-15):

.. image:: https://raw.githubusercontent.com/DiamonDinoia/simdrng/benchmark-results/charts/gcc-15/latency.svg
   :alt: Single-value latency (gcc-15)
   :align: center

.. image:: https://raw.githubusercontent.com/DiamonDinoia/simdrng/benchmark-results/charts/gcc-15/throughput.svg
   :alt: Buffer-fill throughput, scalar vs SIMD (gcc-15)
   :align: center

.. image:: https://raw.githubusercontent.com/DiamonDinoia/simdrng/benchmark-results/charts/gcc-15/scalar_vs_simd.svg
   :alt: Scalar vs SIMD speedup (gcc-15)
   :align: center

Performance
-----------

The charts measure single-value latency and bulk throughput. The two give
different results, so read them together. The numbers below are from the CI run
on commit ``41d5dcc`` (2026-12-16, GCC 15, AMD EPYC 9V45 with 4 vCPUs). This is
one run on a shared runner, so the numbers are approximate.

Generating ``u64``
~~~~~~~~~~~~~~~~~~

``u64`` is the native output of every engine (``result_type`` is
``std::uint64_t``). ``operator()`` returns one value and ``generate(buf, n)``
fills a buffer. Doubles and distributions use this output, so look at this
number first.

The SIMD engines fill an internal cache, and ``operator()`` returns one value
from it. The Xoshiro and Philox caches hold 256 values. The ChaCha cache holds
32 to 256 values, by SIMD width. The single-value latency includes the refill,
amortised over the cache.

Each buffered read loads the cursor, loads ``buffer[cursor]`` and stores the
cursor. For Xoshiro, this costs more than the computation of the next value in
registers. Scalar Xoshiro takes 0.58 ns for each value, ``XoshiroSIMD`` 2.0 ns
and ``XoshiroNative`` 2.2 ns. The native and the dispatched type cost the same,
so the cost is the buffered read and not the dispatch. ChaCha20 does more
computation for each value: its SIMD type takes 1.8 ns and its scalar type
8.8 ns. For Philox4x32, the SIMD type takes 2.3 ns and the scalar type 4.4 ns.
For Philox4x64, the SIMD type is slower: 2.9 ns, against 2.3 ns for the scalar
type.

Bulk ``generate()`` writes directly to the buffer of the caller, with no cursor
for each value. ``XoshiroSIMD`` fills 6.7e9 values per second (0.15 ns for each
value), 4.8 times the scalar loop. Use the bulk calls when the code needs many
values at once, for example to fill a tensor. Use single-value calls when the
code uses one value at a time, for example in rejection sampling. For Xoshiro
and Philox4x64, the scalar type is faster there.

Generating doubles: ``uniform()`` and ``std::uniform_real_distribution``
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* ``uniform()`` scales the top 53 bits: ``(x >> 11) * 0x1.0p-53``. This adds one
  shift and one multiply to the ``u64`` cost.
* ``std::uniform_real_distribution<double>`` is portable but does more work for
  each value (range handling, possibly more than one generator call).

Scalar Xoshiro gives a double in 0.75 ns with ``uniform()`` and in 4.2 ns with
``std::uniform_real_distribution``. Both give a uniform ``[0, 1)``. Use the
standard distribution only for its exact semantics or for a range other than
``[0, 1)``. For buffers, ``fill_uniform(buf, n)`` applies the same conversion to
a bulk ``generate()``.

The SIMD engines have no 32-bit integer or ``float`` output.

Memory
~~~~~~

Each instance holds its state and its output cache (at most 256 ``u64``
values, 2 KiB), and uses no heap memory. The state and the cache are aligned to
the SIMD register width. There is no shared or global state, so use one instance
for each thread.

Running benchmarks locally
--------------------------

.. code-block:: sh

   cmake --preset release
   cmake --build build/release --target benchmarks
   ./build/release/tests/benchmarks \
       --benchmark_perf_counters=CYCLES,INSTRUCTIONS,CACHE-MISSES,BRANCH-MISSES,BRANCHES \
       --benchmark_format=json --benchmark_out=bench.json

   python scripts/generate_charts.py bench.json
