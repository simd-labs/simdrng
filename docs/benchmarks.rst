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
different results, so read them together.

Generating ``u64``
~~~~~~~~~~~~~~~~~~

``u64`` is the native output of every engine (``result_type`` is
``std::uint64_t``). ``operator()`` returns one value and ``generate(buf, n)``
fills a buffer. Doubles and distributions use this output, so look at this
number first.

The SIMD engines fill an internal cache and ``operator()`` returns one value
from it. The Xoshiro and Philox caches hold 256 values. The ChaCha cache holds
32 to 256 values, by SIMD width. The latency in the charts includes the
amortised refill, well under 0.5 ns per call.

The buffered read itself sets the per-call cost: load the cursor, load
``buffer[cursor]``, store the cursor. This costs a few nanoseconds. For Xoshiro,
it costs more than the computation of the next value in registers, so scalar
Xoshiro (~1 ns) is faster than SIMD and Native (~3 ns) for single values. Native
has the same ~3 ns as the dispatched type, so the cost is the buffered read and
not the dispatch. For engines with more computation per value, the SIMD types
are faster also for single values: ChaCha20 ~3.5x and Philox4x32 ~1.8x of the
scalar type.

Bulk ``generate()`` writes directly to the buffer of the caller, with no cursor
for each value. Xoshiro gets ~2.3x of its scalar loop (below 0.5 ns per value).
Use the bulk calls when the code needs many values at once, for example to fill
a tensor. Use single-value calls when the code uses one value at a time (for
example rejection sampling), and use the scalar engine there for the fast
generators.

Generating doubles: ``uniform()`` and ``std::uniform_real_distribution``
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* ``uniform()`` scales the top 53 bits: ``(x >> 11) * 0x1.0p-53``. This adds one
  shift and one multiply to the ``u64`` cost.
* ``std::uniform_real_distribution<double>`` is portable but does more work for
  each value (range handling, possibly more than one generator call).

Scalar Xoshiro gives a double in ~1.6 ns with ``uniform()`` and in ~5.2 ns with
``std::uniform_real_distribution``, about 3x. Both give a uniform ``[0, 1)``.
Use the standard distribution only for its exact semantics or for a range other
than ``[0, 1)``. For buffers, ``fill_uniform(buf, n)`` applies the same
conversion to a bulk ``generate()``.

The SIMD engines have no 32-bit integer or ``float`` output. Such output would
give about twice the values per second and half the buffer size, because the
cost follows the bytes generated.

Memory
~~~~~~

Each instance has its own state and no heap memory: the core state (the Xoshiro
lanes, or the Philox counter and key, tens of bytes to about 100 bytes) and the
output cache (2 KiB for 256 ``u64`` values). The state and the cache are aligned
to the SIMD register width. There is no shared or global state, so use one
instance for each thread.

Running benchmarks locally
--------------------------

.. code-block:: sh

   cmake --preset release
   cmake --build build/release --target benchmarks
   ./build/release/tests/benchmarks \
       --benchmark_perf_counters=CYCLES,INSTRUCTIONS,CACHE-MISSES,BRANCH-MISSES,BRANCHES \
       --benchmark_format=json --benchmark_out=bench.json

   python scripts/generate_charts.py bench.json
