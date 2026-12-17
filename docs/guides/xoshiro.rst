Xoshiro256++
============

xoshiro256++ is the all-purpose 64-bit generator of Blackman and Vigna: a
scrambled-linear generator with a period of 2\ :sup:`256` − 1. It is the default
choice when the application does not need cryptographic quality or counter-based
streams (for those, see :doc:`philox`).

Types
-----

.. list-table::
   :header-rows: 1
   :widths: 26 30 44

   * - Type
     - Header
     - Use
   * - ``XoshiroScalar``
     - ``<simdrng/xoshiro_scalar.hpp>``
     - Scalar, ``constexpr``, no dependencies, CUDA device code.
   * - ``XoshiroSIMD``
     - ``<simdrng/xoshiro_simd.hpp>``
     - SIMD tier selected at run time (needs ``SIMDRNG_DISPATCH=ON``).
   * - ``XoshiroNative``
     - ``<simdrng/xoshiro_simd.hpp>``
     - SIMD with the ISA of the build flags, for example ``-march=native``.

``simdrng::Xoshiro`` (``<simdrng/xoshiro.hpp>``) is ``XoshiroSIMD`` when the
library is built with ``SIMDRNG_DISPATCH=ON``, else ``XoshiroNative``.

``XoshiroSIMD`` and ``XoshiroNative`` run 8 xoshiro256++ lanes on every ISA.
Lane ``i`` is the seed state jumped ``i`` times, and each step outputs lanes 0
to 7 in order. Thus one seed gives the same stream on every CPU. This stream is
not the ``XoshiroScalar`` stream.

.. code-block:: cpp

   #include <simdrng/xoshiro.hpp>

   simdrng::Xoshiro rng(42);          // seed, expanded with SplitMix64
   std::uint64_t x = rng();           // next 64-bit value
   double u = rng.uniform();          // double in [0, 1)

The SIMD types fill an internal cache with SIMD batches. ``generate(buf, n)``
and ``fill_uniform(buf, n)`` write directly to the buffer.

Streams and jumps
-----------------

SplitMix64 expands the seed (see :doc:`splitmix`), so low-entropy seeds such as
``0`` give a good state. ``thread_id`` and ``cluster_id`` select
non-overlapping streams:

.. code-block:: cpp

   simdrng::Xoshiro rng(seed, thread_id, cluster_id);

Each cluster step is a ``long_jump()`` (2\ :sup:`192` steps). Each thread step
is a ``jump()`` (2\ :sup:`128` steps) in ``XoshiroScalar`` and a ``mid_jump()``
(2\ :sup:`160` steps) in the SIMD types, because their 8 lanes start
2\ :sup:`128` steps apart. See :ref:`gen-properties`.

``jump(n)`` advances the state by exactly ``n`` steps, for any ``n`` in
``[0, 2^64)``. It computes ``x^n mod P(x)`` by square-and-multiply in
GF(2)[x]. ``jump(pow2{e})`` advances by 2\ :sup:`e`, also past 2\ :sup:`64`;
``jump(pow2{128})`` equals ``jump()``.

.. code-block:: cpp

   rng.jump(offset);                 // skip `offset` outputs in O(log offset)
   rng.jump(simdrng::pow2{200});     // skip 2^200 outputs
   rng.jump(simdrng::pow2{128});     // same as rng.jump()

References
----------

D. Blackman and S. Vigna, *Scrambled Linear Pseudorandom Number Generators*,
and https://prng.di.unimi.it/. See :doc:`/references`.
