simdrng
=======

``simdrng`` has C++17 random number generators with scalar and SIMD
implementations, and Python bindings that return ``numpy.random.Generator``
objects. The ``*SIMD`` types select the widest SIMD tier of the CPU at run time
through `xsimd <https://github.com/xtensor-stack/xsimd>`_ dispatch, so one
binary runs on all CPUs of an architecture.

Project links
-------------

- Source: https://github.com/DiamonDinoia/simdrng
- Benchmarks (CI-generated charts): https://github.com/DiamonDinoia/simdrng/tree/benchmark-results
- Compiler Explorer links: https://github.com/DiamonDinoia/simdrng/tree/godbolt-links

Choosing a generator
--------------------

- xoshiro256++ is the default. Vigna recommends it as the all-purpose 64-bit
  generator: fast, passes all known statistical tests, not cryptographically
  secure. See :doc:`guides/xoshiro`.
- Philox gives counter-based streams: stream ``i`` starts at a known counter,
  with no coordination between work items. See :doc:`guides/philox`.
- ChaCha 8 / 12 / 20 is a cipher core. See :doc:`guides/chacha`.
- SplitMix64 expands a 64-bit seed into the state of the other generators. See
  :doc:`guides/splitmix`.

:ref:`choosing-a-generator` gives the reasons.

Quick start
-----------

.. code-block:: cpp

   #include <simdrng/xoshiro.hpp>

   simdrng::Xoshiro rng(42);          // seed
   std::uint64_t x = rng();           // next 64-bit value
   double u = rng.uniform();          // double in [0, 1)

All generators meet ``UniformRandomBitGenerator``, so ``<random>``
distributions accept them. Xoshiro, ChaCha and Philox also have ``uniform()``,
a faster way to get a ``double`` in ``[0, 1)``.

Start with :doc:`install` and the :doc:`examples`. The
`GPU streams <https://github.com/DiamonDinoia/simdrng/blob/main/readme.md#gpu-streams>`_
section of the readme has the CUDA code, the ``stream(seed, i)`` factories and
the multi-node streams.

.. toctree::
   :maxdepth: 2
   :caption: Getting Started

   install
   examples
   benchmarks

.. toctree::
   :maxdepth: 1
   :caption: Guides

   guides/xoshiro
   guides/chacha
   guides/philox
   guides/splitmix

.. toctree::
   :maxdepth: 2
   :caption: API

   api_cpp
   api_python

.. toctree::
   :maxdepth: 1
   :caption: Reference

   references

Indices
-------

* :ref:`genindex`
* :ref:`search`
