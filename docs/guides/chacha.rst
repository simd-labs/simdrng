ChaCha
======

ChaCha is the stream-cipher core of Bernstein (a variant of Salsa20), used here
as a counter-based generator. Each 64-byte block is a function of a 256-bit key,
a 64-bit block counter and a 64-bit nonce, after ``R`` rounds. simdrng has
ChaCha8, ChaCha12 and ChaCha20.

ChaCha has the statistical quality of a cipher. ChaCha12 and ChaCha20 are the
cryptographic round counts; ChaCha8 is faster with less margin. The same
``(key, counter, nonce)`` gives the same stream. For fast non-cryptographic
output, :doc:`xoshiro` is faster.

The seed constructor makes the key from a 64-bit seed with SplitMix64, so that
key has at most 64 bits of entropy. For cryptographic use, give a random
256-bit key.

Types
-----

.. list-table::
   :header-rows: 1
   :widths: 30 30 40

   * - Type
     - Header
     - Use
   * - ``ChaCha<R>``
     - ``<simdrng/chacha.hpp>``
     - Scalar, no dependencies, CUDA device code. Takes a 256-bit key.
   * - ``ChaChaSIMD<R>``, ``ChaCha8SIMD`` ...
     - ``<simdrng/chacha_simd.hpp>``
     - SIMD tier selected at run time. Also takes a seed.
   * - ``ChaChaNative<R>``, ``ChaCha20Native`` ...
     - ``<simdrng/chacha_simd.hpp>``
     - SIMD with the ISA of the build flags. Also takes a seed.

.. code-block:: cpp

   #include <simdrng/chacha_simd.hpp>

   simdrng::ChaCha20SIMD rng(42);     // seed, counter = 0, nonce = 0
   std::uint64_t x = rng();
   double u = rng.uniform();

The scalar type takes ``ChaCha<20> rng(key, counter, nonce)``.

Streams
-------

For one ``(key, nonce)``, the 64-bit block counter gives a period of
2\ :sup:`64` blocks. A different nonce gives a different stream:
``ChaCha<R>::stream(key, i)`` uses ``i`` as the nonce. Use an even ``R``: for
odd ``R``, the scalar type does ``R + 1`` rounds and the SIMD types do
``R - 1``. See :ref:`gen-properties`.

References
----------

D. J. Bernstein, *ChaCha, a variant of Salsa20* (https://cr.yp.to/chacha.html).
The tests compare the ChaCha20 output with
`Monocypher <https://monocypher.org/>`_. See :doc:`/references`.
