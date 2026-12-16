Philox
======

Philox (Salmon et al., *Parallel Random Numbers: As Easy as 1, 2, 3*) is a
counter-based generator: each output block is a keyed bijection of a counter.
Block ``n`` comes directly from counter ``n``, with no sequential state. simdrng
has the shapes ``2x32``, ``4x32``, ``2x64`` and ``4x64`` (counter words × word
width), each with 10 rounds.

Use Philox when each work item needs its own reproducible stream with no
coordination, or when the code must seek to any block in O(1). For the fastest
single stream, use :doc:`xoshiro`.

Types
-----

.. list-table::
   :header-rows: 1
   :widths: 32 30 38

   * - Type
     - Header
     - Use
   * - ``Philox<N,W,R>``, ``Philox4x32`` ...
     - ``<simdrng/philox.hpp>``
     - Scalar, ``constexpr``, no dependencies, CUDA device code.
   * - ``PhiloxSIMD<N,W,R>``, ``Philox4x32SIMD`` ...
     - ``<simdrng/philox_simd.hpp>``
     - SIMD tier selected at run time.
   * - ``PhiloxNative<N,W,R>``, ``Philox4x64Native`` ...
     - ``<simdrng/philox_simd.hpp>``
     - SIMD with the ISA of the build flags.

.. code-block:: cpp

   #include <simdrng/philox_simd.hpp>

   simdrng::Philox4x32SIMD rng(seed, counter);   // key from seed, start block
   std::uint64_t x = rng();
   double u = rng.uniform();

SplitMix64 makes the key from the 64-bit seed (see :doc:`splitmix`).
``counter`` goes into the low counter words: it is the start block, not a
stream index. Thus ``rng(seed, 0)`` and ``rng(seed, 1)`` give the same stream,
offset by one block.

Streams
-------

The counter has ``N·W`` bits, so the period is 2\ :sup:`N·W` blocks. For
disjoint streams, put the stream index in the high counter word.
``Philox::stream(seed, i)`` does this for the scalar types; the SIMD types take
the counter block directly:

.. code-block:: cpp

   auto g = simdrng::Philox4x64::stream(seed, i);        // scalar, O(1)
   simdrng::Philox4x64SIMD rng(simdrng::Philox4x64SIMD::seed_to_key(seed), {0, 0, 0, i});

The readme lists the stream length and the stream count of each shape. See also
:ref:`gen-properties`.

References
----------

J. K. Salmon, M. A. Moraes, R. O. Dror and D. E. Shaw, *Parallel Random
Numbers: As Easy as 1, 2, 3* (SC '11). See :doc:`/references`.
