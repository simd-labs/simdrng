SplitMix64
==========

SplitMix64 (Steele) is a small 64-bit generator: a Weyl sequence (the state
increases by the golden-ratio constant at each call) followed by a mix function.
Its period is 2\ :sup:`64`.

simdrng uses SplitMix64 to expand a 64-bit seed into the state of the other
generators, as Vigna recommends. Thus low-entropy seeds (``0``, ``1``, ...)
give good start states. Use it directly to make several 64-bit seeds from one
seed. For random streams, use :doc:`xoshiro`, :doc:`philox` or :doc:`chacha`.

SplitMix64 is scalar only: it seeds the other generators and does not make bulk
output.

.. code-block:: cpp

   #include <simdrng/splitmix.hpp>

   simdrng::SplitMix sm(seed);
   std::uint64_t a = sm();            // a derived seed
   std::uint64_t b = sm();            // the next derived seed

References
----------

The seeding recommendation is from S. Vigna (https://prng.di.unimi.it/), quoted
under :ref:`seeding`. See :doc:`/references`.
