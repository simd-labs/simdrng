References
==========

Sources by generator family
----------------------------

Each family follows one source. For ChaCha, the tests also compare the output
with an independent implementation.

Xoshiro256++ and SplitMix64:

- D. Blackman and S. Vigna, *Scrambled Linear Pseudorandom Number Generators*,
  ACM Transactions on Mathematical Software (2021).
  https://vigna.di.unimi.it/papers.php#BlVSLPNG. The design of the
  scrambled-linear family and of the ``++`` scrambler.
- S. Vigna, https://prng.di.unimi.it/. The PRNG shootout, the SplitMix64
  seeding recommendation and the ``uniform()`` conversion.

ChaCha 8 / 12 / 20:

- D. J. Bernstein, *ChaCha, a variant of Salsa20*.
  https://cr.yp.to/chacha.html.
- `Monocypher <https://monocypher.org/>`_: an independent ChaCha20
  implementation. Only the tests use it.

Philox (2×32, 4×32, 2×64, 4×64):

- J. K. Salmon, M. A. Moraes, R. O. Dror, D. E. Shaw,
  *Parallel Random Numbers: As Easy as 1, 2, 3*, SC '11.

The guides refer to the sections below for periods, scrambling, seeding and the
``double`` conversion.

.. _choosing-a-generator:

Choosing a generator
--------------------

Vigna (https://prng.di.unimi.it/) separates all-purpose and special-purpose
generators. simdrng adds the two counter-based families to this view:

- xoshiro256++ is the all-purpose default. Vigna recommends it as the general
  64-bit generator: large state, passes all known statistical tests, fast, not
  cryptographically secure.
- SplitMix64 is for seeding only, as Vigna recommends (see :ref:`seeding`).
- Philox (Salmon et al.) gives counter-based streams: each work item gets a
  disjoint stream from its index, with no coordination. It fits GPU kernels and
  parallel Monte Carlo.
- ChaCha (Bernstein) is a stream cipher. The round count (8 / 12 / 20) sets the
  security margin against the speed.

.. _gen-properties:

Generator properties
--------------------

.. list-table::
   :header-rows: 1
   :widths: 26 18 56

   * - Generator
     - Period
     - Notes
   * - xoshiro256++
     - 2\ :sup:`256` − 1
     - ``jump()``, ``mid_jump()`` and ``long_jump()`` advance 2\ :sup:`128`,
       2\ :sup:`160` and 2\ :sup:`192` steps, for non-overlapping parallel
       streams.
   * - SplitMix64
     - 2\ :sup:`64`
     - Seeding only. Vigna: *"We suggest to use SplitMix64 to initialize
       the state of our generators starting from a 64-bit seed."* simdrng uses
       it to expand a 64-bit seed into the state of the other generators.
   * - ChaCha (8 / 12 / 20)
     - 2\ :sup:`64` blocks per (key, nonce)
     - Stream-cipher core. The 64-bit block counter sets the period for one
       (key, nonce) pair.
   * - Philox (2×32, 4×32, 2×64, 4×64)
     - 2\ :sup:`N·W` blocks
     - Counter-based. Streams with different high counter words are disjoint
       (``Philox::stream``).

.. _scrambling:

Scrambling and equidistribution
--------------------------------

xoshiro256++ is a scrambled-linear generator. A linear engine over GF(2), the
``xoshiro`` state transition, gives the period and the equidistribution. A
non-linear scrambler on the output hides the linear artifacts that test
batteries such as BigCrush find. The ``++`` scrambler is
``rotl(s0 + s3, 23) + s0``. Blackman and Vigna show that the output then passes
the full test suites, at a cost of a few instructions for each call.

.. _seeding:

Seeding
-------

A low-entropy state propagates slowly through a linear map, so a small integer
is a bad direct seed for a scrambled-linear generator. simdrng expands every
64-bit seed with SplitMix64, as https://prng.di.unimi.it/ recommends:

   *"We suggest to use a SplitMix64 generator … to fill the state of our
   generators starting from a 64-bit seed, as research has shown that
   initialization must be performed with a generator radically different in
   nature from the one initialized."*

Thus ``0`` and ``1`` are good seeds in simdrng. SplitMix64 also makes the
Philox and ChaCha keys from their seeds.

.. _uniform-doubles:

Uniform doubles in ``[0, 1)``
-----------------------------

``uniform()`` converts a 64-bit output ``x`` to a double with

.. code-block:: cpp

   static_cast<double>(x >> 11) * 0x1.0p-53;   // (x >> 11) · 2⁻⁵³

following the rationale on https://prng.di.unimi.it/#remarks:

   *"This conversion guarantees that all dyadic rationals of the form k / 2⁻⁵³
   will be equally likely."*

The right shift keeps the top 53 bits: the conversion *"prefers the high bits
of x (usually, a good idea)"*. The high bits of xoshiro-class generators have
the best statistical quality.

.. _reference-impls:

Reference implementations
-------------------------

The tests compare simdrng with the reference code of the authors:

- ``splitmix64.c`` and ``xoshiro256plusplus.c`` from https://prng.di.unimi.it/,
  public domain (CC0), by David Blackman and Sebastiano Vigna.
- ChaCha20 from `Monocypher <https://monocypher.org/>`_.

Only the tests and the benchmarks use these files. The installed library does
not contain them.
