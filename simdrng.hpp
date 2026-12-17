/* Auto-generated single-header for simdrng.
 * Do not edit directly.
 *
 * poet is inlined; xsimd is kept as an external <xsimd/...> include, so
 * compile with the xsimd headers available (installed, or the Compiler
 * Explorer xsimd library). The *Native generators (XoshiroNative,
 * Philox4x64Native, ...) work header-only. The runtime-dispatch types
 * (XoshiroSIMD/Philox*SIMD and the default simdrng::Xoshiro alias) need the
 * compiled libsimdrng.a and are not available from this header alone.
 */

#ifndef SIMDRNG_SINGLE_HEADER_HPP
#define SIMDRNG_SINGLE_HEADER_HPP

// BEGIN_FILE: simdrng.hpp

// Umbrella header for the simdrng public API. This is also the entry point the
// single-header amalgamation (tools/amalgamate.py) inlines from.

/* Begin inline (quoted): version.hpp */
// BEGIN_FILE: version.hpp

// Auto-generated from version.hpp.in by CMake (GenerateVersion.cmake).
// Do not edit by hand; edit the top-level VERSION file instead.

#define SIMDRNG_VERSION_MAJOR 0
#define SIMDRNG_VERSION_MINOR 0
#define SIMDRNG_VERSION_PATCH 2

// Full version string, including a `-dev.N+g<sha>` suffix on untagged builds.
#define SIMDRNG_VERSION_STRING "0.0.2-dev.174+g0491afe"

// Numeric encoding (MAJOR * 10000 + MINOR * 100 + PATCH) for comparisons.
#define SIMDRNG_VERSION \
  (SIMDRNG_VERSION_MAJOR * 10000 + SIMDRNG_VERSION_MINOR * 100 + SIMDRNG_VERSION_PATCH)
// END_FILE: version.hpp
/* End inline (quoted): version.hpp */

/* Begin inline (quoted): chacha.hpp */
// BEGIN_FILE: chacha.hpp

#include <array>
#include <cstdint>
#include <limits>

/* Begin inline (quoted): macros.hpp */
// BEGIN_FILE: macros.hpp

// GCC and clang force inlining only in optimized code, as MSVC does (/Ob0, the /Od
// default, ignores __forceinline). At -O0 it only makes huge functions: GCC ASan
// use-after-scope then takes more than 20 minutes for one Philox dispatch TU.
// nvcc device passes keep it: ptxas optimizes them at any host -O level.
#if (defined(__GNUC__) || defined(__clang__)) && (defined(__OPTIMIZE__) || defined(__CUDA_ARCH__))
#define SIMDRNG_GNU_FORCE_INLINE
#endif

#if defined(_MSC_VER)
#define SIMDRNG_ALWAYS_INLINE __forceinline
#elif defined(SIMDRNG_GNU_FORCE_INLINE)
#define SIMDRNG_ALWAYS_INLINE inline __attribute__((always_inline))
#else
#define SIMDRNG_ALWAYS_INLINE inline
#endif

// Lambda call-operators can't take the `inline` keyword, so force-inlining a
// lambda body (e.g. a poet::static_for callable) needs the bare attribute. GCC
// otherwise outlines and clones heavy generic-lambda bodies per instantiation.
// MSVC /std:c++17 rejects the lambda attribute in templates (C2416); /std:c++20 takes it.
#if defined(_MSC_VER) && _MSVC_LANG >= 202002L
#define SIMDRNG_ALWAYS_INLINE_LAMBDA [[msvc::forceinline]]
#elif defined(SIMDRNG_GNU_FORCE_INLINE)
#define SIMDRNG_ALWAYS_INLINE_LAMBDA __attribute__((always_inline))
#else
#define SIMDRNG_ALWAYS_INLINE_LAMBDA
#endif

#if defined(SIMDRNG_GNU_FORCE_INLINE)
#define SIMDRNG_FLATTEN __attribute__((flatten))
#else
#define SIMDRNG_FLATTEN
#endif

#if defined(_MSC_VER)
#define SIMDRNG_RESTRICT __restrict
#elif defined(__GNUC__) || defined(__clang__)
#define SIMDRNG_RESTRICT __restrict__
#else
#define SIMDRNG_RESTRICT
#endif

#if defined(_MSC_VER)
#define SIMDRNG_NEVER_INLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define SIMDRNG_NEVER_INLINE __attribute__((cold, noinline))
#else
#define SIMDRNG_NEVER_INLINE
#endif

// Host+device callable marker for the scalar generator headers; empty where no
// device compiler is in play. HIP reuses it unchanged.
#if defined(__CUDACC__) || defined(__HIPCC__)
#define SIMDRNG_HD __host__ __device__
#else
#define SIMDRNG_HD
#endif

// Device-safe spellings for std:: constexpr pieces. Under nvcc a constexpr
// __host__ function called from device code compiles to a silent trap, so the
// device paths use builtins (simdrng_bit_cast) and simdrng::array.
#include <array>
#include <cstddef>
#include <cstring>
#include <type_traits>

// [[likely]] / [[unlikely]] are C++20. GCC and nvcc also take them in C++17; clang does
// with a -Wc++20-attribute-extensions warning, silenced here. Other C++17 compilers get no hint.
#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L) ||                                        \
    (defined(__GNUC__) && !defined(__clang__))
#define SIMDRNG_LIKELY [[likely]]
#define SIMDRNG_UNLIKELY [[unlikely]]
#elif defined(__clang__)
#define SIMDRNG_LIKELY                                                                                                 \
  _Pragma("clang diagnostic push") _Pragma("clang diagnostic ignored \"-Wc++20-attribute-extensions\"")                \
      [[likely]] _Pragma("clang diagnostic pop")
#define SIMDRNG_UNLIKELY                                                                                               \
  _Pragma("clang diagnostic push") _Pragma("clang diagnostic ignored \"-Wc++20-attribute-extensions\"")                \
      [[unlikely]] _Pragma("clang diagnostic pop")
#else
#define SIMDRNG_LIKELY
#define SIMDRNG_UNLIKELY
#endif

// __builtin_bit_cast in any language mode and in device code: GCC >= 11, clang, nvcc, hipcc,
// and MSVC >= 19.28 (VS 2019 16.8, which has no __has_builtin). libstdc++ and libc++ std::bit_cast wrap it.
#ifdef __has_builtin
#if __has_builtin(__builtin_bit_cast)
#define SIMDRNG_BUILTIN_BIT_CAST
#endif
#endif
#if defined(_MSC_VER) && _MSC_VER >= 1928 && !defined(__clang__)
#define SIMDRNG_BUILTIN_BIT_CAST
#endif

// True for an array type (std::array, simdrng::array) of unsigned integers.
template <class A, class = void> struct simdrng_uint_array : std::false_type {};
template <class A>
struct simdrng_uint_array<A, std::void_t<typename A::value_type>> : std::is_unsigned<typename A::value_type> {};

// A function template, not a macro: template arguments carry commas.
template <class To, class From> SIMDRNG_HD constexpr To simdrng_bit_cast(const From &v) noexcept {
#if defined(SIMDRNG_BUILTIN_BIT_CAST)
  return __builtin_bit_cast(To, v);
#else
  // shortcut: GCC 10 has no __builtin_bit_cast; drop this branch when GCC 10
  // support ends. memcpy is not a constant expression, so arrays of unsigned
  // words (the constexpr stream factories) repack byte by byte, little-endian.
  static_assert(sizeof(To) == sizeof(From) && std::is_trivially_copyable_v<To> && std::is_trivially_copyable_v<From>);
  if constexpr (simdrng_uint_array<To>::value && simdrng_uint_array<From>::value) {
    static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "the GCC 10 bit_cast fallback is little-endian only");
    using T = typename To::value_type;
    using F = typename From::value_type;
    To to{};
    for (std::size_t k = 0; k < sizeof(To); ++k) {
      const auto byte = static_cast<T>((v[k / sizeof(F)] >> (8 * (k % sizeof(F)))) & 0xFFu);
      to[k / sizeof(T)] |= static_cast<T>(byte << (8 * (k % sizeof(T))));
    }
    return to;
  } else {
    To to;
    std::memcpy(&to, &v, sizeof(To));
    return to;
  }
#endif
}

namespace simdrng {
/**
 * @brief Rotates the bits of an unsigned integer to the left.
 * @tparam T Unsigned integer type.
 * @param x The value to rotate.
 * @param k The number of bits to rotate left.
 * @return The rotated value. Defined for all @p k; the count is taken modulo
 *         the bit width.
 */
template <class T> SIMDRNG_HD constexpr T rotl(T x, int k) noexcept {
  static_assert(std::is_unsigned_v<T>, "rotl requires unsigned integral type");
  constexpr int width = static_cast<int>(sizeof(T) * 8);
  k &= (width - 1);
  return (x << k) | (x >> ((width - k) & (width - 1)));
}
} // namespace simdrng

// One array type for every translation unit, nvcc or host. std::array's
// constexpr members are host-only under strict nvcc (a runtime call traps),
// and a cuda::std::array alias mangles as a different type than std::array,
// which is an ODR hazard in mixed nvcc/host builds. Layout matches
// std::array<T, N>, so simdrng_bit_cast converts at std::array boundaries.
namespace simdrng {
template <class T, std::size_t N> struct array {
  using value_type = T;
  using size_type = std::size_t;
  using reference = T &;
  using const_reference = const T &;
  using pointer = T *;
  using const_pointer = const T *;
  using iterator = T *;
  using const_iterator = const T *;

  T m_data[N];

  SIMDRNG_HD constexpr reference operator[](size_type i) noexcept { return m_data[i]; }
  SIMDRNG_HD constexpr const_reference operator[](size_type i) const noexcept { return m_data[i]; }
  SIMDRNG_HD static constexpr size_type size() noexcept { return N; }
  SIMDRNG_HD constexpr pointer data() noexcept { return m_data; }
  SIMDRNG_HD constexpr const_pointer data() const noexcept { return m_data; }
  SIMDRNG_HD constexpr iterator begin() noexcept { return m_data; }
  SIMDRNG_HD constexpr const_iterator begin() const noexcept { return m_data; }
  SIMDRNG_HD constexpr iterator end() noexcept { return m_data + N; }
  SIMDRNG_HD constexpr const_iterator end() const noexcept { return m_data + N; }
};

template <class T, std::size_t N>
SIMDRNG_HD constexpr bool operator==(const array<T, N> &a, const array<T, N> &b) noexcept {
  for (std::size_t i = 0; i < N; ++i) {
    if (!(a[i] == b[i])) {
      return false;
    }
  }
  return true;
}
} // namespace simdrng

// simdrng ships as a STATIC library (and header-only public API). The per-arch
// dispatch-functor instantiations and the out-of-line XoshiroSIMD ctor need
// external linkage so the explicit instantiations resolve at static-link time,
// but they are implementation details and must NOT be re-exported from a shared
// object that links the static lib (e.g. the Python extension, which should
// export only its module init). Mark them hidden; MSVC static libs don't export
// without dllexport, so nothing is needed there.
#if defined(__GNUC__) || defined(__clang__)
#define SIMDRNG_LOCAL __attribute__((visibility("hidden")))
#else
#define SIMDRNG_LOCAL
#endif

// Runtime SIMD dispatch. When 1, the *SIMD types dispatch over the compiled
// per-arch tiers (portable, set by the CMake SIMDRNG_DISPATCH option, which
// propagates this via a PUBLIC compile definition). Default 0: no tiers are
// built and the default aliases resolve to the native (xsimd::best_arch) types.
#ifndef SIMDRNG_DISPATCH
#define SIMDRNG_DISPATCH 0
#endif

// Architecture detection
#if defined(__x86_64__) || defined(_M_X64)
#define SIMDRNG_ARCH_X86_64 1
#elif defined(__aarch64__) || defined(_M_ARM64)
#define SIMDRNG_ARCH_AARCH64 1
#elif defined(__riscv) && (__riscv_xlen == 64)
#define SIMDRNG_ARCH_RISCV64 1
#endif
// END_FILE: macros.hpp
/* End inline (quoted): macros.hpp */

namespace simdrng {

/**
 * @class ChaCha
 * @brief ChaCha stream-cipher core repurposed as a counter-based RNG.
 *
 * Each 64-byte block is produced by running @p R rounds of the ChaCha
 * quarter-round over a 4x4 state matrix built from a 256-bit key, a 64-bit
 * counter and a 64-bit nonce, then adding the original matrix. Because the
 * block is a pure function of (key, counter, nonce), streams are reproducible
 * and seekable: bumping the counter selects the next non-overlapping block.
 *
 * @tparam R Number of rounds (default 20, i.e. ChaCha20; always rounded up to
 *           an even number since odd and even rounds are issued in pairs).
 */
template <std::uint8_t R = 20> class ChaCha {

protected:
  static constexpr auto MATRIX_WORDCOUNT = std::uint8_t{16};
  static constexpr auto KEY_WORDCOUNT = std::uint8_t{8};

public:
  using result_type = std::uint64_t;
  using input_word = std::uint64_t;
  using matrix_word = std::uint32_t;
  using matrix_type = std::array<matrix_word, MATRIX_WORDCOUNT>;
  using result_cache_type = std::array<result_type, MATRIX_WORDCOUNT / 2>;

  /**
   * @brief Smallest value operator() can return.
   * @return 0.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept {
    return (std::numeric_limits<result_type>::min)();
  }

  /**
   * @brief Largest value operator() can return.
   * @return 2^64 - 1.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept {
    return (std::numeric_limits<result_type>::max)();
  }

  /**
   * @brief Construct a scalar ChaCha generator with given key, counter and nonce
   * @param key A 256-bit key, divided up into eight 32-bit words.
   * @param counter Initial value of the counter.
   * @param nonce Initial value of the nonce.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr explicit ChaCha(const std::array<matrix_word, KEY_WORDCOUNT> &key,
                                                             const input_word counter, const input_word nonce) noexcept
      : m_state{} {
    // First four words (i.e. top-row) are always the same constants
    // They spell out "expand 2-byte k" in ASCII (little-endian)
    m_state[0] = 0x61707865;
    m_state[1] = 0x3320646e;
    m_state[2] = 0x79622d32;
    m_state[3] = 0x6b206574;

    const auto key_words = simdrng_bit_cast<simdrng::array<matrix_word, KEY_WORDCOUNT>>(key);
    for (auto i = 0; i < 8; ++i) {
      m_state[4 + i] = key_words[i];
    }

    // ChaCha assumes little-endianness
    m_state[12] = static_cast<matrix_word>(counter & 0xFFFFFFFF);
    m_state[13] = static_cast<matrix_word>(counter >> 32);
    m_state[14] = static_cast<matrix_word>(nonce & 0xFFFFFFFF);
    m_state[15] = static_cast<matrix_word>(nonce >> 32);
  }

  /**
   * @brief Per-thread stream constructor. The stream index becomes the nonce,
   * so streams are disjoint by construction for a given key and each stream
   * keeps the full counter range. O(1).
   * @param key A 256-bit key, divided up into eight 32-bit words.
   * @param stream_index The stream (thread) index.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE static constexpr ChaCha stream(const simdrng::array<matrix_word, KEY_WORDCOUNT> &key,
                                                                  const input_word stream_index) noexcept {
    // Per-thread length: 2^64 blocks = 2^67 outputs; 2^64 disjoint streams.
    return ChaCha{simdrng_bit_cast<std::array<matrix_word, KEY_WORDCOUNT>>(key), 0, stream_index};
  }

  /**
   * @brief Generates the next 64-bit output.
   * @return The next 64-bit output.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr result_type operator()() noexcept { return next_result(); }

  /**
   * @brief Generates a uniform random number in the range [0, 1).
   * @return A uniform random number.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr double uniform() noexcept {
    return static_cast<double>(operator()() >> 11) * 0x1.0p-53;
  }

  /**
   * @brief Generates the next 64-byte ChaCha block.
   * @return The next 64-byte ChaCha block.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr matrix_type block() noexcept {
    if (m_result_index < m_result_cache.size()) {
      auto cached_block = results_to_block(m_result_cache);
      m_result_index = static_cast<std::uint8_t>(m_result_cache.size());
      return simdrng_bit_cast<matrix_type>(cached_block);
    }
    return simdrng_bit_cast<matrix_type>(next_block());
  }

  /**
   * @brief Returns the state of the generator; a 4x4 matrix.
   * @return State of the generator.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr matrix_type getState() const noexcept {
    auto state = m_state;
    if (m_result_index < m_result_cache.size()) {
      const input_word counter = (static_cast<input_word>(state[13]) << 32) | static_cast<input_word>(state[12]);
      const input_word current_counter = counter - 1;
      state[12] = static_cast<matrix_word>(current_counter & 0xFFFFFFFF);
      state[13] = static_cast<matrix_word>(current_counter >> 32);
    }
    return simdrng_bit_cast<matrix_type>(state);
  }

  /// @brief Returns the index of the next output within the cached block (8: no block cached).
  SIMDRNG_HD std::uint8_t result_index() const noexcept { return m_result_index; }

private:
  // Internal state is the one device-safe array type; matrix_type and
  // result_cache_type stay std::array at the public boundary (as at 85cc841).
  using state_type = simdrng::array<matrix_word, MATRIX_WORDCOUNT>;
  using cache_type = simdrng::array<result_type, MATRIX_WORDCOUNT / 2>;

  state_type m_state;
  cache_type m_result_cache{};
  std::uint8_t m_result_index = static_cast<std::uint8_t>(m_result_cache.size());

  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE void quarter_round(state_type &m, const unsigned int a,
                                                                       const unsigned int b, const unsigned int c,
                                                                       const unsigned int d) noexcept {
    m[a] += m[b];
    m[d] ^= m[a];
    m[d] = simdrng::rotl(m[d], 16);
    m[c] += m[d];
    m[b] ^= m[c];
    m[b] = simdrng::rotl(m[b], 12);
    m[a] += m[b];
    m[d] ^= m[a];
    m[d] = simdrng::rotl(m[d], 8);
    m[c] += m[d];
    m[b] ^= m[c];
    m[b] = simdrng::rotl(m[b], 7);
  }

  SIMDRNG_HD constexpr SIMDRNG_ALWAYS_INLINE void inc_counter() noexcept {
    if (++m_state[12] == 0) {
      ++m_state[13];
    }
  }

  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE cache_type block_to_results(const state_type &block) noexcept {
    return simdrng_bit_cast<cache_type>(block);
  }

  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE state_type results_to_block(const cache_type &results) noexcept {
    return simdrng_bit_cast<state_type>(results);
  }

  SIMDRNG_HD constexpr SIMDRNG_ALWAYS_INLINE result_type next_result() noexcept {
    if (m_result_index >= m_result_cache.size()) SIMDRNG_UNLIKELY {
      m_result_cache = block_to_results(next_block());
      m_result_index = 0;
    }
    return m_result_cache[m_result_index++];
  }

  /**
   * @brief Returns the next output from the generator, then increases state's counter by 1.
   * @return The output for the current internal state.
   */
  SIMDRNG_HD SIMDRNG_FLATTEN constexpr SIMDRNG_ALWAYS_INLINE state_type next_block() noexcept {
    state_type x = m_state;

    // Note that we perform both an odd and even round at the same time.
    // As a result the amount of rounds performed is always rounded up to an even number.
    for (auto i = 0; i < R; i += 2) {
      // Odd round
      quarter_round(x, 0, 4, 8, 12);
      quarter_round(x, 1, 5, 9, 13);
      quarter_round(x, 2, 6, 10, 14);
      quarter_round(x, 3, 7, 11, 15);

      // Even round
      quarter_round(x, 0, 5, 10, 15);
      quarter_round(x, 1, 6, 11, 12);
      quarter_round(x, 2, 7, 8, 13);
      quarter_round(x, 3, 4, 9, 14);
    }

    for (auto i = 0; i < MATRIX_WORDCOUNT; ++i) {
      x[i] += m_state[i];
    }

    inc_counter();

    return x;
  }
};

} // namespace simdrng
// END_FILE: chacha.hpp
/* End inline (quoted): chacha.hpp */
/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */
/* Begin inline (quoted): mwc64x32.hpp */
// BEGIN_FILE: mwc64x32.hpp
/*  Written in 2026 by Sebastiano Vigna (vigna@acm.org)

To the extent possible under law, the author has dedicated all copyright
and related and neighboring rights to this software to the public domain
worldwide.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR
IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

Ported to C++ by Marco Barbone. Original implementation by Sebastiano Vigna.
*/


#include <array>
#include <cstdint>
#include <limits>

/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */
/* Begin inline (quoted): splitmix.hpp */
// BEGIN_FILE: splitmix.hpp
/*  Written in 2014 originally by Guy Steele

To the extent possible under law, the author has dedicated all copyright
and related and neighboring rights to this software to the public domain
worldwide.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR
IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

Ported to C++ by Marco Barbone. Original implementation by Guy Steele.
*/


#include <cstdint>

/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */

namespace simdrng {

/**
 * @class SplitMix
 * @brief SplitMix64 — a fast 64-bit splittable generator used to seed the other engines.
 *
 * Given a single 64-bit seed it advances a Weyl sequence (the state is bumped by
 * the golden-ratio constant 0x9e3779b97f4a7c15 each call) and applies an
 * avalanche mix, producing a well-distributed stream of 64-bit values. simdrng
 * uses it to expand a user seed into the larger state of the other generators,
 * so that even low-entropy seeds (e.g. 0 or 1) yield sound starting states.
 */
class SplitMix {
public:
  /**
   * @brief Constructs the generator from a 64-bit seed state.
   * @param state The initial 64-bit state.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr explicit SplitMix(const std::uint64_t state) noexcept : m_state(state) {}

  /**
   * @brief Per-thread stream constructor. Thread @p stream_index owns the 2^32
   * consecutive values starting at output stream_index * 2^32 + 1 of the seed
   * stream (state = seed + i * 2^32 * gamma). O(1).
   * @param state The initial 64-bit seed state.
   * @param stream_index The stream (thread) index.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE static constexpr SplitMix stream(const std::uint64_t state,
                                                                    const std::uint64_t stream_index) noexcept {
    // Streams are distinct for stream_index < 2^32 (the Weyl orbit is 2^64 long).
    return SplitMix{state + (stream_index << 32) * GAMMA};
  }

  /**
   * @brief Advances the state and returns the next 64-bit value.
   * @return The next 64-bit output.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr std::uint64_t operator()() noexcept {
    std::uint64_t z = (m_state += GAMMA);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9;
    z = (z ^ (z >> 27)) * 0x94d049bb133111eb;
    return z ^ (z >> 31);
  }

  /**
   * @brief Smallest value operator() can return.
   * @return 0.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE std::uint64_t(min)() noexcept { return std::uint64_t{0}; }

  /**
   * @brief Largest value operator() can return.
   * @return 2^64 - 1.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE std::uint64_t(max)() noexcept {
    return static_cast<std::uint64_t>(~std::uint64_t{0});
  }

  /**
   * @brief Returns the current 64-bit state.
   * @return The current state.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr std::uint64_t getState() const noexcept { return m_state; }

  /**
   * @brief Restores the state, e.g. when resuming a saved stream.
   * @param state The state to restore.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void setState(std::uint64_t state) noexcept { m_state = state; }

private:
  /// The golden-ratio increment of the Weyl sequence.
  static constexpr std::uint64_t GAMMA = 0x9e3779b97f4a7c15;

  std::uint64_t m_state;
};

} // namespace simdrng
// END_FILE: splitmix.hpp
/* End inline (quoted): splitmix.hpp */

namespace simdrng {

/**
 * @class MWC64X32
 * @brief MWC64X/32 — a Marsaglia multiply-with-carry generator with a 32-bit
 * output and a period of approximately 2^63.
 *
 * The state (x, c) simulates a multiplicative LCG modulo 0xfff145f7ffffffff,
 * and the output is x xored with the carry. Each step costs one 64-bit
 * multiplication and one addition, so the generator suits register-scarce
 * environments (e.g. GPUs).
 * Reference implementation: Sebastiano Vigna's MWC64X_32.c (public domain),
 * https://prng.di.unimi.it/MWC64X_32.c
 */
class MWC64X32 {
public:
  using result_type = std::uint32_t;
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept { return result_type{0}; }
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept {
    return static_cast<result_type>(~result_type{0});
  }

  /**
   * @brief Constructs the MWC64X32 generator from a 64-bit seed.
   * @param seed The seed value.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr explicit MWC64X32(const std::uint64_t seed) noexcept : m_x{}, m_c(1) {
    // Vigna's seeding rule: c = 1, x = the low 32 bits of the first SplitMix64 output.
    m_x = static_cast<result_type>(SplitMix{seed}());
  }

  /**
   * @brief Per-thread stream constructor. Thread @p stream_index starts at the
   * base state jumped by stream_index * 2^32 outputs, computed in
   * O(log stream_index) as (A1^(2^32))^stream_index mod MOD.
   * @param seed The seed value.
   * @param stream_index The stream (thread) index.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE static constexpr MWC64X32 stream(const std::uint64_t seed,
                                                                    const std::uint64_t stream_index) noexcept {
    // Per-thread length: 2^32 values; at most 2^31 streams fit the ~2^63 period.
    MWC64X32 g{seed};
    g.jump_mul(powmod(JUMP_MUL, stream_index));
    return g;
  }

  /**
   * @brief Advances the state and returns the next 32-bit value.
   * @return The next 32-bit output.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr result_type operator()() noexcept { return next(); }

  /**
   * @brief Returns the state of the generator.
   * @return The state as {x, c}.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr simdrng::array<result_type, 2> getState() const noexcept {
    return {m_x, m_c};
  }

  /**
   * @brief Restores the state, e.g. when resuming a saved stream.
   * @param state The state to restore, as {x, c}.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void setState(const simdrng::array<result_type, 2> &state) noexcept {
    m_x = state[0];
    m_c = state[1];
  }

  /**
   * @brief Returns the size of the state array.
   * @return The size of the state array.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE result_type stateSize() noexcept { return 2; }

  /**
   * @brief Jump function for the generator. It is equivalent to 2^32 calls to next().
   * It can be used to generate 2^31 non-overlapping subsequences for parallel computations.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void jump() noexcept { jump_mul(JUMP_MUL); }

  /**
   * @brief Long-jump function for the generator. It is equivalent to 2^48 calls to next().
   * It can be used to generate 2^15 starting points, from each of which jump() will
   * generate 2^16 non-overlapping subsequences for parallel distributed computations.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void long_jump() noexcept { jump_mul(0x7b046c7221442678); }

  /**
   * @brief Arbitrary jump-ahead: advances the state by exactly @p n calls to next().
   * Computes A1^n mod MOD on the fly; for a meaningful jump, n should stay below the
   * period (approximately 2^63). Overload of jump(); the no-argument jump() remains
   * the fixed 2^32 stride.
   * @param n The number of steps to jump ahead.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void jump(std::uint64_t n) noexcept { jump_mul(powmod(A1, n)); }

private:
  std::uint32_t m_x{};
  std::uint32_t m_c{};

  /// MWC_A1 from Vigna's reference: the inverse of 2^32 modulo MOD.
  static constexpr std::uint64_t A1 = 0xfff145f8ULL;
  /// The prime modulus MOD = A1 * 2^32 - 1 of the simulated LCG.
  static constexpr std::uint64_t MOD = (A1 << 32) - 1ULL;
  /// 2^64 - MOD. addmod folds a wrapped 64-bit sum by this amount (safe because MOD > 2^63).
  static constexpr std::uint64_t TWO64_MINUS_MOD = std::numeric_limits<std::uint64_t>::max() - MOD + 1ULL;
  /// A1^(2^32) mod MOD: the jump() stride multiplier (2^32 steps).
  static constexpr std::uint64_t JUMP_MUL = 0x1012f7168d155184;

  /**
   * @brief Advances the state once. Vigna's step, verbatim.
   * @return The next 32-bit output.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr result_type next() noexcept {
    const result_type result = m_x ^ m_c;
    const std::uint64_t t = A1 * static_cast<std::uint64_t>(m_x) + m_c;
    m_x = static_cast<result_type>(t);
    m_c = static_cast<result_type>(t >> 32);
    return result;
  }

  /**
   * @brief Multiplies the state, read as c * 2^32 + x, by r modulo MOD.
   * Each call to next() multiplies it by A1 modulo MOD (A1 * 2^32 = MOD + 1), so a
   * jump of n steps multiplies it by A1^n mod MOD (Vigna).
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void jump_mul(const std::uint64_t r) noexcept {
    const std::uint64_t s = mulmod(static_cast<std::uint64_t>(m_c) << 32 | m_x, r);
    m_x = static_cast<result_type>(s);
    m_c = static_cast<result_type>(s >> 32);
  }

  /// a^n mod MOD by square-and-multiply.
  SIMDRNG_HD static SIMDRNG_ALWAYS_INLINE constexpr std::uint64_t powmod(std::uint64_t a, std::uint64_t n) noexcept {
    std::uint64_t r = 1;
    while (n != 0U) {
      if ((n & 1U) != 0U) {
        r = mulmod(r, a);
      }
      n >>= 1;
      if (n != 0U) {
        a = mulmod(a, a);
      }
    }
    return r;
  }

  /// (x + y) mod MOD for x, y <= MOD, without __int128 (MSVC and CUDA device code).
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE std::uint64_t addmod(const std::uint64_t x,
                                                                         const std::uint64_t y) noexcept {
    std::uint64_t r = x + y;
    if (r < x) {
      r += TWO64_MINUS_MOD; // wrapped: the true sum is r + 2^64, which stays < MOD
    }
    if (r >= MOD) {
      r -= MOD;
    }
    return r;
  }

public:
  /// (a * b) mod MOD for any 64-bit a, b by shift-and-add (Russian peasant multiplication), without __int128.
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE std::uint64_t mulmod(std::uint64_t a, std::uint64_t b) noexcept {
    // addmod needs operands <= MOD; MOD > 2^63, so one subtraction reduces any 64-bit operand.
    if (a >= MOD) {
      a -= MOD;
    }
    if (b >= MOD) {
      b -= MOD;
    }
    std::uint64_t r = 0;
    std::uint64_t aa = a;
    while (b != 0U) {
      if ((b & 1U) != 0U) {
        r = addmod(r, aa);
      }
      b >>= 1;
      if (b != 0U) {
        aa = addmod(aa, aa);
      }
    }
    return r;
  }
};

} // namespace simdrng
// END_FILE: mwc64x32.hpp
/* End inline (quoted): mwc64x32.hpp */
/* Begin inline (quoted): philox.hpp */
// BEGIN_FILE: philox.hpp

#include <array>
#include <cstdint>
#include <limits>
#include <type_traits>

/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */

namespace simdrng {

namespace internal {

// Per-variant Philox constants, laid out as N/2-wide arrays so the round is a
// single data-driven loop (see Philox::single_round) rather than an N-specific
// branch:
//   MUL  - the per-lane multipliers (one per counter pair).
//   BUMP - the per-key Weyl increments applied each round.
//   PERM - the Philox output permutation: output pair j takes its high/low words
//          from the product of pair PERM[j]. This cross-wiring is what makes the
//          round a bijection; it is the only part that differs between 2x and 4x.
// Adding support for another N is purely adding a specialization here; the round
// code is already generic over N/2.
template <std::uint8_t N, std::uint8_t W> struct PhiloxConstants;

template <> struct PhiloxConstants<4, 32> {
  static constexpr simdrng::array<std::uint32_t, 2> MUL = {0xD2511F53, 0xCD9E8D57};
  static constexpr simdrng::array<std::uint32_t, 2> BUMP = {0x9E3779B9, 0xBB67AE85};
  static constexpr simdrng::array<std::uint8_t, 2> PERM = {1, 0};
};

template <> struct PhiloxConstants<2, 32> {
  static constexpr simdrng::array<std::uint32_t, 1> MUL = {0xD256D193};
  static constexpr simdrng::array<std::uint32_t, 1> BUMP = {0x9E3779B9};
  static constexpr simdrng::array<std::uint8_t, 1> PERM = {0};
};

template <> struct PhiloxConstants<4, 64> {
  static constexpr simdrng::array<std::uint64_t, 2> MUL = {0xD2E7470EE14C6C93ULL, 0xCA5A826395121157ULL};
  static constexpr simdrng::array<std::uint64_t, 2> BUMP = {0x9E3779B97F4A7C15ULL, 0xBB67AE8584CAA73BULL};
  static constexpr simdrng::array<std::uint8_t, 2> PERM = {1, 0};
};

template <> struct PhiloxConstants<2, 64> {
  static constexpr simdrng::array<std::uint64_t, 1> MUL = {0xD2B74407B1CE6E93ULL};
  static constexpr simdrng::array<std::uint64_t, 1> BUMP = {0x9E3779B97F4A7C15ULL};
  static constexpr simdrng::array<std::uint8_t, 1> PERM = {0};
};

} // namespace internal

/**
 * @class Philox
 * @brief Philox counter-based RNG (Salmon et al., "Parallel Random Numbers: As
 * Easy as 1, 2, 3", SC11).
 *
 * Philox is a counter-based generator: each output block is a keyed bijection of
 * an incrementing counter, so an arbitrary stream position can be computed
 * directly with no sequential dependency. That makes it a natural fit for
 * parallel / GPU-style workloads where each work item derives its own
 * non-overlapping sub-stream with stream(seed, index).
 *
 * @tparam N Number of counter words per block (2 or 4).
 * @tparam W Word width in bits (32 or 64).
 * @tparam R Number of rounds (default 10, the reference strength).
 */
template <std::uint8_t N = 4, std::uint8_t W = 32, std::uint8_t R = 10> class Philox {
  static_assert(N == 2 || N == 4, "Philox N must be 2 or 4");
  static_assert(W == 32 || W == 64, "Philox W must be 32 or 64");
  static_assert(R > 0, "Philox rounds must be > 0");

public:
  using result_type = std::uint64_t;
  using word_type = std::conditional_t<W == 32, std::uint32_t, std::uint64_t>;
  using counter_type = std::array<word_type, N>;
  using key_type = std::array<word_type, N / 2>;

  static constexpr auto RESULTS_PER_BLOCK = std::uint8_t{N * W / 64};
  using result_block_type = std::array<result_type, RESULTS_PER_BLOCK>;

  /**
   * @brief Smallest value operator() can return.
   * @return 0.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept {
    return (std::numeric_limits<result_type>::min)();
  }

  /**
   * @brief Largest value operator() can return.
   * @return 2^64 - 1.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept {
    return (std::numeric_limits<result_type>::max)();
  }

  /**
   * @brief Constructs the generator from a 64-bit seed and starting counter.
   * @param seed Expanded into the Philox key via SplitMix.
   * @param counter Initial counter (stream position); defaults to 0.
   */
  SIMDRNG_HD explicit SIMDRNG_ALWAYS_INLINE constexpr Philox(result_type seed, result_type counter = 0) noexcept
      : m_counter(simdrng_bit_cast<counter_state>(counter_from_uint64(counter))),
        m_key(simdrng_bit_cast<key_state>(seed_to_key(seed))) {}

  /**
   * @brief Constructs the generator from an explicit key and counter block.
   * @param key The Philox key (N/2 words).
   * @param counter The full counter block (N words).
   */
  SIMDRNG_HD explicit SIMDRNG_ALWAYS_INLINE constexpr Philox(const key_type &key, const counter_type &counter) noexcept
      : m_counter(simdrng_bit_cast<counter_state>(counter)), m_key(simdrng_bit_cast<key_state>(key)) {}

  /**
   * @brief Per-thread stream constructor. The stream index takes the top 64
   * counter bits (the top 32 for Philox2x32) and the low words hold the
   * per-thread position, so streams are disjoint by construction for a given
   * seed. O(1).
   * @param seed Expanded into the Philox key via SplitMix.
   * @param stream_index The stream (thread) index.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE Philox stream(result_type seed,
                                                                  std::uint64_t stream_index) noexcept {
    // Per-thread length: 2^(N*W-64) blocks * RESULTS_PER_BLOCK outputs;
    // Philox2x32 has a 32-bit index half, so 2^32 blocks = 2^32 outputs.
    counter_state ctr{};
    if constexpr (W == 32 && N == 4) {
      ctr[N - 2] = static_cast<word_type>(stream_index);
      ctr[N - 1] = static_cast<word_type>(stream_index >> 32);
    } else {
      ctr[N - 1] = static_cast<word_type>(stream_index);
    }
    // shortcut: the Philox2x32 index half is 32 bits, so an index >= 2^32 wraps to i mod 2^32 and streams repeat.
    return Philox{seed_to_key(seed), simdrng_bit_cast<counter_type>(ctr)};
  }

  /**
   * @brief Returns the next 64-bit output, generating a fresh block when the
   * current one is exhausted.
   * @return The next 64-bit output.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr result_type operator()() noexcept {
    if (m_result_index >= RESULTS_PER_BLOCK) SIMDRNG_UNLIKELY {
      m_result_cache = next_block();
      m_result_index = 0;
    }
    return m_result_cache[m_result_index++];
  }

  /**
   * @brief Generates a uniform random number in the range [0, 1).
   * @return A uniform random number.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr double uniform() noexcept {
    return static_cast<double>(operator()() >> 11) * 0x1.0p-53;
  }

  /**
   * @brief Returns the counter of the block the most recent output came from.
   * @return The current counter block (decremented past the in-flight block).
   */
  // std::array at the public boundary (as at 85cc841); the members hold the
  // internal simdrng::array and convert by value (the two storages differ).
  SIMDRNG_HD counter_type getCounter() const noexcept {
    if (m_result_index < RESULTS_PER_BLOCK) {
      counter_state ctr = m_counter;
      dec_counter(ctr);
      return simdrng_bit_cast<counter_type>(ctr);
    }
    return simdrng_bit_cast<counter_type>(m_counter);
  }

  /**
   * @brief Returns the Philox key.
   * @return The current key.
   */
  SIMDRNG_HD key_type getKey() const noexcept { return simdrng_bit_cast<key_type>(m_key); }

  /**
   * @brief Sets the counter and forces a fresh block on the next output.
   * @param ctr The counter block to seek to.
   */
  SIMDRNG_HD void setCounter(const counter_type &ctr) noexcept {
    m_counter = simdrng_bit_cast<counter_state>(ctr);
    m_result_index = RESULTS_PER_BLOCK;
  }

  /**
   * @brief Sets the key and forces a fresh block on the next output.
   * @param key The key to install.
   */
  SIMDRNG_HD void setKey(const key_type &key) noexcept {
    m_key = simdrng_bit_cast<key_state>(key);
    m_result_index = RESULTS_PER_BLOCK;
  }

  /**
   * @brief Returns the raw internal counter (for serialization).
   * @return The internal counter block, including the in-flight block.
   */
  SIMDRNG_HD counter_type getCounterForSerde() const noexcept { return simdrng_bit_cast<counter_type>(m_counter); }

  /**
   * @brief Restores both counter and key, forcing a fresh block next.
   * @param ctr The counter block.
   * @param key The key.
   */
  SIMDRNG_HD void setState(const counter_type &ctr, const key_type &key) noexcept {
    m_counter = simdrng_bit_cast<counter_state>(ctr);
    m_key = simdrng_bit_cast<key_state>(key);
    m_result_index = RESULTS_PER_BLOCK;
  }

  /// @brief Returns the cached output block (for serialization).
  SIMDRNG_HD result_block_type result_cache() const noexcept {
    return simdrng_bit_cast<result_block_type>(m_result_cache);
  }
  /// @brief Restores the cached output block (for serialization).
  SIMDRNG_HD void set_result_cache(const result_block_type &cache) noexcept {
    m_result_cache = simdrng_bit_cast<cache_state>(cache);
  }
  /// @brief Returns the index of the next output within the cached block.
  SIMDRNG_HD std::uint8_t result_index() const noexcept { return m_result_index; }
  /// @brief Restores the index of the next output within the cached block.
  SIMDRNG_HD void set_result_index(std::uint8_t idx) noexcept { m_result_index = idx; }

  /**
   * @brief Expands a 64-bit seed into a Philox key via SplitMix.
   * @param seed The user seed.
   * @return The derived key.
   */
  SIMDRNG_HD static constexpr key_type seed_to_key(result_type seed) noexcept {
    key_state key{};
    auto state = seed;
    auto splitmix = [&state]() -> std::uint64_t {
      state += 0x9e3779b97f4a7c15ULL;
      auto z = state;
      z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
      z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
      return z ^ (z >> 31);
    };
    if constexpr (W == 32) {
      auto z = splitmix();
      key[0] = static_cast<word_type>(z);
      if constexpr (N == 4) {
        key[1] = static_cast<word_type>(z >> 32);
      }
    } else {
      key[0] = static_cast<word_type>(splitmix());
      if constexpr (N == 4) {
        key[1] = static_cast<word_type>(splitmix());
      }
    }
    return simdrng_bit_cast<key_type>(key);
  }

  /**
   * @brief Packs a 64-bit counter into the N-word counter block.
   * @param counter The scalar counter value.
   * @return The counter block.
   */
  SIMDRNG_HD static constexpr counter_type counter_from_uint64(result_type counter) noexcept {
    counter_state ctr{};
    if constexpr (W == 32) {
      ctr[0] = static_cast<word_type>(counter & 0xFFFFFFFF);
      if constexpr (N >= 2) {
        ctr[1] = static_cast<word_type>(counter >> 32);
      }
    } else {
      ctr[0] = static_cast<word_type>(counter);
    }
    return simdrng_bit_cast<counter_type>(ctr);
  }

private:
  using C = internal::PhiloxConstants<N, W>;
  // Internal state is the one device-safe array type; counter_type, key_type
  // and result_block_type stay std::array at the public boundary (as at 85cc841).
  using counter_state = simdrng::array<word_type, N>;
  using key_state = simdrng::array<word_type, N / 2>;
  using cache_state = simdrng::array<result_type, RESULTS_PER_BLOCK>;

  counter_state m_counter;
  key_state m_key;
  cache_state m_result_cache{};
  std::uint8_t m_result_index = RESULTS_PER_BLOCK;

  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE void mulhilo(word_type a, word_type b, word_type &hi,
                                                                 word_type &lo) noexcept {
    if constexpr (W == 32) {
      auto product = static_cast<std::uint64_t>(a) * static_cast<std::uint64_t>(b);
      lo = static_cast<word_type>(product);
      hi = static_cast<word_type>(product >> 32);
    } else {
#if defined(__SIZEOF_INT128__)
      __extension__ typedef unsigned __int128 u128;
      auto product = static_cast<u128>(a) * static_cast<u128>(b);
      lo = static_cast<word_type>(product);
      hi = static_cast<word_type>(product >> 64);
#else
      constexpr std::uint64_t MASK32 = 0xFFFFFFFF;
      std::uint64_t a_lo = a & MASK32, a_hi = a >> 32;
      std::uint64_t b_lo = b & MASK32, b_hi = b >> 32;
      std::uint64_t p_ll = a_lo * b_lo;
      std::uint64_t p_lh = a_lo * b_hi;
      std::uint64_t p_hl = a_hi * b_lo;
      std::uint64_t p_hh = a_hi * b_hi;
      std::uint64_t mid = (p_ll >> 32) + (p_lh & MASK32) + (p_hl & MASK32);
      lo = (p_ll & MASK32) | (mid << 32);
      hi = p_hh + (p_lh >> 32) + (p_hl >> 32) + (mid >> 32);
#endif
    }
  }

  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE void single_round(counter_state &ctr, key_state &key) noexcept {
    // N/2 is a compile-time constant, so these loops fully unroll; they stay
    // constexpr and keep this scalar header free of any SIMD/poet dependency.
    constexpr std::uint8_t PAIRS = N / 2;
    // shortcut: indexing the static constexpr C::MUL/PERM/BUMP with a runtime j
    // takes the host object's address, which traps in device code; copy to
    // constexpr locals first, upgrade when nvcc folds static member reads.
    constexpr simdrng::array<word_type, PAIRS> MUL = C::MUL;
    constexpr simdrng::array<std::uint8_t, PAIRS> PERM = C::PERM;
    constexpr simdrng::array<word_type, PAIRS> BUMP = C::BUMP;
    simdrng::array<word_type, PAIRS> hi{};
    simdrng::array<word_type, PAIRS> lo{};
    for (std::uint8_t j = 0; j < PAIRS; ++j) {
      mulhilo(MUL[j], ctr[2 * j], hi[j], lo[j]);
    }
    counter_state out{};
    for (std::uint8_t j = 0; j < PAIRS; ++j) {
      const auto s = PERM[j];
      out[2 * j] = hi[s] ^ ctr[2 * j + 1] ^ key[j];
      out[2 * j + 1] = lo[s];
    }
    ctr = out;
    for (std::uint8_t j = 0; j < PAIRS; ++j) {
      key[j] += BUMP[j];
    }
  }

  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE counter_state philox_rounds(counter_state ctr,
                                                                                key_state key) noexcept {
    for (std::uint8_t i = 0; i < R; ++i) {
      single_round(ctr, key);
    }
    return ctr;
  }

  SIMDRNG_HD constexpr SIMDRNG_ALWAYS_INLINE void inc_counter() noexcept {
    for (std::uint8_t i = 0; i < N; ++i) {
      if (++m_counter[i] != 0)
        break;
    }
  }

  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE void dec_counter(counter_state &ctr) noexcept {
    for (std::uint8_t i = 0; i < N; ++i) {
      if (ctr[i]-- != 0)
        break;
    }
  }

  SIMDRNG_HD SIMDRNG_FLATTEN constexpr SIMDRNG_ALWAYS_INLINE cache_state next_block() noexcept {
    auto output = philox_rounds(m_counter, m_key);
    inc_counter();
    return simdrng_bit_cast<cache_state>(output);
  }
};

/// @brief Philox4x32-10: four 32-bit counter words, 10 rounds (the common default).
using Philox4x32 = Philox<4, 32, 10>;
/// @brief Philox2x32-10: two 32-bit counter words, 10 rounds.
using Philox2x32 = Philox<2, 32, 10>;
/// @brief Philox4x64-10: four 64-bit counter words, 10 rounds (widest stream).
using Philox4x64 = Philox<4, 64, 10>;
/// @brief Philox2x64-10: two 64-bit counter words, 10 rounds.
using Philox2x64 = Philox<2, 64, 10>;

} // namespace simdrng
// END_FILE: philox.hpp
/* End inline (quoted): philox.hpp */
/* Begin inline (quoted): splitmix.hpp */
/* Skipped already inlined: splitmix.hpp */
/* End inline (quoted): splitmix.hpp */
/* Begin inline (quoted): xoshiro_scalar.hpp */
// BEGIN_FILE: xoshiro_scalar.hpp
/*  Written in 2019 by David Blackman and Sebastiano Vigna (vigna@acm.org)

To the extent possible under law, the author has dedicated all copyright
and related and neighboring rights to this software to the public domain
worldwide.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR
IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

Ported to C++, vectorized, and optimized by Marco Barbone.
Original implementation by David Blackman and Sebastiano
Vigna.
*/


#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */
/* Begin inline (quoted): splitmix.hpp */
/* Skipped already inlined: splitmix.hpp */
/* End inline (quoted): splitmix.hpp */

namespace simdrng {

namespace detail {

/// 4×u64 jump polynomial: bit i (LSB-first) = coefficient of x^i.
using jump_poly_t = simdrng::array<std::uint64_t, 4>;

/// Low 256 coefficients of the degree-256 characteristic polynomial P(x) of the
/// xoshiro256 linear core (the x^256 term is implicit). Identical for ++/** —
/// the scrambler does not touch the linear core. Generated and cross-checked by
/// devel/xoshiro_coeffs.py against the published 2^128/2^160/2^192 constants.
inline constexpr jump_poly_t CHARPOLY = {0x9d116f2bb0f0f001, 0x0280002bcefd1a5e, 0x04b4edcf26259f85,
                                         0x0003c03c3f3ecb19};

/// Multiply a degree-<256 polynomial by x modulo P(x), in place: shift the
/// 256-bit value left by one bit across the 4 little-endian words; if the
/// x^256 term appears, reduce by XOR-ing CHARPOLY (since x^256 ≡ P(x) - x^256).
SIMDRNG_HD constexpr void poly_mul_x_mod(jump_poly_t &p) noexcept {
  const std::uint64_t carry = p[3] >> 63;
  p[3] = (p[3] << 1) | (p[2] >> 63);
  p[2] = (p[2] << 1) | (p[1] >> 63);
  p[1] = (p[1] << 1) | (p[0] >> 63);
  p[0] = p[0] << 1;
  if (carry) {
    p[0] ^= CHARPOLY[0];
    p[1] ^= CHARPOLY[1];
    p[2] ^= CHARPOLY[2];
    p[3] ^= CHARPOLY[3];
  }
}

/// Multiply two degree-<256 polynomials modulo P(x). Horner over a's bits from
/// x^255 down to x^0: ×x then conditional XOR of b.
SIMDRNG_HD constexpr jump_poly_t polymul_mod(const jump_poly_t &a, const jump_poly_t &b) noexcept {
  jump_poly_t r{};
  for (int w = 3; w >= 0; --w) {
    for (int bit = 63; bit >= 0; --bit) {
      poly_mul_x_mod(r);
      if ((a[static_cast<std::size_t>(w)] >> bit) & 1U) {
        r[0] ^= b[0];
        r[1] ^= b[1];
        r[2] ^= b[2];
        r[3] ^= b[3];
      }
    }
  }
  return r;
}

/// Jump polynomial for an arbitrary count: x^n mod P(x) via square-and-multiply
/// in GF(2)[x]. Pure integer code ⇒ usable in constant expressions.
SIMDRNG_HD constexpr jump_poly_t jump_poly_n(std::uint64_t n) noexcept {
  jump_poly_t result = {1, 0, 0, 0}; // x^0
  jump_poly_t base = {2, 0, 0, 0};   // x^1
  while (n != 0) {
    if ((n & 1U) != 0U) {
      result = polymul_mod(result, base);
    }
    n >>= 1;
    if (n != 0) {
      base = polymul_mod(base, base);
    }
  }
  return result;
}

/// Jump polynomial for a power-of-two count: x^(2^e) mod P(x), i.e. squaring x
/// e times. Reaches strides up to 2^255 that don't fit a uint64 step count.
/// ord_2(2^256-1) = 256, so strides repeat with period 256 in e — every
/// distinct power-of-two stride is e in [0, 255]; larger e is redundant and
/// would loop e times, so it is rejected rather than silently spun on.
SIMDRNG_HD constexpr jump_poly_t jump_poly_pow2(std::uint64_t e) noexcept {
  assert(e < 256 && "pow2 jump exponent must be < 256 (larger strides repeat)");
  jump_poly_t p = {2, 0, 0, 0}; // x = x^(2^0)
  for (std::uint64_t i = 0; i < e; ++i) {
    p = polymul_mod(p, p);
  }
  return p;
}

/// base^n mod P(x) by square-and-multiply in GF(2)[x].
SIMDRNG_HD constexpr jump_poly_t polypow_mod(const jump_poly_t &base, std::uint64_t n) noexcept {
  jump_poly_t result = {1, 0, 0, 0}; // x^0
  jump_poly_t b = base;
  while (n != 0) {
    if ((n & 1U) != 0U) {
      result = polymul_mod(result, b);
    }
    n >>= 1;
    if (n != 0) {
      b = polymul_mod(b, b);
    }
  }
  return result;
}

/// The fixed jump() stride as a polynomial: x^(2^128) mod P(x), the published
/// xoshiro256++ jump constants. Returned by value so device code never takes
/// the address of a namespace-scope object.
SIMDRNG_HD constexpr jump_poly_t poly_2_128() noexcept {
  return {0x180ec6d33cfd0aba, 0xd5a61266f0c9392c, 0xa9582618e03fc9aa, 0x39abdc4529b1661c};
}

} // namespace detail

/// Tag for a power-of-two jump: jump(pow2{e}) advances the generator by 2^e
/// outputs, the same convention as the fixed jump()/mid_jump()/long_jump()
/// strides (2^128 / 2^160 / 2^192).
struct pow2 {
  std::uint64_t exponent;
};

/**
 * @class XoshiroScalar
 * @brief A class implementing the XoshiroScalar random number generator.
 */
class XoshiroScalar {
public:
  using result_type = std::uint64_t;
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept { return result_type{0}; }
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept {
    return static_cast<result_type>(~result_type{0});
  }

  /**
   * @brief Constructs the XoshiroScalar generator with a given seed.
   * @param seed The seed value.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr explicit XoshiroScalar(const result_type seed) noexcept : m_state{} {
    SplitMix splitmix{seed};
    for (auto &element : m_state) {
      element = splitmix();
    }
  }

  /**
   * @brief Constructs the XoshiroScalar generator with a given seed and thread ID.
   * @param seed The seed value.
   * @param thread_id The thread ID.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr explicit XoshiroScalar(const result_type seed,
                                                                    const result_type thread_id) noexcept
      : XoshiroScalar(seed) {
    for (result_type i = 0; i < thread_id; ++i) {
      jump();
    }
  }

  /**
   * @brief Constructs the XoshiroScalar generator with a given seed and thread ID.
   * @param seed The seed value.
   * @param thread_id The thread ID.
   * @param cluster_id The cluster ID.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr explicit XoshiroScalar(const result_type seed, const result_type thread_id,
                                                                    const result_type cluster_id) noexcept
      : XoshiroScalar(seed, thread_id) {
    for (result_type i = 0; i < cluster_id; ++i) {
      long_jump();
    }
  }

  /**
   * @brief Per-thread stream constructor. Thread @p stream_index starts at the
   * base state jumped by stream_index * 2^128 outputs, computed in
   * O(log stream_index) as (x^(2^128))^stream_index mod P(x). Streams are
   * disjoint: each holds 2^128 values and there are 2^128 streams.
   * @param seed The seed value.
   * @param stream_index The stream (thread) index.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE XoshiroScalar stream(const result_type seed,
                                                                         const std::uint64_t stream_index) noexcept {
    XoshiroScalar g{seed};
    g.apply_jump_poly(detail::polypow_mod(detail::poly_2_128(), stream_index));
    return g;
  }

  /**
   * @brief Generates the next random number.
   * @return The next random number.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr result_type operator()() noexcept { return next(); }

  /**
   * @brief Generates a uniform random number in the range [0, 1).
   * @return A uniform random number.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr double(uniform)() noexcept {
    return static_cast<double>(next() >> 11) * 0x1.0p-53;
  }

  /**
   * @brief Returns the state of the generator.
   * @return The state of the generator.
   */
  // std::array at the public boundary (as at 85cc841); m_state is the internal
  // simdrng::array, converted by value since the two storages differ.
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr std::array<result_type, 4> getState() const noexcept {
    return simdrng_bit_cast<std::array<result_type, 4>>(m_state);
  }
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void setState(const std::array<result_type, 4> &state) noexcept {
    m_state = simdrng_bit_cast<simdrng::array<result_type, 4>>(state);
  }

  /**
   * @brief Returns the size of the state array.
   * @return The size of the state array.
   */
  SIMDRNG_HD static constexpr SIMDRNG_ALWAYS_INLINE result_type stateSize() noexcept { return 4; }

  /**
   * @brief Jump function for the generator. It is equivalent to 2^128 calls to next().
   * It can be used to generate 2^128 non-overlapping subsequences for simd computations.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void jump() noexcept { apply_jump_poly(detail::poly_2_128()); }

  /**
   * @brief Jump function for the generator. It is equivalent to 2^160 calls to next().
   * It can be used to generate 2^96 non-overlapping subsequences for parallel computations.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void mid_jump() noexcept {
    apply_jump_poly({0xc04b4f9c5d26c200, 0x69e6e6e431a2d40b, 0x4823b45b89dc689c, 0xf567382197055bf0});
  }

  /**
   * @brief Long-jump function for the generator. It is equivalent to 2^192 calls to next().
   * It can be used to generate 2^64 starting points, from each of which jump() will generate 2^64 non-overlapping
   * subsequences for parallel distributed computations.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void long_jump() noexcept {
    apply_jump_poly({0x76e15d3efefdcbbf, 0xc5004e441c522fb3, 0x77710069854ee241, 0x39109bb02acbe635});
  }

  /**
   * @brief Arbitrary jump-ahead: advances the state by exactly @p n calls to next().
   * Computes the jump polynomial x^n mod P(x) on the fly, so any offset in [0, 2^64) works.
   * Overload of jump(); the no-argument jump() remains the fixed 2^128 stride.
   * @param n The number of steps to jump ahead.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void jump(std::uint64_t n) noexcept {
    apply_jump_poly(detail::jump_poly_n(n));
  }

  /**
   * @brief Power-of-two jump-ahead: advances the state by exactly 2^p.exponent calls to next().
   * Reaches strides too large for the uint64 step count (e.g. jump(pow2{128}) == jump()).
   * @param p The exponent (as a pow2 tag) of the 2^e stride.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void jump(pow2 p) noexcept {
    apply_jump_poly(detail::jump_poly_pow2(p.exponent));
  }

private:
  simdrng::array<result_type, 4> m_state;

  /**
   * @brief Applies a jump polynomial to the state: sets the state to poly(T) · state, where T is the
   * linear transition. Shared by all jump variants — they differ only in how the polynomial is obtained.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr void apply_jump_poly(const detail::jump_poly_t &poly) noexcept {
    result_type s0 = 0;
    result_type s1 = 0;
    result_type s2 = 0;
    result_type s3 = 0;
    for (const auto word : poly)
      for (auto b = 0; b < 64; b++) {
        if ((word & result_type{1} << b) != 0U) {
          s0 ^= m_state[0];
          s1 ^= m_state[1];
          s2 ^= m_state[2];
          s3 ^= m_state[3];
        }
        next();
      }
    m_state[0] = s0;
    m_state[1] = s1;
    m_state[2] = s2;
    m_state[3] = s3;
  }

  /**
   * @brief Generates the next state of the generator.
   * @return The next state.
   */
  SIMDRNG_HD SIMDRNG_ALWAYS_INLINE constexpr result_type next() noexcept {
    const auto result = simdrng::rotl(m_state[0] + m_state[3], 23) + m_state[0];
    const auto t_shift = m_state[1] << 17;

    m_state[2] ^= m_state[0];
    m_state[3] ^= m_state[1];
    m_state[1] ^= m_state[2];
    m_state[0] ^= m_state[3];

    m_state[2] ^= t_shift;
    m_state[3] = simdrng::rotl(m_state[3], 45);

    return result;
  }
};

} // namespace simdrng
// END_FILE: xoshiro_scalar.hpp
/* End inline (quoted): xoshiro_scalar.hpp */

/* Begin inline (quoted): chacha_simd.hpp */
// BEGIN_FILE: chacha_simd.hpp

#include <array>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <type_traits>

/* Begin inline (angle): poet.hpp */
// BEGIN_FILE: poet.hpp

/// \file poet.hpp
/// \brief Umbrella header for the public POET API.

// clang-format off
// macros.hpp comes first: the other headers use its macros. undef_macros.hpp comes last: it removes them.
// NOLINTBEGIN(llvm-include-order)
/* Begin inline (angle): macros.hpp */
// BEGIN_FILE: macros.hpp

/// \file macros.hpp
/// \brief Compiler-specific macros for portability and optimization.

// --- POET_CPLUSPLUS ---
/// The language standard in effect. MSVC leaves `__cplusplus` at 199711L
/// unless `/Zc:__cplusplus` is passed, so testing it directly hides C++20
/// code paths from MSVC users.
#ifdef _MSVC_LANG
#define POET_CPLUSPLUS _MSVC_LANG// NOLINT(cppcoreguidelines-macro-usage)
#else
#define POET_CPLUSPLUS __cplusplus// NOLINT(cppcoreguidelines-macro-usage)
#endif

// --- POET_UNREACHABLE ---
/// Marks a code path as unreachable. UB if reached at runtime.
/// Prefers std::unreachable when the library probe says it exists (C++23
/// only on this matrix); gcc and clang expand it to __builtin_unreachable.
/// <utility> is included at the definition site so the probe does not
/// depend on transitive includes.
#include <utility>

#if defined(__cpp_lib_unreachable) && __cpp_lib_unreachable >= 202202L
#define POET_UNREACHABLE() std::unreachable()// NOLINT(cppcoreguidelines-macro-usage)
#elif defined(__GNUC__) || defined(__clang__)
#define POET_UNREACHABLE() __builtin_unreachable()// NOLINT(cppcoreguidelines-macro-usage)
#elif defined(_MSC_VER)
#define POET_UNREACHABLE() __assume(false)// NOLINT(cppcoreguidelines-macro-usage)
#else
#define POET_UNREACHABLE() \
    do {                   \
    } while (false)// NOLINT(cppcoreguidelines-macro-usage)
#endif

// --- POET_FORCEINLINE ---
/// Forces function inlining regardless of compiler heuristics.
#ifdef _MSC_VER
#define POET_FORCEINLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define POET_FORCEINLINE inline __attribute__((always_inline))
#else
#define POET_FORCEINLINE inline
#endif

// --- POET_ALWAYS_INLINE_LAMBDA ---
/// Forces inlining of a lambda's call operator, after the parameter list.
/// Attribute syntax is the only form the call operator accepts.
/// GCC 15+ / Clang 22+: assign an attributed generic lambda to a variable
/// before passing it to a template function.
#if defined(_MSC_VER) && !defined(__clang__)
#define POET_ALWAYS_INLINE_LAMBDA [[msvc::forceinline]]
#elif defined(__GNUC__) || defined(__clang__)
#define POET_ALWAYS_INLINE_LAMBDA __attribute__((always_inline))
#else
#define POET_ALWAYS_INLINE_LAMBDA
#endif

// --- POET_NOINLINE_FLATTEN ---
/// Keeps a function out of its caller (register isolation) while inlining
/// everything it calls. Without `flatten`, GCC's ISRA pass clones each functor
/// `operator()` out of line, reloading its constants per call; clang needs none.
#ifdef _MSC_VER
#define POET_NOINLINE_FLATTEN __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define POET_NOINLINE_FLATTEN __attribute__((noinline, flatten))
#else
#define POET_NOINLINE_FLATTEN
#endif

// --- POET_LIKELY / POET_UNLIKELY ---
/// Branch prediction hints. Use for conditions true/false >95% of the time.
#if defined(__GNUC__) || defined(__clang__)
#define POET_LIKELY(x) __builtin_expect(!!(x), 1)// NOLINT(cppcoreguidelines-macro-usage)
#define POET_UNLIKELY(x) __builtin_expect(!!(x), 0)// NOLINT(cppcoreguidelines-macro-usage)
#else
#define POET_LIKELY(x) (x)// NOLINT(cppcoreguidelines-macro-usage)
#define POET_UNLIKELY(x) (x)// NOLINT(cppcoreguidelines-macro-usage)
#endif

// --- POET_IF_LIKELY / POET_IF_UNLIKELY ---
/// Statement-position branch hints as `if` headers: `POET_IF_UNLIKELY(c)`
/// stands for `if (c) [[unlikely]]`. At C++20+ the standard statement
/// attribute hints the branch; below it the condition carries the expression
/// builtin. Gated on the language level only: __has_cpp_attribute(likely)
/// answers 201803L already at C++17 on GCC 13/16 and Clang 23, where Clang
/// under -Wpedantic -Werror rejects the attribute as a C++20 extension.
#if POET_CPLUSPLUS >= 202002L
#define POET_IF_LIKELY(cond) if (cond) [[likely]]// NOLINT(cppcoreguidelines-macro-usage)
#define POET_IF_UNLIKELY(cond) if (cond) [[unlikely]]// NOLINT(cppcoreguidelines-macro-usage)
#else
#define POET_IF_LIKELY(cond) if (POET_LIKELY(cond))// NOLINT(cppcoreguidelines-macro-usage)
#define POET_IF_UNLIKELY(cond) if (POET_UNLIKELY(cond))// NOLINT(cppcoreguidelines-macro-usage)
#endif

// --- poet::detail::count_trailing_zeros ---
/// Counts trailing zero bits of a std::size_t. UB if value is 0.
/// Own guard: re-inclusion after undef_macros.hpp must define it only once.
#ifndef POET_COUNT_TRAILING_ZEROS_DEFINED
#define POET_COUNT_TRAILING_ZEROS_DEFINED

#include <cstddef>

#if POET_CPLUSPLUS >= 202002L
#include <bit>
#elif defined(_MSC_VER)
#include <intrin.h>
#endif

namespace poet::detail {

#if POET_CPLUSPLUS >= 202002L

constexpr auto count_trailing_zeros(std::size_t value) noexcept -> unsigned int {
    return static_cast<unsigned int>(std::countr_zero(value));
}

#elif defined(__GNUC__) || defined(__clang__)

constexpr auto count_trailing_zeros(std::size_t value) noexcept -> unsigned int {
    static_assert(sizeof(std::size_t) <= sizeof(unsigned long long), "unsupported std::size_t width");
    if constexpr (sizeof(std::size_t) <= sizeof(unsigned int)) {
        return static_cast<unsigned int>(__builtin_ctz(static_cast<unsigned int>(value)));
    } else {
        return static_cast<unsigned int>(__builtin_ctzll(static_cast<unsigned long long>(value)));
    }
}

#elif defined(_MSC_VER)

inline auto count_trailing_zeros(std::size_t value) noexcept -> unsigned int {
    unsigned long index = 0;
#if defined(_WIN64)
    _BitScanForward64(&index, static_cast<unsigned __int64>(value));
#else
    _BitScanForward(&index, static_cast<unsigned long>(value));
#endif
    return static_cast<unsigned int>(index);
}

#else

/// Portable fallback, width-agnostic. Reached only on C++17 compilers other
/// than GCC/Clang/MSVC, once per `dynamic_for` call with a non-constant
/// power-of-two stride.
constexpr auto count_trailing_zeros(std::size_t value) noexcept -> unsigned int {
    unsigned int count = 0;
    while ((value & std::size_t{ 1 }) == 0) {
        value >>= 1;
        ++count;
    }
    return count;
}

#endif

}// namespace poet::detail

#endif// POET_COUNT_TRAILING_ZEROS_DEFINED

// --- Optimization level detection ---
#if defined(__OPTIMIZE__) && !defined(__OPTIMIZE_SIZE__)
#define POET_HIGH_OPTIMIZATION 1// NOLINT(cppcoreguidelines-macro-usage)
#elif defined(_MSC_VER) && !defined(_DEBUG) && defined(NDEBUG)
#define POET_HIGH_OPTIMIZATION 1// NOLINT(cppcoreguidelines-macro-usage)
#else
#define POET_HIGH_OPTIMIZATION 0// NOLINT(cppcoreguidelines-macro-usage)
#endif

// --- POET_HOT_LOOP ---
/// Marks hot-path functions for aggressive optimization and inlining.
#if defined(__GNUC__) || defined(__clang__)
#define POET_HOT_LOOP inline __attribute__((hot, always_inline))
#elif defined(_MSC_VER)
#define POET_HOT_LOOP __forceinline
#else
#define POET_HOT_LOOP inline
#endif

// --- POET_NO_UNROLL ---
/// Keeps the compiler from unrolling the loop that follows, `-funroll-loops`
/// included. Clang first: it also defines `__GNUC__`. MSVC has no such pragma.
#ifdef __clang__
#define POET_NO_UNROLL _Pragma("clang loop unroll(disable)")
#elif defined(__GNUC__)
#define POET_NO_UNROLL _Pragma("GCC unroll 1")
#else
#define POET_NO_UNROLL
#endif

// --- POET_IS_CONSTANT ---
/// True when the optimizer knows `x` after inlining. MSVC has no such query and
/// answers true, which leaves a runtime test in place.
#if defined(__GNUC__) || defined(__clang__)
#define POET_IS_CONSTANT(x) __builtin_constant_p(x)// NOLINT(cppcoreguidelines-macro-usage)
#else
#define POET_IS_CONSTANT(x) true// NOLINT(cppcoreguidelines-macro-usage)
#endif

// --- POET_PUSH_OPTIMIZE / POET_POP_OPTIMIZE ---
/// Register-allocator tuning for hot paths, in push/pop pairs. Active only
/// when the build already optimizes for speed; it never raises the
/// optimization level. MSVC gets /Ogt; clang cannot enable optimizations via
/// pragma. Opt out with -DPOET_DISABLE_PUSH_OPTIMIZE.
#ifndef POET_DISABLE_PUSH_OPTIMIZE
#if defined(__GNUC__) && !defined(__clang__)
#if POET_HIGH_OPTIMIZATION
// Cheap vector cost model lets SLP pack unrolled accumulators; without the width pin GCC 13/14 drop to 128-bit under
// AVX2. Width flags are machine flags: `target`, not `optimize`, scoped to the push/pop.
#define POET_PUSH_OPTIMIZE_BASE_                                                                              \
    _Pragma("GCC push_options") _Pragma("GCC optimize(\"-fira-hoist-pressure\")")                             \
      _Pragma("GCC optimize(\"-fno-ira-share-spill-slots\")") _Pragma("GCC optimize(\"-frename-registers\")") \
        _Pragma("GCC optimize(\"-fvect-cost-model=cheap\")")

#if defined(__AVX512F__)
#define POET_PUSH_VECTOR_WIDTH_ _Pragma("GCC target(\"prefer-vector-width=512\")")
#elif defined(__AVX2__) || defined(__AVX__)
#define POET_PUSH_VECTOR_WIDTH_ _Pragma("GCC target(\"prefer-vector-width=256\")")
#elif defined(__ARM_FEATURE_SVE_BITS) && __ARM_FEATURE_SVE_BITS > 0
#define POET_PUSH_SVE_BITS_STR_(x) #x
#define POET_PUSH_SVE_BITS_VAL_(x) POET_PUSH_SVE_BITS_STR_(x)
#define POET_PUSH_VECTOR_WIDTH_ \
    _Pragma("GCC target(\"sve-vector-bits=" POET_PUSH_SVE_BITS_VAL_(__ARM_FEATURE_SVE_BITS) "\")")
#else
#define POET_PUSH_VECTOR_WIDTH_
#endif

#define POET_PUSH_OPTIMIZE POET_PUSH_OPTIMIZE_BASE_ POET_PUSH_VECTOR_WIDTH_
#define POET_POP_OPTIMIZE _Pragma("GCC pop_options")
#else
#define POET_PUSH_OPTIMIZE
#define POET_POP_OPTIMIZE
#endif
#elif defined(_MSC_VER)
// /RTC1 is incompatible with /O2, so the optimize pragma applies to non-debug builds only.
#ifndef _DEBUG
#define POET_PUSH_OPTIMIZE __pragma(optimize("gt", on))
#define POET_POP_OPTIMIZE __pragma(optimize("", on))
#else
#define POET_PUSH_OPTIMIZE
#define POET_POP_OPTIMIZE
#endif
#else
#define POET_PUSH_OPTIMIZE
#define POET_POP_OPTIMIZE
#endif
#else
#define POET_PUSH_OPTIMIZE
#define POET_POP_OPTIMIZE
#endif

// --- C++20 Feature Detection ---
#if POET_CPLUSPLUS >= 202002L
#define POET_CPP20_CONSTEVAL consteval
#else
#define POET_CPP20_CONSTEVAL constexpr
#endif

// POET_DISPATCH_SET_INLINE_ — GCC 13/16 outline the dispatch_set match chain (constprop/ISRA clones);
// clang inlines it on its own, so the hint is GCC-only.
#if defined(__GNUC__) && !defined(__clang__)
#define POET_DISPATCH_SET_INLINE_ POET_FORCEINLINE// NOLINT(cppcoreguidelines-macro-usage)
#else
#define POET_DISPATCH_SET_INLINE_// NOLINT(cppcoreguidelines-macro-usage)
#endif

// POET_DISPATCH_ENTRY_INLINE_ — GCC 13 alone outlines the variadic entry:
// annotated, GCC 16 perturbs loop rotation (+1.2..+2.8% measured), clang 23 leaves the 1D thunks outlined.
#if defined(__GNUC__) && __GNUC__ == 13 && !defined(__clang__)
#define POET_DISPATCH_ENTRY_INLINE_ POET_FORCEINLINE// NOLINT(cppcoreguidelines-macro-usage)
#else
#define POET_DISPATCH_ENTRY_INLINE_// NOLINT(cppcoreguidelines-macro-usage)
#endif

// END_FILE: macros.hpp
/* End inline (angle): macros.hpp */
/* Begin inline (angle): version.hpp */
// BEGIN_FILE: version.hpp

/// \file version.hpp
/// \brief POET version macros and constants.
///
/// Generated from version.hpp.in by cmake/GenerateVersion.cmake.
/// Do not edit by hand; re-run CMake configure or cmake -P cmake/GenerateVersion.cmake.

// NOLINTBEGIN(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum,modernize-macro-to-enum)
#define POET_VERSION_MAJOR 0
#define POET_VERSION_MINOR 0
#define POET_VERSION_PATCH 3
#define POET_VERSION_STRING "0.0.3"
#define POET_VERSION_FULL "0.0.3"
// NOLINTEND(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum,modernize-macro-to-enum)

namespace poet {

inline constexpr int version_major = POET_VERSION_MAJOR;
inline constexpr int version_minor = POET_VERSION_MINOR;
inline constexpr int version_patch = POET_VERSION_PATCH;
inline constexpr const char *version_string = POET_VERSION_STRING;
inline constexpr const char *version_full = POET_VERSION_FULL;

}// namespace poet
// END_FILE: version.hpp
/* End inline (angle): version.hpp */
/* Begin inline (angle): cpu_info.hpp */
// BEGIN_FILE: cpu_info.hpp

/// \file cpu_info.hpp
/// \brief Compile-time CPU register, vector-width, and cache-line queries.
///
/// Every value resolves from the compiler's target predefines; the result
/// describes the compile target, not the machine that runs the binary.

#include <cstddef>
/* Begin inline (angle): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (angle): macros.hpp */

namespace poet {

enum class instruction_set : unsigned char {
    generic,///< Baseline: no ISA predefines matched
    sse2,///< x86-64 SSE2 (128-bit vectors)
    sse4_2,///< x86-64 SSE4.2 (128-bit vectors)
    avx,///< x86-64 AVX (256-bit vectors)
    avx2,///< x86-64 AVX2 (256-bit vectors, integer ops)
    avx_512,///< x86-64 AVX-512 (512-bit vectors)
    arm_neon,///< ARM NEON (128-bit vectors)
    arm_sve,///< ARM SVE (scalable vectors)
    arm_sve2,///< ARM SVE2 (scalable vectors, enhanced)
    ppc_altivec,///< PowerPC AltiVec (128-bit vectors)
    ppc_vsx,///< PowerPC VSX (128-bit vectors, 64 registers)
    mips_msa,///< MIPS MSA (128-bit vectors)
};

/// \brief Register and vector characteristics for a target ISA.
///
/// Counts are architectural totals: on x86-64 `gp_registers` includes the
/// stack and frame pointers.
struct register_info {
    std::size_t gp_registers;///< Architectural general-purpose registers.
    std::size_t vector_registers;///< Architectural SIMD registers.
    std::size_t vector_width_bits;///< Width of one SIMD register, in bits.
    std::size_t lanes_64bit;///< 64-bit lanes per SIMD register.
    std::size_t lanes_32bit;///< 32-bit lanes per SIMD register.
    instruction_set isa;///< The ISA these numbers describe.
};

/// \brief Cache line sizes used for padding and alignment decisions.
///
/// The `std::hardware_*_interference_size` pair, without requiring C++17
/// library support for them.
struct cache_line_info {
    std::size_t destructive_size;///< Separate to avoid false sharing.
    std::size_t constructive_size;///< Pack within to share a line.
};

namespace detail {

    // Internal linkage: these definitions are preprocessor-selected per TU;
    // at external linkage they would violate ODR in mixed-ISA links.

    /// SVE is scalable: the width is known only when the build pins it with
    /// `-msve-vector-bits=N`. Without a pin it is the 128-bit architectural floor.
#if defined(__ARM_FEATURE_SVE_BITS) && __ARM_FEATURE_SVE_BITS > 0
    [[maybe_unused]] static constexpr std::size_t sve_vector_bits = __ARM_FEATURE_SVE_BITS;
#else
    [[maybe_unused]] static constexpr std::size_t sve_vector_bits = 128;
#endif

    [[maybe_unused]] static POET_CPP20_CONSTEVAL auto detect_instruction_set() noexcept -> instruction_set {
#ifdef __AVX512F__
        return instruction_set::avx_512;
#endif

#ifdef __AVX2__
        return instruction_set::avx2;
#endif

#ifdef __AVX__
        return instruction_set::avx;
#endif

#ifdef __SSE4_2__
        return instruction_set::sse4_2;
#endif

#ifdef __SSE2__
        return instruction_set::sse2;
#endif

        // MSVC defines none of the __SSE*__ / __ARM_NEON predefines; x64/ARM64 guarantee SSE2/NEON, 32-bit x86 reports
        // its FP ISA via _M_IX86_FP.
#if defined(_M_X64) || defined(_M_AMD64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
        return instruction_set::sse2;
#endif

#ifdef _M_ARM64
        return instruction_set::arm_neon;
#endif

#if defined(__ARM_FEATURE_SVE2) || defined(__ARM_FEATURE_SVE2__)
        return instruction_set::arm_sve2;
#endif

#if defined(__ARM_FEATURE_SVE) || defined(__ARM_FEATURE_SVE__)
        return instruction_set::arm_sve;
#endif

#if defined(__ARM_NEON) || defined(__ARM_NEON__)
        return instruction_set::arm_neon;
#endif

#ifdef __VSX__
        return instruction_set::ppc_vsx;
#endif

#ifdef __ALTIVEC__
        return instruction_set::ppc_altivec;
#endif

#ifdef __mips_msa
        return instruction_set::mips_msa;
#endif

        return instruction_set::generic;
    }

    // Value, not the inline variable, so callers can carry it in template identity.
    POET_CPP20_CONSTEVAL auto get_register_info(instruction_set isa, std::size_t sve_bits) noexcept -> register_info {
        // Lanes derive from the width in every row; the initialized defaults
        // cover the {16, 16, 128} rows (sse2/sse4_2/generic).
        std::size_t gprs = 16;
        std::size_t vecs = 16;
        std::size_t width = 128;
        switch (isa) {
        case instruction_set::avx:
        case instruction_set::avx2:
            width = 256;
            break;
        case instruction_set::avx_512:
            vecs = 32;
            width = 512;
            break;
        case instruction_set::arm_neon:
            gprs = 31;
            vecs = 32;
            break;
        case instruction_set::arm_sve:
        case instruction_set::arm_sve2:
            gprs = 31;
            vecs = 32;
            width = sve_bits;
            break;
        case instruction_set::ppc_altivec:
        case instruction_set::mips_msa:
            gprs = 32;
            vecs = 32;
            break;
        case instruction_set::ppc_vsx:
            gprs = 32;
            vecs = 64;
            break;
        case instruction_set::sse2:
        case instruction_set::sse4_2:
        case instruction_set::generic:
            break;
        default:
            isa = instruction_set::generic;
            break;
        }
        return register_info{ gprs, vecs, width, width / 64, width / 32, isa };
    }

    [[maybe_unused]] static POET_CPP20_CONSTEVAL auto detect_cache_line_info() noexcept -> cache_line_info {
#if defined(__GCC_DESTRUCTIVE_SIZE) && defined(__GCC_CONSTRUCTIVE_SIZE)
        return cache_line_info{ __GCC_DESTRUCTIVE_SIZE, __GCC_CONSTRUCTIVE_SIZE };
#else
        switch (detect_instruction_set()) {
        case instruction_set::sse2:
        case instruction_set::sse4_2:
        case instruction_set::avx:
        case instruction_set::avx2:
        case instruction_set::avx_512:
        case instruction_set::arm_neon:
        case instruction_set::arm_sve:
        case instruction_set::arm_sve2:
            return cache_line_info{ 64, 64 };

        case instruction_set::ppc_altivec:
        case instruction_set::ppc_vsx:
            return cache_line_info{ 128, 128 };

        case instruction_set::mips_msa:
            return cache_line_info{ 32, 32 };

        case instruction_set::generic:
        default:
            return cache_line_info{ 64, 64 };
        }
#endif
    }

}// namespace detail

// Default arguments evaluate per TU, so mixed-ISA links cannot merge the specializations
// (plain inline functions merge arbitrarily in C++17); registers_for() wrappers reintroduce that.

/// \brief The ISA the current translation unit compiles for.
///
/// Returns `instruction_set::generic` when no SIMD ISA is enabled.
template<instruction_set Arch = detail::detect_instruction_set()>
POET_CPP20_CONSTEVAL auto detected_isa() noexcept -> instruction_set {
    return Arch;
}

/// \brief Register information for `detected_isa()`.
template<instruction_set Arch = detail::detect_instruction_set(), std::size_t SVEBits = detail::sve_vector_bits>
POET_CPP20_CONSTEVAL auto available_registers() noexcept -> register_info {
    return detail::get_register_info(Arch, SVEBits);
}

/// \brief Register information for an explicitly named ISA.
/// \param isa The ISA to describe, independent of the build's own target.
///
/// Takes a runtime ISA; not merge-safe across mixed -msve-vector-bits TUs.
POET_CPP20_CONSTEVAL auto registers_for(instruction_set isa) noexcept -> register_info {
    return detail::get_register_info(isa, detail::sve_vector_bits);
}

template<instruction_set Arch = detail::detect_instruction_set(), std::size_t SVEBits = detail::sve_vector_bits>
POET_CPP20_CONSTEVAL auto vector_register_count() noexcept -> std::size_t {
    return available_registers<Arch, SVEBits>().vector_registers;
}

template<instruction_set Arch = detail::detect_instruction_set(), std::size_t SVEBits = detail::sve_vector_bits>
POET_CPP20_CONSTEVAL auto vector_width_bits() noexcept -> std::size_t {
    return available_registers<Arch, SVEBits>().vector_width_bits;
}

template<instruction_set Arch = detail::detect_instruction_set(), std::size_t SVEBits = detail::sve_vector_bits>
POET_CPP20_CONSTEVAL auto vector_lanes_64bit() noexcept -> std::size_t {
    return available_registers<Arch, SVEBits>().lanes_64bit;
}

template<instruction_set Arch = detail::detect_instruction_set(), std::size_t SVEBits = detail::sve_vector_bits>
POET_CPP20_CONSTEVAL auto vector_lanes_32bit() noexcept -> std::size_t {
    return available_registers<Arch, SVEBits>().lanes_32bit;
}

// Value-keyed: __GCC_DESTRUCTIVE_SIZE can differ between same-ISA TUs (aarch64 -mcpu).

template<std::size_t DS = detail::detect_cache_line_info().destructive_size,
  std::size_t CS = detail::detect_cache_line_info().constructive_size>
POET_CPP20_CONSTEVAL auto cache_line() noexcept -> cache_line_info {
    return cache_line_info{ DS, CS };
}

/// \brief Minimum separation that avoids false sharing.
template<std::size_t V = detail::detect_cache_line_info().destructive_size>
POET_CPP20_CONSTEVAL auto destructive_interference_size() noexcept -> std::size_t {
    return V;
}

/// \brief Maximum span that shares one cache line.
template<std::size_t V = detail::detect_cache_line_info().constructive_size>
POET_CPP20_CONSTEVAL auto constructive_interference_size() noexcept -> std::size_t {
    return V;
}

}// namespace poet
// END_FILE: cpu_info.hpp
/* End inline (angle): cpu_info.hpp */
/* Begin inline (angle): dynamic_for.hpp */
// BEGIN_FILE: dynamic_for.hpp

/// \file dynamic_for.hpp
/// \brief Runtime-bounded loops with a compile-time-unrolled body.
///
/// One `run_loop` template covers every public overload: the stride, the
/// callable form, and the extra by-value arguments are template parameters, so
/// no tag object or dispatch value is passed at run time. The main loop emits
/// fully unrolled blocks of `Unroll` iterations; the tail is a binary
/// decomposition with O(log2 Unroll) branches; a range smaller than `Unroll`
/// is inlined so the lane constants stay visible.
///
/// `Unroll` is exact: `POET_NO_UNROLL` keeps the compiler from unrolling the main
/// loop again and `opaque_count` hides the block count from the complete unroller.
/// A range of exactly `Unroll` is one block and no loop. `tests/exact_unroll_check.cpp`
/// counts the bodies.
///
/// `dynamic_for` pays off for multi-accumulator work: the lane form
/// (`func(lane_constant, index)`) gives one accumulator per lane, breaking the
/// serial dependence of a plain loop. For element-wise work or one serial
/// chain, a plain `for` loop has less overhead.

#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>

/* Begin inline (angle): for_utils.hpp */
// BEGIN_FILE: for_utils.hpp

/// \file for_utils.hpp
/// \brief Internal helpers shared by the loop primitives.

#include <cstddef>
#include <type_traits>
#include <utility>

/* Begin inline (angle): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (angle): macros.hpp */

namespace poet::detail {

/// Binds an lvalue callable as-is; materialises an rvalue into a named local so
/// the loop bodies can take it by reference without a lambda indirection.
template<typename Func>
using callable_storage_t = std::conditional_t<std::is_lvalue_reference_v<Func>, Func, std::remove_reference_t<Func>>;

template<std::ptrdiff_t Begin, std::ptrdiff_t End, std::ptrdiff_t Step>
[[nodiscard]] POET_CPP20_CONSTEVAL auto compute_range_count() noexcept -> std::size_t {
    static_assert(Step != 0, "static_for requires a non-zero step");
    if constexpr (Step > 0) {
        static_assert(Begin <= End, "static_for with a positive step requires Begin <= End");
    } else {
        static_assert(Begin >= End, "static_for with a negative step requires Begin >= End");
    }
    if constexpr (Begin == End) { return 0; }
    constexpr auto distance = (End - Begin) < 0 ? -(End - Begin) : (End - Begin);
    constexpr auto magnitude = Step < 0 ? -Step : Step;
    return static_cast<std::size_t>((distance + magnitude - 1) / magnitude);
}

/// Expands `[StartIndex, StartIndex + sizeof...(Is))` of the range as a fold.
template<typename Func, std::ptrdiff_t Begin, std::ptrdiff_t Step, std::size_t StartIndex, std::size_t... Is>
POET_FORCEINLINE constexpr auto run_block(Func &func, std::index_sequence<Is...> /*seq*/) -> void {
    constexpr std::ptrdiff_t Base = Begin + (Step * static_cast<std::ptrdiff_t>(StartIndex));
    (func(std::integral_constant<std::ptrdiff_t, Base + (Step * static_cast<std::ptrdiff_t>(Is))>{}), ...);
}

/// Same expansion, outlined so each block gets its own register allocation.
template<typename Func, std::ptrdiff_t Begin, std::ptrdiff_t Step, std::size_t StartIndex, std::size_t... Is>
POET_NOINLINE_FLATTEN constexpr auto run_block_isolated(Func &func, std::index_sequence<Is...> seq) -> void {
    run_block<Func, Begin, Step, StartIndex>(func, seq);
}

template<bool Isolate,
  typename Func,
  std::ptrdiff_t Begin,
  std::ptrdiff_t Step,
  std::size_t BlockSize,
  std::size_t... Is>
POET_FORCEINLINE constexpr auto emit_blocks(Func &func, std::index_sequence<Is...> /*seq*/) -> void {
    constexpr auto block = std::make_index_sequence<BlockSize>{};
    if constexpr (Isolate) {
        (run_block_isolated<Func, Begin, Step, Is * BlockSize>(func, block), ...);
    } else {
        (run_block<Func, Begin, Step, Is * BlockSize>(func, block), ...);
    }
}

template<typename Functor> struct template_invoker {
    Functor &functor;

    template<std::ptrdiff_t Value>
    POET_FORCEINLINE constexpr auto operator()(std::integral_constant<std::ptrdiff_t, Value> /*ic*/) const -> void {
        functor.template operator()<Value>();
    }
};

}// namespace poet::detail
// END_FILE: for_utils.hpp
/* End inline (angle): for_utils.hpp */
/* Begin inline (angle): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (angle): macros.hpp */


namespace poet {

namespace detail {

    // --- Callable form: resolved once per instantiation, never per iteration ---

    /// \brief True when the callable takes the lane as a leading `integral_constant`.
    /// Given `is_df_callable_v`, "not this" means the index-only form.
    template<typename F, typename T, typename... Args>
    inline constexpr bool wants_lane_v = std::is_invocable_v<F &, std::integral_constant<std::size_t, 0>, T, Args...>;

    /// \brief True if F accepts `(index, args...)` or `(lane_constant, index, args...)`.
    ///
    /// Guards the enable_if on every public overload so a non-callable Func
    /// slot is removed from overload resolution.
    template<typename F, typename T, typename... Args>
    inline constexpr bool is_df_callable_v = std::is_invocable_v<F &, T, Args...> || wants_lane_v<F, T, Args...>;

    /// \brief True when the hot-argument overload gets at least one argument.
    /// A named trait: breathe splits a signature at its first "(", so the API
    /// docs cannot resolve an overload with a "(" in its template parameters.
    template<typename... Args> inline constexpr bool has_hot_args_v = sizeof...(Args) >= 1;

    template<bool WantsLane, std::size_t Lane, typename Func, typename T, typename... Args>
    POET_FORCEINLINE constexpr void invoke_lane(Func &func, T index, Args... args) {
        if constexpr (WantsLane) {
            func(std::integral_constant<std::size_t, Lane>{}, index, args...);
        } else {
            func(index, args...);
        }
    }

    // --- Stride carrier ---

    /// A stride fixed at compile time: an empty type, so it costs no register
    /// and its value reaches every expression as a literal. A runtime stride is
    /// a plain `T`; one implementation serves both forms.
    template<std::ptrdiff_t Step> using static_stride = std::integral_constant<std::ptrdiff_t, Step>;

    /// Narrows either stride flavour to `T`. The `static_stride` implicit
    /// conversion covers the compile-time case, so one cast serves both.
    template<typename T, typename Stride> POET_FORCEINLINE constexpr auto stride_of(Stride stride) noexcept -> T {
        return static_cast<T>(stride);
    }

    // --- Iteration count ---

    /// True when the stride runs backward. An unsigned `T` wraps a negative
    /// stride into the top half of its range, which also counts as backward.
    /// The `if constexpr` keeps an unsigned `T` from the always-false
    /// `stride < 0` comparison.
    template<typename T> POET_FORCEINLINE constexpr auto is_backward(T stride) noexcept -> bool {
        if constexpr (std::is_signed_v<T>) {
            return stride < 0;
        } else {
            return stride > (std::numeric_limits<T>::max() / 2);
        }
    }

    POET_FORCEINLINE constexpr auto is_power_of_two(std::size_t value) noexcept -> bool {
        return (value & (value - 1)) == 0;
    }

    /// \brief Number of iterations in `[begin, end)` at the given stride.
    ///
    /// With a `static_stride`, the direction and power-of-two tests
    /// constant-fold to the arithmetic of a compile-time-stride loop.
    template<typename T, typename Stride>
    POET_FORCEINLINE constexpr auto iteration_count(T begin, T end, Stride stride_in) -> std::size_t {
        using unsigned_t = std::make_unsigned_t<T>;
        const T stride = stride_of<T>(stride_in);

        // Every public overload asserts `Step != 0`, so only a runtime stride
        // can still be zero here, and dividing by zero below would be UB.
        if constexpr (std::is_integral_v<Stride>) {
            POET_IF_UNLIKELY(stride == 0) { return 0; }
        }

        POET_IF_UNLIKELY(is_backward(stride)) {
            POET_IF_UNLIKELY(begin <= end) { return 0; }
            // Negate at T's width, where wrapping is defined (recovers `2` from signed `-2` and unsigned `T(-2)`);
            // `0 - x` because MSVC C4146 flags the deliberate wrap.
            const auto negated = static_cast<unsigned_t>(unsigned_t{ 0 } - static_cast<unsigned_t>(stride));
            const auto magnitude = static_cast<std::size_t>(negated);
            return ((static_cast<std::size_t>(begin - end) + magnitude) - 1) / magnitude;
        }

        POET_IF_UNLIKELY(begin >= end) { return 0; }

        const auto magnitude = static_cast<std::size_t>(stride);
        const std::size_t span = (static_cast<std::size_t>(end - begin) + magnitude) - 1;
        // Expression builtin kept on this guard: statement-attribute form perturbs GCC's
        // block layout and register allocation in register-tight lane loops (measured).
        if (POET_LIKELY(is_power_of_two(magnitude))) { return span >> count_trailing_zeros(magnitude); }
        return span / magnitude;
    }

    // --- Block emission ---

    /// Carried index (`index += stride`) rather than `base + Lane * stride`:
    /// the lane-to-lane dependence keeps GCC's SLP vectorizer from packing the
    /// index computations into a vector; per-lane accumulators stay independent.
    template<bool WantsLane, typename Func, typename T, typename Stride, std::size_t... Lanes, typename... Args>
    POET_FORCEINLINE constexpr void
      emit_lanes(Func &func, T index, Stride stride, std::index_sequence<Lanes...> /*lanes*/, Args... args) {
        ((invoke_lane<WantsLane, Lanes>(func, index, args...), index += stride_of<T>(stride)), ...);
    }

    /// One fully unrolled block of `Count` iterations starting at `index`.
    template<std::size_t Count, bool WantsLane, typename Func, typename T, typename Stride, typename... Args>
    POET_FORCEINLINE constexpr void emit_block(Func &func, T index, Stride stride, Args... args) {
        emit_lanes<WantsLane>(func, index, stride, std::make_index_sequence<Count>{}, args...);
    }

    // --- Binary decomposition tail ---

    /// Largest power of two strictly below `bound` (`bound >= 2`).
    constexpr auto half_below(std::size_t bound) noexcept -> std::size_t {
        std::size_t pow2 = 1;
        while (pow2 * 2 < bound) { pow2 *= 2; }
        return pow2;
    }

    /// \brief Runs the final 0..N-1 iterations by halving the envelope.
    ///
    /// Each level spends one branch on its upper half and emits it as a fully
    /// unrolled block: O(log2 N) branches instead of the O(N) of a cascade.
    /// Lanes restart at 0 in each emitted block, so a tail iteration's lane is
    /// not `index % Unroll`. Per-lane accumulators stay correct; code that
    /// assumes a fixed lane-to-iteration mapping does not.
    template<std::size_t N, bool WantsLane, typename Func, typename T, typename Stride, typename... Args>
    POET_FORCEINLINE void tail_binary(std::size_t count, Func &func, T index, Stride stride, Args... args) {
        if constexpr (N > 1) {
            constexpr std::size_t half = half_below(N);
            const std::size_t rem = (count >= half) ? (count - half) : count;
            tail_binary<half, WantsLane>(rem, func, index, stride, args...);
            if (count >= half) {
                const T offset = static_cast<T>(rem) * stride_of<T>(stride);
                emit_block<half, WantsLane>(func, static_cast<T>(index + offset), stride, args...);
            }
        }
    }

    /// The same tail, kept out of line so its register allocation cannot perturb
    /// the hot loop's. `flatten` stops GCC's ISRA pass from re-outlining each
    /// functor body inside the tail, which would reload loop constants per call.
    template<std::size_t N, bool WantsLane, typename Func, typename T, typename Stride, typename... Args>
    POET_NOINLINE_FLATTEN void
      tail_binary_outlined(std::size_t count, Func &func, T index, Stride stride, Args... args) {
        tail_binary<N, WantsLane>(count, func, index, stride, args...);
    }

    /// \brief Returns `count` in a form the optimizer cannot constant-fold.
    ///
    /// `POET_NO_UNROLL` caps the unroller but does not stop GCC's complete
    /// unroller from peeling a visible constant trip count; hiding the count
    /// does. On MSVC the pragma is empty, so the barrier is the only guard.
    template<typename T> POET_FORCEINLINE auto opaque_count(T count) -> T {
#if defined(__GNUC__) || defined(__clang__)
        asm volatile("" : "+r"(count));// NOLINT(hicpp-no-assembler,portability-no-assembler)
        return count;
#elif defined(_MSC_VER)
        volatile T laundered = count;
        return laundered;
#else
        return count;
#endif
    }

    POET_PUSH_OPTIMIZE

    // --- Fused implementation ---

    /// \brief The whole of dynamic_for: main unrolled loop plus binary tail.
    ///
    /// `Args...` are loop-invariant "hot" values threaded by value; see the
    /// public `(count, func, args...)` overload for the rationale.
    template<std::size_t Unroll, bool WantsLane, typename T, typename Func, typename Stride, typename... Args>
    POET_HOT_LOOP void run_loop(const T begin, const T end, Stride stride, Func &func, Args... args) {
        const std::size_t count = iteration_count(begin, end, stride);
        POET_IF_UNLIKELY(count == 0) { return; }

        T index = begin;

        if constexpr (Unroll == 1) {
            const std::size_t trips = opaque_count(count);
            POET_NO_UNROLL
            for (std::size_t i = 0; i < trips; ++i) {
                invoke_lane<WantsLane, 0>(func, index, args...);
                index += stride_of<T>(stride);
            }
        } else
            POET_IF_UNLIKELY(count < Unroll) { tail_binary<Unroll, WantsLane>(count, func, index, stride, args...); }
        else {
            const T block_step = static_cast<T>(Unroll) * stride_of<T>(stride);
            const std::size_t blocks = count / Unroll;
            const std::size_t remaining = count % Unroll;
            if (POET_IS_CONSTANT(blocks) && blocks == 1) {
                emit_block<Unroll, WantsLane>(func, index, stride, args...);
                index += block_step;
            } else {
                // Only the block count is hidden: `remaining` stays visible, so
                // a constant count still folds its tail.
                const std::size_t trips = opaque_count(blocks);
                POET_NO_UNROLL
                for (std::size_t block = 0; block < trips; ++block) {
                    emit_block<Unroll, WantsLane>(func, index, stride, args...);
                    index += block_step;
                }
            }
            if (remaining > 0) { tail_binary_outlined<Unroll, WantsLane>(remaining, func, index, stride, args...); }
        }
    }

    POET_POP_OPTIMIZE

}// namespace detail

// --- Public API ---

/// \brief Executes a runtime-sized loop using compile-time unrolling.
///
/// Iterates over `[begin, end)` with the given `step`, emitting blocks of
/// `Unroll` iterations. `step == 1` selects the compile-time-stride path.
///
/// \tparam Unroll Iterations per unrolled block, exactly: the compiler does not
///   unroll the main loop further, and a range of exactly `Unroll` is one block
///   and no loop. No default: choose per call site. `2` small codegen, `4`
///   balanced, `8` profiled hot loops, `1` a loop that stays rolled.
/// \param begin Inclusive start bound.
/// \param end Exclusive end bound.
/// \param step Increment per iteration. May be negative.
/// \param func Callable invoked per iteration, in either form:
///   - `func(std::integral_constant<std::size_t, lane>{}, index)`: lane as type
///   - `func(index)`: index only
template<std::size_t Unroll,
  typename T1,
  typename T2,
  typename T3,
  typename Func,
  std::enable_if_t<detail::is_df_callable_v<std::remove_reference_t<Func>, std::common_type_t<T1, T2, T3>>, int> = 0>
POET_FORCEINLINE void dynamic_for(T1 begin, T2 end, T3 step, Func &&func) {
    static_assert(Unroll > 0, "dynamic_for requires Unroll > 0");

    using T = std::common_type_t<T1, T2, T3>;
    constexpr bool lane = detail::wants_lane_v<std::remove_reference_t<Func>, T>;

    detail::callable_storage_t<Func> callable(std::forward<Func>(func));
    const T stride = static_cast<T>(step);

    if (stride == static_cast<T>(1)) {
        detail::run_loop<Unroll, lane>(
          static_cast<T>(begin), static_cast<T>(end), detail::static_stride<1>{}, callable);
    } else {
        detail::run_loop<Unroll, lane>(static_cast<T>(begin), static_cast<T>(end), stride, callable);
    }
}

/// \brief Executes a runtime-sized loop with a compile-time stride.
///
/// Per-lane stride multiplications become compile-time constants and the
/// direction test in the iteration count folds away.
///
/// \tparam Unroll Iterations emitted per unrolled block.
/// \tparam Step Compile-time stride (must be non-zero).
template<std::size_t Unroll,
  std::ptrdiff_t Step,
  typename T1,
  typename T2,
  typename Func,
  std::enable_if_t<detail::is_df_callable_v<std::remove_reference_t<Func>, std::common_type_t<T1, T2>>, int> = 0>
POET_FORCEINLINE void dynamic_for(T1 begin, T2 end, Func &&func) {
    static_assert(Unroll > 0, "dynamic_for requires Unroll > 0");
    static_assert(Step != 0, "dynamic_for requires Step != 0");

    using T = std::common_type_t<T1, T2>;
    detail::callable_storage_t<Func> callable(std::forward<Func>(func));

    detail::run_loop<Unroll, detail::wants_lane_v<std::remove_reference_t<Func>, T>>(
      static_cast<T>(begin), static_cast<T>(end), detail::static_stride<Step>{}, callable);
}

/// \brief Executes a runtime-sized loop, inferring the step direction (+1 when
/// `begin <= end`, -1 otherwise).
template<std::size_t Unroll,
  typename T1,
  typename T2,
  typename Func,
  std::enable_if_t<detail::is_df_callable_v<std::remove_reference_t<Func>, std::common_type_t<T1, T2>>, int> = 0>
POET_FORCEINLINE void dynamic_for(T1 begin, T2 end, Func &&func) {
    using T = std::common_type_t<T1, T2>;
    const auto first = static_cast<T>(begin);
    const auto last = static_cast<T>(end);
    dynamic_for<Unroll>(first, last, first <= last ? static_cast<T>(1) : static_cast<T>(-1), std::forward<Func>(func));
}

/// \brief Executes a runtime-sized loop over `[0, count)`.
template<std::size_t Unroll,
  typename Func,
  std::enable_if_t<detail::is_df_callable_v<std::remove_reference_t<Func>, std::size_t>, int> = 0>
POET_FORCEINLINE void dynamic_for(std::size_t count, Func &&func) {
    dynamic_for<Unroll, 1>(std::size_t{ 0 }, count, std::forward<Func>(func));
}

/// \brief Executes a runtime-sized loop over `[0, count)`, passing loop-invariant
/// "hot" values to the callable by value instead of through a closure.
///
/// GCC does not scalar-replace a capturing lambda's closure that holds large
/// types (AVX-512 zmm values, say): the closure spills to the stack and
/// reloads once per iteration even with full inlining. Named by-value
/// parameters stay in registers.
///
/// This form requires at least one hot argument, so a zero-arg call still
/// selects the `(count, func)` overload.
///
/// \tparam Unroll Iterations per unrolled block.
/// \tparam Step Compile-time stride (must be non-zero).
/// \param count Iteration count, i.e. the range `[0, count)`.
/// \param func Callable `void(T index, HotArgs...)`. Do not also capture the
///   hot values; a capture would reintroduce the closure this form avoids.
/// \param args Loop-invariant values forwarded by value at each level.
template<std::size_t Unroll,
  std::ptrdiff_t Step = 1,
  typename Func,
  typename... Args,
  std::enable_if_t<detail::has_hot_args_v<Args...>
                     && detail::is_df_callable_v<std::remove_reference_t<Func>, std::size_t, Args...>,
    int> = 0>
POET_FORCEINLINE void dynamic_for(std::size_t count, Func &&func, Args... args) {
    static_assert(Unroll > 0, "dynamic_for requires Unroll > 0");
    static_assert(Step != 0, "dynamic_for requires Step != 0");

    detail::callable_storage_t<Func> callable(std::forward<Func>(func));

    detail::run_loop<Unroll, detail::wants_lane_v<std::remove_reference_t<Func>, std::size_t, Args...>>(
      std::size_t{ 0 }, count, detail::static_stride<Step>{}, callable, args...);
}

}// namespace poet


#if POET_CPLUSPLUS >= 202002L
#include <ranges>
#include <tuple>

namespace poet {

/// Holds the user callable for the `range | make_dynamic_for<N>(f)` form.
/// `Func` is deduced, `Unroll` is not, hence the ordering.
template<typename Func, std::size_t Unroll> struct dynamic_for_adaptor {
    Func func;
    constexpr explicit dynamic_for_adaptor(Func f) : func(std::move(f)) {}
};

/// Runs the callable over the range's elements.
///
/// Random access is required because the unrolled body indexes off `begin`
/// rather than advancing an iterator, which is also what keeps the lane
/// constants compile-time.
template<typename Func, std::size_t Unroll, std::ranges::random_access_range Range>
void operator|(Range &&r, dynamic_for_adaptor<Func, Unroll> const &ad) {
    const auto first = std::ranges::begin(r);
    const auto at = [first](std::size_t pos) -> decltype(auto) {
        return first[static_cast<std::ranges::range_difference_t<Range>>(pos)];
    };
    // O(1) when the sentinel can be subtracted, which random access usually
    // implies; `ranges::size` would reject views like `iota(0) | take(n)`.
    const auto count = static_cast<std::size_t>(std::ranges::distance(r));

    if constexpr (detail::wants_lane_v<Func, std::ranges::range_reference_t<Range>>) {
        dynamic_for<Unroll>(count, [&](auto lane, std::size_t pos) { ad.func(lane, at(pos)); });
    } else {
        dynamic_for<Unroll>(count, [&](std::size_t pos) { ad.func(at(pos)); });
    }
}

/// Tuple-like `(begin, end, step)` source.
template<typename Func, std::size_t Unroll, typename B, typename E, typename S>
void operator|(std::tuple<B, E, S> const &t, dynamic_for_adaptor<Func, Unroll> const &ad) {
    const auto [b, e, s] = t;
    poet::dynamic_for<Unroll>(b, e, s, ad.func);
}

/// Deduces `Func` so only `Unroll` has to be spelled out.
template<std::size_t U, typename F> constexpr auto make_dynamic_for(F &&f) -> dynamic_for_adaptor<std::decay_t<F>, U> {
    return dynamic_for_adaptor<std::decay_t<F>, U>(std::forward<F>(f));
}

}// namespace poet
#endif// POET_CPLUSPLUS >= 202002L
// END_FILE: dynamic_for.hpp
/* End inline (angle): dynamic_for.hpp */
/* Begin inline (angle): dispatch.hpp */
// BEGIN_FILE: dispatch.hpp

/// \file dispatch.hpp
/// \brief Runtime-to-compile-time dispatch for integer choices and tuples.

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

/* Begin inline (angle): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (angle): macros.hpp */
/* Begin inline (angle): mdspan_utils.hpp */
// BEGIN_FILE: mdspan_utils.hpp

/// \file mdspan_utils.hpp
/// \brief Row-major stride computation for the N-D dispatch in dispatch.hpp.

#include <array>
#include <cstddef>
/* Begin inline (angle): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (angle): macros.hpp */

namespace poet::detail {

/// stride[i] = product of dims[i+1..N-1].
template<std::size_t N>
POET_CPP20_CONSTEVAL auto compute_strides(const std::array<std::size_t, N> &dims) -> std::array<std::size_t, N> {
    std::array<std::size_t, N> strides{};
    if constexpr (N > 0) {
        strides[N - 1] = 1;
        for (std::size_t i = N - 1; i > 0; --i) { strides[i - 1] = strides[i] * dims[i]; }
    }
    return strides;
}

}// namespace poet::detail
// END_FILE: mdspan_utils.hpp
/* End inline (angle): mdspan_utils.hpp */

namespace poet {

/// \brief Concise tuple syntax for `dispatch_set`.
template<auto... Vs> struct tuple_ {};

namespace detail {

    /// Payload for void-returning dispatch, so a match is still an engaged optional.
    struct void_result {};

    template<typename T> using result_holder = std::optional<std::conditional_t<std::is_void_v<T>, void_result, T>>;

    template<typename Functor, typename ResultType, typename RuntimeTuple, typename... Args> struct seq_matcher;

    template<typename ValueType,
      ValueType... V,
      typename ResultType,
      typename RuntimeTuple,
      typename Functor,
      typename... Args>
    struct seq_matcher<std::integer_sequence<ValueType, V...>, ResultType, RuntimeTuple, Functor, Args...> {
        template<std::size_t... Idx, typename F>
        static auto
          impl(std::index_sequence<Idx...> /*idx_seq*/, const RuntimeTuple &runtime_tuple, F &&func, Args &&...args)
            -> result_holder<ResultType> {
            result_holder<ResultType> res;
            if (((std::get<Idx>(runtime_tuple) == V) && ...)) {
                if constexpr (std::is_void_v<ResultType>) {
                    std::forward<F>(func).template operator()<V...>(std::forward<Args>(args)...);
                    res = void_result{};
                } else {
                    res = std::forward<F>(func).template operator()<V...>(std::forward<Args>(args)...);
                }
            }
            return res;
        }

        template<typename F>
        static POET_DISPATCH_SET_INLINE_ auto
          match_and_call(const RuntimeTuple &runtime_tuple, F &&func, Args &&...args) -> result_holder<ResultType> {
            return impl(std::make_index_sequence<sizeof...(V)>{},
              runtime_tuple,
              std::forward<F>(func),
              std::forward<Args>(args)...);
        }
    };

    template<typename Seq, typename Functor, typename... Args> struct seq_call_result;

    template<typename ValueType, ValueType... V, typename Functor, typename... Args>
    struct seq_call_result<std::integer_sequence<ValueType, V...>, Functor, Args...> {
        using type = decltype(std::declval<Functor>().template operator()<V...>(std::declval<Args>()...));
    };

    template<typename V, V Start, V... Is>
    auto inclusive_range_impl(std::integer_sequence<V, Is...>)
      -> std::integer_sequence<V, static_cast<V>(Start + Is)...>;

}// namespace detail

/// \brief Inclusive integer sequence `[Start, End]`, in `Start`'s own value type.
template<auto Start, decltype(Start) End>
using inclusive_range = decltype(detail::inclusive_range_impl<decltype(Start), Start>(
  std::make_integer_sequence<decltype(Start), End - Start + 1>{}));

/// \brief Runtime value paired with the compile-time candidates to probe.
template<typename Seq> struct dispatch_param {
    using seq_type = Seq;
    /// The sequence's own value type, so brace-init rejects a narrowing runtime
    /// value instead of silently truncating.
    using value_type = typename Seq::value_type;
    value_type runtime_val;
};

namespace detail {
    template<typename T> struct is_dispatch_param : std::false_type {};
    template<typename Seq> struct is_dispatch_param<dispatch_param<Seq>> : std::true_type {};

    template<typename T> inline constexpr bool is_dispatch_param_v = is_dispatch_param<std::decay_t<T>>::value;

    template<typename T> struct is_dispatch_param_tuple : std::false_type {};

    template<typename... Ts>
    struct is_dispatch_param_tuple<std::tuple<Ts...>> : std::bool_constant<(is_dispatch_param_v<Ts> && ...)> {};

    template<typename T>
    inline constexpr bool is_dispatch_param_tuple_v = is_dispatch_param_tuple<std::decay_t<T>>::value;
}// namespace detail

namespace detail {

    template<typename Sequence> struct sequence_size;

    template<typename T, T... Values>
    struct sequence_size<std::integer_sequence<T, Values...>>
      : std::integral_constant<std::size_t, sizeof...(Values)> {};

    template<typename Sequence> struct sequence_first;

    template<typename V, V First, V... Rest>
    struct sequence_first<std::integer_sequence<V, First, Rest...>> : std::integral_constant<V, First> {};

    /// `high == low + 1`, phrased as a guarded difference so an unsigned value type
    /// cannot wrap a descending pair into a spurious unit step.
    template<typename V> constexpr auto steps_up(V low, V high) noexcept -> bool {
        return high > low && high - low == 1;
    }

    /// True when the values form a unit-stride run, ascending or descending.
    ///
    /// `seq_lookup` resolves runs by `position == distance from First`, so a
    /// span equal to the value count is not enough: a permutation such as
    /// `{2, 0, 1}` matches the span but not the positions.
    template<typename V, V... Values> POET_CPP20_CONSTEVAL auto is_unit_stride() noexcept -> bool {
        constexpr std::size_t count = sizeof...(Values);
        if constexpr (count < 2) {
            return true;
        } else {
            constexpr std::array<V, count> values = { Values... };
            constexpr bool ascending = steps_up(values[0], values[1]);
            if constexpr (!ascending && !steps_up(values[1], values[0])) {
                return false;
            } else {
                for (std::size_t i = 2; i < count; ++i) {
                    const bool unit =
                      ascending ? steps_up(values[i - 1], values[i]) : steps_up(values[i], values[i - 1]);
                    if (!unit) { return false; }
                }
                return true;
            }
        }
    }

    template<typename Seq> struct is_contiguous_sequence : std::false_type {};

    template<typename V, V First, V... Rest>
    struct is_contiguous_sequence<std::integer_sequence<V, First, Rest...>>
      : std::bool_constant<is_unit_stride<V, First, Rest...>()> {};

    template<typename Seq> struct sparse_index;

    template<typename V, V... Values> struct sparse_index<std::integer_sequence<V, Values...>> {
        static constexpr std::size_t value_count = sizeof...(Values);

        struct sorted_data_t {
            std::array<V, value_count> sorted_keys{};
            std::array<std::size_t, value_count> sorted_indices{};
        };

        // Insertion sort that carries original positions alongside keys, so the dispatch table
        // preserves user-declared slot order while lookups can use ordered search (binary/strided).
        static constexpr sorted_data_t sorted_data = []() constexpr -> sorted_data_t {
            sorted_data_t out{};
            out.sorted_keys = std::array<V, value_count>{ Values... };
            for (std::size_t i = 0; i < value_count; ++i) { out.sorted_indices[i] = i; }
            for (std::size_t i = 1; i < value_count; ++i) {
                const V current_key = out.sorted_keys[i];
                const std::size_t current_index = out.sorted_indices[i];
                std::size_t insert_pos = i;
                while (insert_pos > 0 && out.sorted_keys[insert_pos - 1] > current_key) {
                    out.sorted_keys[insert_pos] = out.sorted_keys[insert_pos - 1];
                    out.sorted_indices[insert_pos] = out.sorted_indices[insert_pos - 1];
                    --insert_pos;
                }
                out.sorted_keys[insert_pos] = current_key;
                out.sorted_indices[insert_pos] = current_index;
            }
            return out;
        }();

        static constexpr std::size_t unique_count = []() constexpr -> std::size_t {
            if constexpr (value_count == 0) { return 0; }
            std::size_t count = 1;
            for (std::size_t i = 1; i < value_count; ++i) {
                if (sorted_data.sorted_keys[i] != sorted_data.sorted_keys[i - 1]) { ++count; }
            }
            return count;
        }();

        static constexpr std::array<V, unique_count> keys = []() constexpr -> std::array<V, unique_count> {
            std::array<V, unique_count> out{};
            if constexpr (value_count > 0) {
                std::size_t out_i = 0;
                out[out_i++] = sorted_data.sorted_keys[0];
                for (std::size_t i = 1; i < value_count; ++i) {
                    if (sorted_data.sorted_keys[i] != sorted_data.sorted_keys[i - 1]) {
                        out[out_i++] = sorted_data.sorted_keys[i];
                    }
                }
            }
            return out;
        }();

        static constexpr std::array<std::size_t, unique_count> indices =
          []() constexpr -> std::array<std::size_t, unique_count> {
            std::array<std::size_t, unique_count> out{};
            if constexpr (value_count > 0) {
                std::size_t out_i = 0;
                out[out_i++] = sorted_data.sorted_indices[0];
                for (std::size_t i = 1; i < value_count; ++i) {
                    if (sorted_data.sorted_keys[i] != sorted_data.sorted_keys[i - 1]) {
                        out[out_i++] = sorted_data.sorted_indices[i];
                    }
                }
            }
            return out;
        }();
    };

    inline constexpr std::size_t dispatch_npos = static_cast<std::size_t>(-1);

    // Exact division by a compile-time stride: `Stride = 2^shift * odd` and `odd`'s inverse mod 2^digits recover
    // `diff / Stride` as shift + wrapping multiply. Types only: GCC keys local asm labels to a TU's functions.

    /// Trailing zeros of `M > 0` by splitting the digit count in half per
    /// recursion level: type-recursive, so instantiation always terminates.
    /// (value recursion on `M` would instantiate the discarded ternary arm).
    template<typename Wide, Wide M, unsigned int Digits> struct exact_stride_shift_ {
        static constexpr Wide low = M & static_cast<Wide>((1ULL << (Digits / 2)) - 1);
        static constexpr Wide high = static_cast<Wide>(M >> (Digits / 2));
        static constexpr unsigned int value = low != 0
                                                ? exact_stride_shift_<Wide, low, Digits / 2>::value
                                                : (Digits / 2) + exact_stride_shift_<Wide, high, Digits / 2>::value;
    };

    template<typename Wide, Wide M> struct exact_stride_shift_<Wide, M, 1> {
        static constexpr unsigned int value = (M & Wide{ 1 }) == 0 ? 1 : 0;
    };

    /// Modular inverse of an odd factor mod 2^64: `odd * odd == 1` (mod 8)
    /// seeds 3 correct bits and each Newton step `x * (2 - odd * x)` doubles
    /// them, so 5 steps cover 64 bits. Truncated to narrower widths at the
    /// call; an inverse mod 2^64 stays an inverse mod every smaller width.
    template<unsigned long long Odd, unsigned int Step> struct exact_stride_inverse_ {
        static constexpr unsigned long long prev = exact_stride_inverse_<Odd, Step - 1>::value;
        static constexpr unsigned long long value = prev * (2ULL - (Odd * prev));
    };

    template<unsigned long long Odd> struct exact_stride_inverse_<Odd, 0> {
        static constexpr unsigned long long value = Odd;
    };

    template<typename U, U Stride> struct exact_stride_division_ {
        static_assert(Stride > 0, "strided keys are sorted and unique, so the gap is positive");

        static constexpr unsigned int shift = exact_stride_shift_<U, Stride, std::numeric_limits<U>::digits>::value;

        /// `wide` is promotion-proof (unsigned int or wider): an 8/16-bit
        /// multiply would promote to `int` and could overflow it.
        using wide = std::
          conditional_t<(std::numeric_limits<U>::digits < std::numeric_limits<unsigned int>::digits), unsigned int, U>;

        static constexpr wide odd = static_cast<wide>(Stride) >> shift;
        static constexpr wide inverse =
          static_cast<wide>(exact_stride_inverse_<static_cast<unsigned long long>(odd), 5>::value);

        // Divide: `static_cast<U>((static_cast<wide>(diff) >> shift) * inverse)`.
        // Inlined at the call site so no helper body ever enters a TU.
    };

    /// Compile-time exactness proof at the boundary quotients: 0, 1, the
    /// middle, and both ends of the representable range.
    template<typename U, U Stride> struct exact_stride_proof_ {
        using op = exact_stride_division_<U, Stride>;
        static constexpr U kmax = static_cast<U>(std::numeric_limits<U>::max() / Stride);
        template<U K>
        static constexpr U dividend =
          static_cast<U>(static_cast<typename op::wide>(K) * static_cast<typename op::wide>(Stride));
        template<U K>
        static constexpr U quotient =
          static_cast<U>((static_cast<typename op::wide>(dividend<K>) >> op::shift) * op::inverse);
        // Probes stay `<= kmax` by construction (`Stride > 0` gives `kmax >= 1`): no constant-foldable comparison, so
        // MSVC C4296 cannot fire.
        template<U K> static constexpr bool holds_ = quotient<K> == K;
        static constexpr bool value = holds_<0> && holds_<1> && holds_<static_cast<U>(kmax / 2)>
                                      && holds_<static_cast<U>(2 * (kmax / 2))> && holds_<static_cast<U>(kmax - 1)>
                                      && holds_<kmax>;
    };

    template<typename U, U... Strides>
    inline constexpr bool exact_stride_proven_ = (exact_stride_proof_<U, Strides>::value && ...);

    // Unit, pure power-of-two, odd, mixed, half-range, sign-bit and saturating
    // strides, at every unsigned width the strided find arm supports.
    static_assert(exact_stride_proven_<unsigned char, 1, 2, 3, 5, 6, 10, 127, 128, 255>);
    static_assert(exact_stride_proven_<unsigned short, 1, 2, 3, 6, 10, 255, 0x7FFF, 0x8000, 0xFFFF>);
    static_assert(
      exact_stride_proven_<unsigned int, 1, 2, 3, 5, 6, 10, 0x55555555U, 0x7FFFFFFFU, 0x80000000U, 0xFFFFFFFFU>);
    static_assert(exact_stride_proven_<unsigned long long,
      1,
      2,
      3,
      5,
      10,
      0x5555555555555555ULL,
      0x7FFFFFFFFFFFFFFFULL,
      0x8000000000000000ULL,
      0xFFFFFFFFFFFFFFFFULL>);

    /// Maps a runtime value to its slot in `Seq`.
    ///
    /// `find` returns a slot in `[0, count)` on a hit and some value `>= count`
    /// on a miss, by contract rather than by a fixed sentinel: the contiguous
    /// finder's raw unsigned difference underflows out of range on its own, so
    /// a hit costs one subtraction and no select. Callers test `idx < count`.
    template<typename Seq, bool IsContiguous = is_contiguous_sequence<Seq>::value> struct seq_lookup;

    template<typename V, V... Values> struct seq_lookup<std::integer_sequence<V, Values...>, true> {
        static constexpr V first = sequence_first<std::integer_sequence<V, Values...>>::value;
        static constexpr std::size_t len = sizeof...(Values);
        static constexpr bool ascending = (first == std::min({ Values... }));

        static constexpr std::size_t count = len;

        static POET_FORCEINLINE auto find(V value) -> std::size_t {
            // Unsigned subtraction sends "below first" far above `count`, so the caller's
            // `idx < count` test covers underflow and overflow alike; the width must be the value type's own.
            using U = std::make_unsigned_t<V>;
            const auto lhs = static_cast<U>(ascending ? value : first);
            const auto rhs = static_cast<U>(ascending ? first : value);
            return static_cast<std::size_t>(static_cast<U>(lhs - rhs));
        }
    };

    template<typename V, V... Values> struct seq_lookup<std::integer_sequence<V, Values...>, false> {
        using sparse_data = sparse_index<std::integer_sequence<V, Values...>>;

        static constexpr bool is_strided = []() constexpr -> bool {
            if constexpr (sparse_data::unique_count < 2) {
                return false;
            } else {
                // Reject non-positive strides up front so `find` can use unsigned math.
                // Keys are sorted and unique, so the gap is positive in any value type.
                constexpr V stride0 = static_cast<V>(sparse_data::keys[1] - sparse_data::keys[0]);
                if constexpr (stride0 == 0) { return false; }
                // cppcheck-suppress syntaxError ; cppcheck cannot parse a loop inside if constexpr
                for (std::size_t i = 2; i < sparse_data::unique_count; ++i) {
                    if (static_cast<V>(sparse_data::keys[i] - sparse_data::keys[i - 1]) != stride0) { return false; }
                }
                return true;
            }
        }();

        static constexpr std::size_t count = sparse_data::value_count;

        /// `indices` is a permutation of `[0, count)`, but GCC and Clang cannot
        /// see that through the table load and re-check the bound the caller
        /// already applies. Stating the invariant drops the duplicate compare.
        static POET_FORCEINLINE auto bounded(std::size_t slot) -> std::size_t {
            if (slot >= count) { POET_UNREACHABLE(); }
            return slot;
        }

        static POET_FORCEINLINE auto find(V value) -> std::size_t {
            if constexpr (is_strided) {
                using U = std::make_unsigned_t<V>;
                static constexpr V first = sparse_data::keys[0];
                static constexpr V stride = static_cast<V>(sparse_data::keys[1] - sparse_data::keys[0]);
                // Unsigned wraps "below first" past the bound: both range ends collapse into the `slot >=` test.
                // `% stride` proves divisibility; inverse constants recover the slot as shift+multiply, no divide.
                using divop = exact_stride_division_<U, static_cast<U>(stride)>;
                const auto diff = static_cast<U>(static_cast<U>(value) - static_cast<U>(first));
                if (diff % static_cast<U>(stride) != 0) { return count; }
                const auto slot = static_cast<std::size_t>(
                  static_cast<U>((static_cast<typename divop::wide>(diff) >> divop::shift) * divop::inverse));
                if (slot >= sparse_data::unique_count) { return count; }
                return bounded(sparse_data::indices[slot]);
            } else {
                const auto pos = std::lower_bound(sparse_data::keys.begin(), sparse_data::keys.end(), value);
                if (pos == sparse_data::keys.end() || *pos != value) { return count; }
                return bounded(sparse_data::indices[static_cast<std::size_t>(pos - sparse_data::keys.begin())]);
            }
        }
    };

    template<typename ParamTuple, std::size_t... Idx>
    POET_CPP20_CONSTEVAL auto dimensions_of_impl(std::index_sequence<Idx...> /*idxs*/)
      -> std::array<std::size_t, sizeof...(Idx)> {
        using P = std::decay_t<ParamTuple>;
        return std::array<std::size_t, sizeof...(Idx)>{
            sequence_size<typename std::tuple_element_t<Idx, P>::seq_type>::value...
        };
    }

    template<typename ParamTuple>
    POET_CPP20_CONSTEVAL auto dimensions_of() -> std::array<std::size_t, std::tuple_size_v<std::decay_t<ParamTuple>>> {
        return dimensions_of_impl<ParamTuple>(std::make_index_sequence<std::tuple_size_v<std::decay_t<ParamTuple>>>{});
    }

    /// Row-major flat index of the runtime coordinate, or `dispatch_npos` on a miss.
    ///
    /// `seq_lookup::find` already specializes each per-dimension lookup, so one
    /// flattening path serves every sequence shape.
    template<typename ParamTuple, std::size_t... Idx>
    POET_FORCEINLINE auto flat_index(const ParamTuple &params, std::index_sequence<Idx...> /*idxs*/) -> std::size_t {
        using P = std::decay_t<ParamTuple>;
        constexpr auto strides = compute_strides(dimensions_of<P>());

        using lookup = std::tuple<seq_lookup<typename std::tuple_element_t<Idx, P>::seq_type>...>;

        const std::array<std::size_t, sizeof...(Idx)> found = { std::tuple_element_t<Idx, lookup>::find(
          std::get<Idx>(params).runtime_val)... };

        // Bitwise-AND fold, not logical: no per-dimension branch; the offset sums unconditionally — a miss discards it
        // anyway.
        const unsigned hit = ((static_cast<unsigned>(found[Idx] < std::tuple_element_t<Idx, lookup>::count)) & ...);
        const std::size_t flat = ((found[Idx] * strides[Idx]) + ...);

        return (hit != 0) ? flat : dispatch_npos;
    }

    template<typename ParamTuple> POET_FORCEINLINE auto extract_flat_index(const ParamTuple &params) -> std::size_t {
        return flat_index(params, std::make_index_sequence<std::tuple_size_v<std::decay_t<ParamTuple>>>{});
    }

    template<typename A, typename B> struct seq_equal;
    template<typename T, T... A, T... B>
    struct seq_equal<std::integer_sequence<T, A...>, std::integer_sequence<T, B...>>
      : std::bool_constant<((A == B) && ...)> {};

    template<typename... S> struct unique_helper;
    template<> struct unique_helper<> : std::true_type {};
    template<typename Head, typename... Rest>
    struct unique_helper<Head, Rest...>
      : std::bool_constant<(!(seq_equal<Head, Rest>::value || ...) && unique_helper<Rest...>::value)> {};

    /// A `dispatch_param` carries either one sequence or (via `dispatch_set`) a
    /// tuple of them; both flatten into one sequence tuple.
    template<typename S> struct as_seq_tuple {
        using type = std::tuple<S>;
    };
    template<typename... Ts> struct as_seq_tuple<std::tuple<Ts...>> {
        using type = std::tuple<Ts...>;
    };

    template<typename Tuple, std::size_t... Indices>
    POET_CPP20_CONSTEVAL auto extract_sequences_impl(std::index_sequence<Indices...> /*idxs*/) {
        using TupleType = std::remove_reference_t<Tuple>;
        return std::tuple_cat(
          typename as_seq_tuple<typename std::tuple_element_t<Indices, TupleType>::seq_type>::type{}...);
    }

    template<typename Tuple> POET_CPP20_CONSTEVAL auto extract_sequences() {
        using TupleType = std::remove_reference_t<Tuple>;
        return extract_sequences_impl<TupleType>(std::make_index_sequence<std::tuple_size_v<TupleType>>{});
    }

    template<typename Functor, typename... Seq> struct dispatch_result_helper {
        template<typename... Args>
        static auto compute_impl(std::true_type /*use_value_args*/)
          -> decltype(std::declval<Functor &>()(sequence_first<Seq>{}..., std::declval<Args>()...));

        template<typename... Args>
        static auto compute_impl(std::false_type /*use_value_args*/)
          -> decltype(std::declval<Functor &>().template operator()<sequence_first<Seq>::value...>(
            std::declval<Args>()...));

        template<typename... Args>
        static auto compute() -> decltype(compute_impl<Args...>(
          std::integral_constant<bool, std::is_invocable_v<Functor &, sequence_first<Seq>..., Args...>>{}));
    };

    template<typename Functor, typename SequenceTuple, typename... Args> struct dispatch_result;

    template<typename Functor, typename... Seq, typename... Args>
    struct dispatch_result<Functor, std::tuple<Seq...>, Args...> {
        using type = decltype(dispatch_result_helper<Functor, Seq...>::template compute<Args...>());
    };

    template<typename Functor, typename SequenceTuple, typename... Args>
    using dispatch_result_t = typename dispatch_result<Functor, SequenceTuple, Args...>::type;

    template<typename... Args> struct arg_pack {};

    template<typename T>
    inline constexpr bool is_stateless_v = std::is_empty_v<T> && std::is_default_constructible_v<T>;

    template<typename T> struct arg_pass {
        using raw = std::remove_reference_t<T>;
        using raw_unqual = std::remove_cv_t<raw>;
        static constexpr bool is_small_trivial =
          std::is_trivially_copyable_v<raw_unqual> && (sizeof(raw_unqual) <= 2 * sizeof(void *));

        static constexpr bool caller_allows_copy =
          std::is_rvalue_reference_v<T> || (std::is_lvalue_reference_v<T> && std::is_const_v<raw>);

        static constexpr bool by_value = is_small_trivial && caller_allows_copy;

        using type = std::conditional_t<by_value, raw_unqual, T>;
    };

    template<typename T> using pass_t = typename arg_pass<T>::type;

    /// `IC` is the `integral_constant` the functor would receive, value type included.
    template<typename Functor, typename IC, typename ArgPack> struct can_use_value_form : std::false_type {};

    template<typename Functor, typename IC, typename... Args>
    struct can_use_value_form<Functor, IC, arg_pack<Args...>>
      : std::bool_constant<std::is_invocable_v<Functor &, IC, Args &&...>> {};

    template<typename Functor, typename ArgPack, typename R, typename V, V... Values> struct table_builder;

    template<typename Functor, typename... Args, typename R, typename V, V... Values>
    struct table_builder<Functor, arg_pack<Args...>, R, V, Values...> {
        static constexpr V first_value = sequence_first<std::integer_sequence<V, Values...>>::value;

        template<V Value> static POET_FORCEINLINE auto call(Functor &func, pass_t<Args &&>... args) -> R {
            using ic = std::integral_constant<V, Value>;
            if constexpr (can_use_value_form<Functor, ic, arg_pack<Args...>>::value) {
                return func(ic{}, std::forward<Args>(args)...);
            } else {
                return func.template operator()<Value>(std::forward<Args>(args)...);
            }
        }

        // Stateless functors are default-constructed in the thunk, stateful arrive by reference: one signature per
        // entry. Two overloads, not `if constexpr` + two returns: nvcc reports that form as a missing return.
        template<V Value> static POET_CPP20_CONSTEVAL auto make_entry(std::true_type /*stateless*/) {
            return +[](pass_t<Args &&>... args) -> R {
                Functor func{};
                return call<Value>(func, std::forward<Args>(args)...);
            };
        }

        template<V Value> static POET_CPP20_CONSTEVAL auto make_entry(std::false_type /*stateless*/) {
            return +[](Functor &func, pass_t<Args &&>... args) -> R {
                return call<Value>(func, std::forward<Args>(args)...);
            };
        }

        using stateless_tag = std::bool_constant<is_stateless_v<Functor>>;

        template<V Value> static POET_CPP20_CONSTEVAL auto make_entry() { return make_entry<Value>(stateless_tag{}); }

        static POET_CPP20_CONSTEVAL auto make() {
            using fn_type = decltype(make_entry<first_value>());
            return std::array<fn_type, sizeof...(Values)>{ make_entry<Values>()... };
        }
    };

    template<typename Functor, typename ArgPack, typename R, typename V, V... Values>
    POET_CPP20_CONSTEVAL auto make_dispatch_table(std::integer_sequence<V, Values...> /*seq*/) {
        return table_builder<Functor, ArgPack, R, V, Values...>::make();
    }

    template<typename Functor, typename ArgPack, typename SeqTuple, typename IndexSeq> struct nd_table_builder;

    template<typename Functor, typename... Args, typename... Seqs, std::size_t... FlatIndices>
    struct nd_table_builder<Functor, arg_pack<Args...>, std::tuple<Seqs...>, std::index_sequence<FlatIndices...>> {

        static constexpr std::array<std::size_t, sizeof...(Seqs)> dims_ = { sequence_size<Seqs>::value... };
        static constexpr std::array<std::size_t, sizeof...(Seqs)> strides_ = compute_strides(dims_);

        template<std::size_t I, typename Seq> struct get_sequence_value;

        template<std::size_t I, typename V, V... Values>
        struct get_sequence_value<I, std::integer_sequence<V, Values...>> {
            static constexpr std::array<V, sizeof...(Values)> values = { Values... };
            static constexpr V value = values[I];
        };

        template<std::size_t FlatIdx, std::size_t DimIdx>
        static constexpr std::size_t dim_index_v = FlatIdx / strides_[DimIdx] % dims_[DimIdx];

        // Exposes each flat-index dimension as `ic<N>`, which the functor receives; distinct value types per dimension
        // exclude a shared array.
        template<std::size_t FlatIdx, std::size_t... SeqIdx> struct value_extractor {
            template<std::size_t N> using seq_at = std::tuple_element_t<N, std::tuple<Seqs...>>;

            template<std::size_t N>
            using ic = std::integral_constant<typename seq_at<N>::value_type,
              get_sequence_value<dim_index_v<FlatIdx, N>, seq_at<N>>::value>;
        };

        template<std::size_t FlatIdx> struct nd_index_caller {
            template<typename R, std::size_t... SeqIdx>
            static POET_FORCEINLINE auto invoke(Functor &func, std::index_sequence<SeqIdx...> /*idx*/, Args &&...args)
              -> R {
                using VE_local = value_extractor<FlatIdx, SeqIdx...>;
                constexpr bool use_value_form =
                  std::is_invocable_v<Functor &, typename VE_local::template ic<SeqIdx>..., Args &&...>;
                if constexpr (use_value_form) {
                    return func(typename VE_local::template ic<SeqIdx>{}..., std::forward<Args>(args)...);
                } else {
                    return func.template operator()<VE_local::template ic<SeqIdx>::value...>(
                      std::forward<Args>(args)...);
                }
            }

            template<typename R> static POET_FORCEINLINE auto call(Functor &func, pass_t<Args &&>... args) -> R {
                return invoke<R>(func, std::make_index_sequence<sizeof...(Seqs)>{}, std::forward<Args>(args)...);
            }

            template<typename R> static POET_FORCEINLINE auto call_stateless(pass_t<Args &&>... args) -> R {
                Functor func{};
                return invoke<R>(func, std::make_index_sequence<sizeof...(Seqs)>{}, std::forward<Args>(args)...);
            }
        };

        template<typename R> static constexpr auto make_table(std::true_type /*stateless*/) {
            using fn_type = decltype(&nd_index_caller<0>::template call_stateless<R>);
            return std::array<fn_type, sizeof...(FlatIndices)>{
                &nd_index_caller<FlatIndices>::template call_stateless<R>...
            };
        }

        template<typename R> static constexpr auto make_table(std::false_type /*stateless*/) {
            using fn_type = decltype(&nd_index_caller<0>::template call<R>);
            return std::array<fn_type, sizeof...(FlatIndices)>{ &nd_index_caller<FlatIndices>::template call<R>... };
        }

        template<typename R> static constexpr auto make_table() {
            return make_table<R>(std::bool_constant<is_stateless_v<Functor>>{});
        }
    };

    template<typename Functor, typename ArgPack, typename R, typename... Seqs>
    POET_CPP20_CONSTEVAL auto make_nd_dispatch_table(std::tuple<Seqs...> /*seqs*/) {
        constexpr std::size_t total_size = (sequence_size<Seqs>::value * ... * 1);
        return nd_table_builder<Functor, ArgPack, std::tuple<Seqs...>, std::make_index_sequence<total_size>>::
          template make_table<R>();
    }

}// namespace detail

/// \brief Exact set of allowed tuples for sparse dispatch.
///
/// Where a tuple of `dispatch_param`s probes the full cartesian product,
/// `dispatch_set` enumerates only the combinations that exist:
///
/// ```cpp
/// using Shapes = poet::dispatch_set<int, poet::tuple_<2, 2>, poet::tuple_<4, 4>>;
/// poet::dispatch(MatMul{}, Shapes{rows, cols}, a, b, c);
/// ```
///
/// \note Unlike the `dispatch_param` overloads, this path calls **only** the
/// template form `functor.template operator()<Values...>(args...)`. A functor
/// taking `std::integral_constant` parameters will not compile here.
///
/// \tparam ValueType Type every tuple element is converted to.
/// \tparam Tuples The allowed combinations, as `tuple_<...>`. All must have the
///   same arity and be distinct.
template<typename ValueType, typename... Tuples> struct dispatch_set {
  private:
    template<typename TupleHelper> struct convert_tuple;

    template<auto... Vs> struct convert_tuple<tuple_<Vs...>> {
        using type = std::integer_sequence<ValueType, static_cast<ValueType>(Vs)...>;
    };

  public:
    /// The allowed tuples as `std::integer_sequence`s; what `dispatch` matches against.
    using seq_type = std::tuple<typename convert_tuple<Tuples>::type...>;

    /// Number of values in every allowed tuple.
    static constexpr std::size_t tuple_arity = detail::sequence_size<std::tuple_element_t<0, seq_type>>::value;

  private:
    template<typename S> struct same_arity : std::bool_constant<detail::sequence_size<S>::value == tuple_arity> {};

    template<std::size_t... Idx> [[nodiscard]] auto runtime_tuple_impl(std::index_sequence<Idx...> /*idxs*/) const {
        return std::make_tuple(runtime_val[Idx]...);
    }

    std::array<ValueType, tuple_arity> runtime_val;

    static_assert(sizeof...(Tuples) >= 1, "dispatch_set requires at least one allowed tuple");

    static_assert((same_arity<typename convert_tuple<Tuples>::type>::value && ...),
      "All tuples in dispatch_set must have the same arity");

    static_assert(detail::unique_helper<typename convert_tuple<Tuples>::type...>::value,
      "dispatch_set contains duplicate allowed tuples");

  public:
    /// \brief Binds the runtime values to probe. Requires exactly `tuple_arity` of them.
    template<typename... Args, typename = std::enable_if_t<sizeof...(Args) == tuple_arity>>
    explicit dispatch_set(Args &&...args) : runtime_val{ static_cast<ValueType>(std::forward<Args>(args))... } {}

    [[nodiscard]] auto runtime_tuple() const { return runtime_tuple_impl(std::make_index_sequence<tuple_arity>{}); }
};

struct throw_on_no_match_t {};
inline constexpr throw_on_no_match_t throw_on_no_match{};

/// \brief Thrown when a `throw_on_no_match` dispatch has no matching specialization.
struct no_match_error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

namespace detail {

    template<typename R, typename EntryFn, typename FunctorFwd, typename... Args>
    POET_FORCEINLINE auto invoke_table_entry(FunctorFwd &functor, EntryFn entry, Args &&...args) -> R {
        using FT = std::decay_t<FunctorFwd>;
        // `return <void expression>` is valid in a void function: no result-type split needed.
        if constexpr (is_stateless_v<FT>) {
            return entry(std::forward<Args>(args)...);
        } else {
            return entry(static_cast<FT &>(functor), std::forward<Args>(args)...);
        }
    }

    template<bool ThrowOnNoMatch, typename R, typename Functor, typename ParamTuple, typename... Args>
    POET_FORCEINLINE auto dispatch_1d(Functor &functor, ParamTuple const &params, Args &&...args) -> R {
        using FirstParam = std::tuple_element_t<0, std::remove_reference_t<ParamTuple>>;
        using Seq = typename FirstParam::seq_type;
        const auto runtime_val = std::get<0>(params).runtime_val;
        const std::size_t idx = seq_lookup<Seq>::find(runtime_val);

        if (idx < seq_lookup<Seq>::count) {
            using FunctorT = std::decay_t<Functor>;
            static constexpr auto table = make_dispatch_table<FunctorT, arg_pack<Args...>, R>(Seq{});
            return invoke_table_entry<R>(functor, table[idx], std::forward<Args>(args)...);
        }
        if constexpr (ThrowOnNoMatch) {
            throw no_match_error("poet::dispatch: no matching compile-time combination for runtime inputs");
        } else if constexpr (!std::is_void_v<R>) {
            return R{};
        }
    }

    template<bool ThrowOnNoMatch, typename R, typename Functor, typename ParamTuple, typename... Args>
    POET_FORCEINLINE auto dispatch_nd(Functor &functor, ParamTuple const &params, Args &&...args) -> R {
        const std::size_t flat_idx = extract_flat_index(params);
        POET_IF_LIKELY(flat_idx != dispatch_npos) {
            using FunctorT = std::decay_t<Functor>;
            static constexpr auto table =
              make_nd_dispatch_table<FunctorT, arg_pack<Args...>, R>(decltype(extract_sequences<ParamTuple>()){});
            return invoke_table_entry<R>(functor, table[flat_idx], std::forward<Args>(args)...);
        }
        if constexpr (ThrowOnNoMatch) {
            throw no_match_error("poet::dispatch: no matching compile-time combination for runtime inputs");
        } else if constexpr (!std::is_void_v<R>) {
            return R{};
        }
    }

    template<bool ThrowOnNoMatch, typename Functor, typename ParamTuple, typename... Args>
    POET_FORCEINLINE auto dispatch_impl(Functor &functor, ParamTuple const &params, Args &&...args) -> decltype(auto) {
        constexpr std::size_t param_count = std::tuple_size_v<std::remove_reference_t<ParamTuple>>;
        static_assert(param_count >= 1, "poet::dispatch requires at least one dispatch_param");
        using sequences_t = decltype(extract_sequences<ParamTuple>());
        using result_type = dispatch_result_t<Functor, sequences_t, Args &&...>;

        if constexpr (param_count == 1) {
            return dispatch_1d<ThrowOnNoMatch, result_type>(functor, params, std::forward<Args>(args)...);
        } else {
            return dispatch_nd<ThrowOnNoMatch, result_type>(functor, params, std::forward<Args>(args)...);
        }
    }

}// namespace detail

namespace detail {
    template<typename... Ts> struct leading_param_count : std::integral_constant<std::size_t, 0> {};

    template<typename First, typename... Rest>
    struct leading_param_count<First, Rest...>
      : std::integral_constant<std::size_t,
          is_dispatch_param_v<First> ? (1 + leading_param_count<Rest...>::value) : 0> {};

    template<bool ThrowOnNoMatch, typename Functor, std::size_t... ParamIdx, std::size_t... ArgIdx, typename... All>
    POET_FORCEINLINE auto dispatch_split_impl(Functor &functor,
      std::index_sequence<ParamIdx...> /*p*/,
      std::index_sequence<ArgIdx...> /*a*/,
      All &&...all) -> decltype(auto) {

        constexpr std::size_t num_params = sizeof...(ParamIdx);
        auto all_refs = std::forward_as_tuple(std::forward<All>(all)...);
        auto params = std::make_tuple(std::get<ParamIdx>(all_refs)...);

        // `std::move(all_refs)` moves only the tuple; the references inside keep
        // the remaining entries' value categories.
        return dispatch_impl<ThrowOnNoMatch>(functor,
          params,
          std::get<num_params + ArgIdx>(
            std::move(all_refs))...);// NOLINT(bugprone-use-after-move,hicpp-invalid-access-moved)
    }

    template<bool ThrowOnNoMatch, typename Functor, typename FirstParam, typename... Rest>
    POET_FORCEINLINE auto dispatch_variadic_impl(Functor &functor, FirstParam &&first_param, Rest &&...rest)
      -> decltype(auto) {
        constexpr std::size_t num_params = 1 + leading_param_count<Rest...>::value;
        constexpr std::size_t num_args = sizeof...(Rest) + 1 - num_params;

        if constexpr (num_args == 0) {
            auto params = std::make_tuple(std::forward<FirstParam>(first_param), std::forward<Rest>(rest)...);
            return dispatch_impl<ThrowOnNoMatch>(functor, params);
        } else {
            return dispatch_split_impl<ThrowOnNoMatch>(functor,
              std::make_index_sequence<num_params>{},
              std::make_index_sequence<num_args>{},
              std::forward<FirstParam>(first_param),
              std::forward<Rest>(rest)...);
        }
    }
}// namespace detail

/// \brief Dispatches runtime integers to compile-time specializations.
///
/// Accepts leading `dispatch_param` arguments, followed by any remaining
/// arguments, which are forwarded to `functor` untouched. `functor` is invoked
/// in whichever form it provides, with the value form preferred when both are
/// viable (which is what makes a generic lambda work):
///
/// - `functor(std::integral_constant<V, Value>{}..., args...)`: values
/// - `functor.template operator()<Value...>(args...)`: template parameters
///
/// \warning On a miss this overload is **silent**: it returns a
/// default-constructed result (or nothing, for `void`) and never calls
/// `functor`. Prefix the call with `poet::throw_on_no_match` to get a
/// `no_match_error` instead.
///
/// \param functor The callable to specialize. Bound by reference, so a
///   stateful functor's mutations stay visible to the caller.
/// \param first_param First `dispatch_param`.
/// \param rest Further `dispatch_param`s (consecutive ones form a cartesian
///   product), then the arguments to forward.
template<typename Functor,
  typename FirstParam,
  typename... Rest,
  std::enable_if_t<detail::is_dispatch_param_v<FirstParam>, int> = 0>
POET_DISPATCH_ENTRY_INLINE_ auto dispatch(
  Functor &&functor,// NOLINT(cppcoreguidelines-missing-std-forward): the impl binds the
                    // functor as an lvalue ref, so forwarding is a no-op.
  FirstParam &&first_param,
  Rest &&...rest) -> decltype(auto) {
    return detail::dispatch_variadic_impl<false>(
      functor, std::forward<FirstParam>(first_param), std::forward<Rest>(rest)...);
}

/// \brief Tuple overload for `dispatch_param` dispatch.
template<typename Functor,
  typename ParamTuple,
  typename... Args,
  std::enable_if_t<detail::is_dispatch_param_tuple_v<ParamTuple>, int> = 0>
auto dispatch(Functor &&functor,// NOLINT(cppcoreguidelines-missing-std-forward): the impl binds the functor as an
                                // lvalue ref, so forwarding is a no-op.
  ParamTuple const &params,
  Args &&...args) -> decltype(auto) {
    return detail::dispatch_impl<false>(functor, params, std::forward<Args>(args)...);
}

namespace detail {

    /// At or below this many allowed tuples, `dispatch_tuples_impl` keeps the
    /// declaration-order linear fold (a short merged branch chain small sets
    /// compile to); above it, `tuple_tree_matcher`'s O(log N) probe runs.
    inline constexpr std::size_t dispatch_set_linear_max = 8;

    /// An allowed tuple's values as one `std::array`, for constexpr tables.
    template<typename Seq> struct seq_to_array;
    template<typename V, V... Vs> struct seq_to_array<std::integer_sequence<V, Vs...>> {
        static constexpr std::array<V, sizeof...(Vs)> value = { Vs... };
    };

    /// Sorted balanced compare tree over the allowed tuples of a wide
    /// `dispatch_set`. The linear fold walks one compare chain per declared
    /// tuple; this tree visits ceil(log2 N) lexicographic pivots instead. The
    /// probe order differs from declaration order, which is immaterial
    /// because `dispatch_set` rejects duplicate tuples: exactly one candidate
    /// can match, so the same specialization is selected either way.
    template<typename R, typename TupleList, typename RuntimeTuple, typename Functor, typename... Args>
    struct tuple_tree_matcher {
        using TL = std::decay_t<TupleList>;
        using value_type = typename std::tuple_element_t<0, TL>::value_type;

        static constexpr std::size_t count = std::tuple_size_v<TL>;
        static constexpr std::size_t arity = sequence_size<std::tuple_element_t<0, TL>>::value;
        using key_type = std::array<value_type, arity>;
        using arity_indices = std::make_index_sequence<arity>;

        /// The allowed tuples, sorted lexicographically as plain values.
        static constexpr std::array<key_type, count> keys = []() constexpr -> std::array<key_type, count> {
            // std::array's relationals are not constexpr until C++20, so the
            // element-wise lexicographic compare is spelled out.
            std::array<key_type, count> sorted{};
            std::size_t out_idx = 0;
            std::apply(
              [&](const auto &...seqs) constexpr -> void {
                  ((sorted[out_idx++] = seq_to_array<std::decay_t<decltype(seqs)>>::value), ...);
              },
              TL{});
            for (std::size_t front = 1; front < count; ++front) {
                const key_type key = sorted[front];
                std::size_t pos = front;
                while (pos > 0) {
                    std::size_t dim = 0;
                    while (dim < arity && sorted[pos - 1][dim] == key[dim]) { ++dim; }
                    if (dim == arity || key[dim] > sorted[pos - 1][dim]) { break; }
                    sorted[pos] = sorted[pos - 1];
                    --pos;
                }
                sorted[pos] = key;
            }
            return sorted;
        }();

        /// Lexicographic less between the runtime tuple and `keys[Mid]`;
        /// `KeyLeft` picks the operand order. Short-circuits at the first
        /// component that differs.
        template<std::size_t Mid, bool KeyLeft, std::size_t J = 0>
        static POET_FORCEINLINE auto lex_less(const RuntimeTuple &runtime) -> bool {
            const value_type &lhs = KeyLeft ? keys[Mid][J] : std::get<J>(runtime);
            const value_type &rhs = KeyLeft ? std::get<J>(runtime) : keys[Mid][J];
            if constexpr (J + 1 == arity) {
                return lhs < rhs;
            } else {
                return (lhs != rhs) ? (lhs < rhs) : lex_less<Mid, KeyLeft, J + 1>(runtime);
            }
        }

        template<std::size_t I, std::size_t... J>
        static POET_FORCEINLINE auto call_key(std::index_sequence<J...> /*idxs*/, Functor &functor, Args &&...args)
          -> result_holder<R> {
            result_holder<R> res;
            if constexpr (std::is_void_v<R>) {
                functor.template operator()<keys[I][J]...>(std::forward<Args>(args)...);
                res = void_result{};
            } else {
                res = functor.template operator()<keys[I][J]...>(std::forward<Args>(args)...);
            }
            return res;
        }

        template<std::size_t I, std::size_t... J>
        static POET_FORCEINLINE auto
          leaf_match(const RuntimeTuple &runtime, Functor &functor, std::index_sequence<J...> idxs, Args &&...args)
            -> result_holder<R> {
            result_holder<R> res;
            if (((std::get<J>(runtime) == keys[I][J]) && ...)) {
                res = call_key<I>(idxs, functor, std::forward<Args>(args)...);
            }
            return res;
        }

        /// Args are re-forwarded down the recursion; like the linear fold,
        /// only the single matched candidate ever consumes them.
        template<std::size_t Lo, std::size_t Hi>
        static POET_FORCEINLINE auto find_and_call([[maybe_unused]] const RuntimeTuple &runtime,
          [[maybe_unused]] Functor &functor,
          [[maybe_unused]] Args &&...args) -> result_holder<R> {
            if constexpr (Hi - Lo == 0) {
                return result_holder<R>{};
            } else if constexpr (Hi - Lo == 1) {
                return leaf_match<Lo>(runtime, functor, arity_indices{}, std::forward<Args>(args)...);
            } else {
                constexpr std::size_t mid = Lo + ((Hi - Lo) / 2);
                if (lex_less<mid, false>(runtime)) {
                    return find_and_call<Lo, mid>(runtime, functor, std::forward<Args>(args)...);
                }
                if (lex_less<mid, true>(runtime)) {
                    return find_and_call<mid + 1, Hi>(runtime, functor, std::forward<Args>(args)...);
                }
                return call_key<mid>(arity_indices{}, functor, std::forward<Args>(args)...);
            }
        }
    };

    template<bool ThrowOnNoMatch, typename Functor, typename TupleList, typename RuntimeTuple, typename... Args>
    POET_DISPATCH_SET_INLINE_ auto dispatch_tuples_impl(Functor &functor,
      TupleList const & /*tl*/,
      const RuntimeTuple &runtime_tuple,
      Args &&...args)// NOLINT(cppcoreguidelines-missing-std-forward) forwarded inside short-circuiting fold
      -> decltype(auto) {
        using TL = std::decay_t<TupleList>;
        static_assert(std::tuple_size_v<TL> >= 1, "tuple list must contain at least one allowed tuple");

        using first_seq = std::tuple_element_t<0, TL>;
        using result_type = typename seq_call_result<first_seq, std::decay_t<Functor>, std::decay_t<Args>...>::type;

        result_holder<result_type> out;

        // By reference, not by copy: a stateful functor's mutations must be
        // visible to the caller, exactly as on the dispatch_param path.
        using FunctorT = std::decay_t<Functor>;
        FunctorT &functor_ref = functor;

        bool matched = false;
        if constexpr (std::tuple_size_v<TL> <= dispatch_set_linear_max) {
            matched = std::apply(
              [&](auto... seqs) POET_ALWAYS_INLINE_LAMBDA -> bool {
                  return ([&](auto &seq) POET_ALWAYS_INLINE_LAMBDA -> bool {
                      using SeqType = std::decay_t<decltype(seq)>;
                      auto result = seq_matcher<SeqType, result_type, RuntimeTuple, FunctorT, Args...>::match_and_call(
                        runtime_tuple, functor_ref, std::forward<Args>(args)...);

                      if (result.has_value()) {
                          out = std::move(result);
                          return true;
                      }
                      return false;
                  }(seqs) || ...);
              },
              TL{});
        } else {
            out = tuple_tree_matcher<result_type, TL, RuntimeTuple, FunctorT, Args...>::template find_and_call<0,
              std::tuple_size_v<TL>>(runtime_tuple, functor_ref, std::forward<Args>(args)...);
            matched = out.has_value();
        }

        if (matched) {
            if constexpr (std::is_void_v<result_type>) {
                return;
            } else {
                return result_type(std::move(*out));
            }
        }
        if constexpr (ThrowOnNoMatch) {
            throw no_match_error("poet::dispatch: no matching compile-time tuple for runtime inputs");
        } else if constexpr (!std::is_void_v<result_type>) {
            return result_type{};
        }
    }
}// namespace detail

/// \brief Dispatches using a `dispatch_set`.
template<typename Functor, typename ValueType, typename... Tuples, typename... Args>
POET_DISPATCH_SET_INLINE_ auto dispatch(
  Functor &&functor,// NOLINT(cppcoreguidelines-missing-std-forward): the impl binds the
                    // functor as an lvalue ref, so forwarding is a no-op.
  const dispatch_set<ValueType, Tuples...> &set,
  Args &&...args) -> decltype(auto) {
    return detail::dispatch_tuples_impl<false>(functor,
      typename dispatch_set<ValueType, Tuples...>::seq_type{},
      set.runtime_tuple(),
      std::forward<Args>(args)...);
}

/// \brief Throwing overload for `dispatch_set` dispatch.
template<typename Functor, typename ValueType, typename... Tuples, typename... Args>
POET_DISPATCH_SET_INLINE_ auto dispatch(throw_on_no_match_t /*tag*/,
  Functor &&functor,// NOLINT(cppcoreguidelines-missing-std-forward): the impl binds the functor as an lvalue ref, so
                    // forwarding is a no-op.
  const dispatch_set<ValueType, Tuples...> &set,
  Args &&...args) -> decltype(auto) {
    return detail::dispatch_tuples_impl<true>(functor,
      typename dispatch_set<ValueType, Tuples...>::seq_type{},
      set.runtime_tuple(),
      std::forward<Args>(args)...);
}

/// \brief Throwing `dispatch_param` overload.
template<typename Functor,
  typename FirstParam,
  typename... Rest,
  std::enable_if_t<detail::is_dispatch_param_v<FirstParam>, int> = 0>
auto dispatch(throw_on_no_match_t /*tag*/,
  Functor &&functor,// NOLINT(cppcoreguidelines-missing-std-forward): the impl binds the functor as an lvalue ref, so
                    // forwarding is a no-op.
  FirstParam &&first_param,
  Rest &&...rest) -> decltype(auto) {
    return detail::dispatch_variadic_impl<true>(
      functor, std::forward<FirstParam>(first_param), std::forward<Rest>(rest)...);
}

/// \brief Throwing tuple overload for `dispatch_param` dispatch.
template<typename Functor,
  typename ParamTuple,
  typename... Args,
  std::enable_if_t<detail::is_dispatch_param_tuple_v<ParamTuple>, int> = 0>
auto dispatch(throw_on_no_match_t /*tag*/,
  Functor &&functor,// NOLINT(cppcoreguidelines-missing-std-forward): the impl binds the functor as an lvalue ref, so
                    // forwarding is a no-op.
  ParamTuple const &params,
  Args &&...args) -> decltype(auto) {
    return detail::dispatch_impl<true>(functor, params, std::forward<Args>(args)...);
}

}// namespace poet
// END_FILE: dispatch.hpp
/* End inline (angle): dispatch.hpp */
/* Begin inline (angle): static_for.hpp */
// BEGIN_FILE: static_for.hpp

/// \file static_for.hpp
/// \brief Compile-time loop unrolling over integer ranges.

#include <cstddef>
#include <type_traits>
#include <utility>

/* Begin inline (angle): for_utils.hpp */
/* Skipped already inlined: for_utils.hpp */
/* End inline (angle): for_utils.hpp */

namespace poet {

namespace detail {

    template<typename Callable,
      std::ptrdiff_t Begin,
      std::ptrdiff_t Step,
      std::size_t BlockSize,
      std::size_t FullBlocks,
      std::size_t Remainder>
    POET_FORCEINLINE constexpr void run_blocks(Callable &callable) {
        // Isolate the blocks only when there is more than one: a lone block has no
        // register sibling to protect, so outlining it only costs a call.
        if constexpr (FullBlocks > 0) {
            emit_blocks<(FullBlocks > 1), Callable, Begin, Step, BlockSize>(
              callable, std::make_index_sequence<FullBlocks>{});
        }

        if constexpr (Remainder > 0) {
            run_block<Callable, Begin, Step, FullBlocks * BlockSize>(callable, std::make_index_sequence<Remainder>{});
        }
    }

    /// \brief True when `Callable` accepts the loop index as an integral_constant.
    ///
    /// Narrower than `is_invocable` on purpose: detects only the direct `func(ic)`
    /// call, the only call `static_for` performs.
    template<typename Callable, std::ptrdiff_t I>
    constexpr auto detect_takes_index(int /*rank*/) noexcept
      -> decltype(std::declval<Callable &>()(std::integral_constant<std::ptrdiff_t, I>{}), true) {
        return true;
    }

    template<typename Callable, std::ptrdiff_t I> constexpr auto detect_takes_index(long /*rank*/) noexcept -> bool {
        return false;
    }

    template<typename Callable, std::ptrdiff_t I>
    inline constexpr bool takes_index_v = detect_takes_index<Callable, I>(0);

    template<std::ptrdiff_t Begin, std::ptrdiff_t End, std::ptrdiff_t Step>
    POET_CPP20_CONSTEVAL auto default_block_size() noexcept -> std::size_t {
        constexpr auto count = detail::compute_range_count<Begin, End, Step>();
        return count == 0 ? 1 : count;
    }

}// namespace detail

/// \brief Runs a compile-time unrolled loop over `[Begin, End)`.
///
/// `func` may take `std::integral_constant<std::ptrdiff_t, I>` or expose
/// `template <auto I> operator()()`. `BlockSize` defaults to the full range;
/// pass a smaller value to isolate heavier bodies into separate outlined blocks.
///
/// \tparam Begin Initial value of the range.
/// \tparam End Exclusive terminator of the range.
/// \tparam Step Increment applied between iterations (defaults to `1`).
/// \tparam BlockSize Number of iterations expanded per block (defaults to the
///                   total iteration count, or `1` for empty ranges).
template<std::ptrdiff_t Begin,
  std::ptrdiff_t End,
  std::ptrdiff_t Step = 1,
  std::size_t BlockSize = detail::default_block_size<Begin, End, Step>(),
  typename Func>
POET_FORCEINLINE constexpr void static_for(Func &&func) {
    static_assert(BlockSize > 0, "static_for requires BlockSize > 0");

    constexpr auto count = detail::compute_range_count<Begin, End, Step>();
    if constexpr (count == 0) { return; }

    constexpr auto full_blocks = count / BlockSize;
    constexpr auto remainder = count % BlockSize;

    using callable_t = std::remove_reference_t<Func>;
    detail::callable_storage_t<Func> callable(std::forward<Func>(func));

    if constexpr (detail::takes_index_v<callable_t, Begin>) {
        detail::run_blocks<callable_t, Begin, Step, BlockSize, full_blocks, remainder>(callable);
    } else {
        using invoker_t = detail::template_invoker<callable_t>;
        invoker_t invoker{ callable };
        detail::run_blocks<invoker_t, Begin, Step, BlockSize, full_blocks, remainder>(invoker);
    }
}

/// \brief Convenience overload for `static_for<0, End>(func)`.
template<std::ptrdiff_t End, typename Func> POET_FORCEINLINE constexpr void static_for(Func &&func) {
    static_for<0, End>(std::forward<Func>(func));
}

}// namespace poet
// END_FILE: static_for.hpp
/* End inline (angle): static_for.hpp */
/* Begin inline (angle): undef_macros.hpp */
// BEGIN_FILE: undef_macros.hpp
/// \file undef_macros.hpp
/// \brief Undefines every POET macro; `<poet/poet.hpp>` includes it last.
/// With individual headers, include it after all POET macro use.
/// No include guard: the macros.hpp/undef_macros.hpp cycle must be repeatable.

#undef POET_CORE_MACROS_HPP

#undef POET_CPLUSPLUS
#undef POET_UNREACHABLE
#undef POET_FORCEINLINE
#undef POET_ALWAYS_INLINE_LAMBDA
#undef POET_NOINLINE_FLATTEN
#undef POET_LIKELY
#undef POET_UNLIKELY
#undef POET_IF_LIKELY
#undef POET_IF_UNLIKELY
#undef POET_HIGH_OPTIMIZATION
#undef POET_HOT_LOOP
#undef POET_NO_UNROLL
#undef POET_IS_CONSTANT
#undef POET_CPP20_CONSTEVAL
#undef POET_DISPATCH_SET_INLINE_
#undef POET_DISPATCH_ENTRY_INLINE_

#undef POET_PUSH_OPTIMIZE
#undef POET_POP_OPTIMIZE
#undef POET_PUSH_OPTIMIZE_BASE_
#undef POET_PUSH_VECTOR_WIDTH_
#undef POET_PUSH_SVE_BITS_STR_
#undef POET_PUSH_SVE_BITS_VAL_
// END_FILE: undef_macros.hpp
/* End inline (angle): undef_macros.hpp */
// NOLINTEND(llvm-include-order)
// clang-format on
// END_FILE: poet.hpp
/* End inline (angle): poet.hpp */

/* Begin inline (quoted): dispatch_arch.hpp */
// BEGIN_FILE: dispatch_arch.hpp

#include <type_traits>
#include <xsimd/xsimd.hpp>

namespace simdrng {

// Dispatch arch list, selected at compile time via the xsimd inheritance hierarchy.
// x86:     best_arch derives from sse2  -> dispatch across avx512bw / avx2 / sse2
// aarch64: best_arch derives from neon  -> dispatch to neon64
// riscv64: fallback                     -> dispatch to rvv (128-bit fixed VLEN)
//
// Note: xsimd::rvv is detail::rvv<__riscv_v_fixed_vlen> when RVV is active,
// but detail::rvv<0xFFFFFFFF> as a fallback sentinel otherwise.  The dispatch
// TU is compiled with -march=rv64gcv -mrvv-vector-bits=zvl (VLEN=128), so we
// must use the concrete rvv<128> to match the exported symbols.
using rvv128 = xsimd::detail::rvv<128>;

// xsimd's arch hierarchy splits the x86 family: avx* derive from `common`,
// and avx512* derive from `common` independently (avx512bw : avx512dq :
// avx512cd : avx512f : common). So avx512bw is NOT a descendant of sse2 or
// avx. Check all three roots to cover every x86 ISA variant.
//
// The AVX-512 variant targets avx512bw (the x86-64-v4 floor: F+CD+BW+DQ+VL).
// Compared to plain avx512f this unlocks vpmullq (AVX512DQ, used by Philox
// mulhilo) and byte/word permutes (AVX512BW, used by ChaCha shuffles).
// avx512bw derives from avx512f, so the is_base_of_v<avx512f, ...> root check
// below is still correct.
using dispatch_arch_list =
    std::conditional_t<std::is_base_of_v<xsimd::sse2, xsimd::best_arch> ||
                           std::is_base_of_v<xsimd::avx, xsimd::best_arch> ||
                           std::is_base_of_v<xsimd::avx512f, xsimd::best_arch>,
                       xsimd::arch_list<xsimd::avx512bw, xsimd::avx2, xsimd::sse2>,
                       std::conditional_t<std::is_base_of_v<xsimd::neon, xsimd::best_arch>,
                                          xsimd::arch_list<xsimd::neon64>, xsimd::arch_list<rvv128>>>;

} // namespace simdrng
// END_FILE: dispatch_arch.hpp
/* End inline (quoted): dispatch_arch.hpp */
/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */

namespace simdrng {

namespace internal {

/**
 * SIMD state for the ChaCha generator.
 * Contains the matrix state, SIMD block cache, and all generation logic.
 *
 * @tparam Arch The xsimd architecture type.
 * @tparam R Number of ChaCha rounds.
 */
template <class Arch, std::uint8_t R> struct ChaChaState {
  static constexpr auto MATRIX_WORDCOUNT = std::uint8_t{16};
  static constexpr auto KEY_WORDCOUNT = std::uint8_t{8};

  using input_word = std::uint64_t;
  using matrix_word = std::uint32_t;
  using matrix_type = std::array<matrix_word, MATRIX_WORDCOUNT>;
  using simd_type = xsimd::batch<matrix_word, Arch>;
  using working_state_type = std::array<simd_type, MATRIX_WORDCOUNT>;

  static constexpr std::uint8_t SIMD_WIDTH = std::uint8_t{simd_type::size};
  // Guard: SIMD_WIDTH may be 0 when an arch is instantiated in the byte storage
  // but not available at compile time. Operations are only invoked from dispatch
  // TUs compiled with the correct -march flags.
  static_assert(SIMD_WIDTH == 0 || MATRIX_WORDCOUNT % SIMD_WIDTH == 0,
                "ChaCha state must divide evenly into SIMD segments");
  static constexpr std::uint8_t BLOCK_SEGMENTCOUNT =
      SIMD_WIDTH > 0 ? static_cast<std::uint8_t>(MATRIX_WORDCOUNT / SIMD_WIDTH) : 0;
  // Use 2 batches for 512-bit+ SIMD (fewer but wider blocks per batch).
  static constexpr std::uint8_t CACHE_BATCHCOUNT = (simd_type::size >= 16) ? std::uint8_t{2} : std::uint8_t{1};
  static constexpr auto CACHE_BLOCKCOUNT = std::uint8_t{CACHE_BATCHCOUNT * SIMD_WIDTH};
  using cache_block_type = std::array<simd_type, BLOCK_SEGMENTCOUNT>;
  using cache_batch_type = std::array<cache_block_type, SIMD_WIDTH>;
  static_assert(sizeof(cache_block_type) == sizeof(matrix_type),
                "Cache blocks must have the same layout size as a ChaCha block");
  static_assert(std::is_trivially_copyable_v<cache_block_type>, "Cache blocks must be trivially copyable for bit_cast");
  static_assert(std::is_trivially_copyable_v<matrix_type>, "ChaCha blocks must be trivially copyable for bit_cast");

  matrix_type m_state;
  alignas(simd_type::arch_type::alignment()) std::array<cache_batch_type, CACHE_BATCHCOUNT> m_cache;
  std::uint8_t m_cache_index = CACHE_BLOCKCOUNT;

  explicit SIMDRNG_ALWAYS_INLINE ChaChaState(const std::array<matrix_word, KEY_WORDCOUNT> &key,
                                             const input_word counter, const input_word nonce) {
    m_state[0] = 0x61707865;
    m_state[1] = 0x3320646e;
    m_state[2] = 0x79622d32;
    m_state[3] = 0x6b206574;

    poet::static_for<0, KEY_WORDCOUNT>([&](auto I) { m_state[4 + I] = key[I]; });

    m_state[12] = static_cast<matrix_word>(counter & 0xFFFFFFFF);
    m_state[13] = static_cast<matrix_word>(counter >> 32);
    m_state[14] = static_cast<matrix_word>(nonce & 0xFFFFFFFF);
    m_state[15] = static_cast<matrix_word>(nonce >> 32);
  }

  SIMDRNG_ALWAYS_INLINE matrix_type getState(bool prev) const noexcept {
    matrix_type state = m_state;
    if (m_cache_index < CACHE_BLOCKCOUNT || prev) {
      input_word counter = (static_cast<input_word>(state[13]) << 32) | static_cast<input_word>(state[12]);
      counter -= static_cast<input_word>(CACHE_BLOCKCOUNT - m_cache_index);
      if (prev) {
        --counter;
      }
      state[12] = static_cast<matrix_word>(counter & 0xFFFFFFFF);
      state[13] = static_cast<matrix_word>(counter >> 32);
    }
    return state;
  }

  SIMDRNG_ALWAYS_INLINE matrix_type next_block() noexcept {
    if (m_cache_index >= CACHE_BLOCKCOUNT) SIMDRNG_UNLIKELY {
      gen_next_blocks_in_cache();
      m_cache_index = 0;
    }

    const auto cache_batch = m_cache_index / SIMD_WIDTH;
    const auto lane = m_cache_index % SIMD_WIDTH;
    ++m_cache_index;
    return simdrng_bit_cast<matrix_type>(m_cache[cache_batch][lane]);
  }

private:
  static constexpr std::array<matrix_word, SIMD_WIDTH> LANE_OFFSETS = [] {
    std::array<matrix_word, SIMD_WIDTH> offsets{};
    poet::static_for<0, SIMD_WIDTH>([&](auto I) { offsets[I] = static_cast<matrix_word>(I.value); });
    return offsets;
  }();

  SIMDRNG_ALWAYS_INLINE static simd_type make_higher_counter_inc(matrix_word overflow_index) noexcept {
    if (overflow_index >= SIMD_WIDTH) SIMDRNG_LIKELY {
      return simd_type::broadcast(0);
    }

    std::array<matrix_word, SIMD_WIDTH> incs{};
    poet::static_for<1, SIMD_WIDTH>(
        [&](auto I) { incs[I] = static_cast<matrix_word>(overflow_index < static_cast<matrix_word>(I.value)); });
    return simd_type::load_unaligned(incs.data());
  }

  SIMDRNG_ALWAYS_INLINE static void init_state_batches(working_state_type &x, const matrix_type &state,
                                                       simd_type lower_counter_inc,
                                                       simd_type higher_counter_inc) noexcept {
    poet::static_for<0, MATRIX_WORDCOUNT>([&](auto I) { x[I] = simd_type::broadcast(state[I]); });
    x[12] += lower_counter_inc;
    x[13] += higher_counter_inc;
  }

  SIMDRNG_ALWAYS_INLINE static void add_original_state(working_state_type &x, const matrix_type &state,
                                                       simd_type lower_counter_inc,
                                                       simd_type higher_counter_inc) noexcept {
    poet::static_for<0, MATRIX_WORDCOUNT>([&](auto I) { x[I] += simd_type::broadcast(state[I]); });
    x[12] += lower_counter_inc;
    x[13] += higher_counter_inc;
  }

  static void transpose_into_cache(cache_batch_type &cache, working_state_type &x) noexcept {
    auto *SIMDRNG_RESTRICT cache_lanes = cache.data();
    auto *SIMDRNG_RESTRICT working = x.data();
    poet::static_for<0, BLOCK_SEGMENTCOUNT>([&](auto Seg) {
      auto *SIMDRNG_RESTRICT segment_begin = working + Seg * SIMD_WIDTH;
      xsimd::transpose(segment_begin, segment_begin + SIMD_WIDTH);
      poet::static_for<0, SIMD_WIDTH>([&](auto Lane) { cache_lanes[Lane][Seg] = segment_begin[Lane]; });
    });
  }

  SIMDRNG_ALWAYS_INLINE static constexpr void advance_counter(matrix_type &state) noexcept {
    state[12] += SIMD_WIDTH;
    state[13] += static_cast<matrix_word>(state[12] < SIMD_WIDTH);
  }

  template <unsigned A, unsigned B, unsigned C, unsigned D>
  SIMDRNG_ALWAYS_INLINE static void quarter_round(working_state_type &x) noexcept {
    x[A] += x[B];
    x[D] ^= x[A];
    x[D] = xsimd::rotl<16>(x[D]);
    x[C] += x[D];
    x[B] ^= x[C];
    x[B] = xsimd::rotl<12>(x[B]);
    x[A] += x[B];
    x[D] ^= x[A];
    x[D] = xsimd::rotl<8>(x[D]);
    x[C] += x[D];
    x[B] ^= x[C];
    x[B] = xsimd::rotl<7>(x[B]);
  }

  SIMDRNG_ALWAYS_INLINE static void gen_block_batch(cache_batch_type &cache, const matrix_type &state) noexcept {
    const simd_type lower_counter_inc = simd_type::load_unaligned(LANE_OFFSETS.data());
    matrix_word overflow_index = std::numeric_limits<matrix_word>::max() - state[12];
    const simd_type higher_counter_inc = make_higher_counter_inc(overflow_index);

    working_state_type x;
    init_state_batches(x, state, lower_counter_inc, higher_counter_inc);

    poet::static_for<0, R / 2>([&](auto) {
      // Column round: QR(i, i+4, i+8, i+12)
      poet::static_for<0, 4>([&](auto I) {
        constexpr auto i = static_cast<unsigned>(I.value);
        quarter_round<i, i + 4, i + 8, i + 12>(x);
      });
      // Diagonal round: QR(i, ((i+1)%4)+4, ((i+2)%4)+8, ((i+3)%4)+12)
      poet::static_for<0, 4>([&](auto I) {
        constexpr auto i = static_cast<unsigned>(I.value);
        quarter_round<i, ((i + 1) % 4) + 4, ((i + 2) % 4) + 8, ((i + 3) % 4) + 12>(x);
      });
    });

    add_original_state(x, state, lower_counter_inc, higher_counter_inc);
    transpose_into_cache(cache, x);
  }

  SIMDRNG_ALWAYS_INLINE constexpr void gen_next_blocks_in_cache() noexcept {
    auto state = m_state;
    poet::static_for<0, CACHE_BATCHCOUNT>([&](auto Batch) {
      gen_block_batch(m_cache[Batch], state);
      advance_counter(state);
    });
    m_state = state;
  }
};

/**
 * Result from the runtime dispatch initialization for ChaChaSIMD.
 */
struct ChaChaSIMDInitResult {
  using matrix_type = std::array<std::uint32_t, 16>;
  using next_block_fn = matrix_type (*)(void *SIMDRNG_RESTRICT) noexcept;
  using get_state_fn = matrix_type (*)(const void *, bool) noexcept;
  using set_state_fn = void (*)(void *, const matrix_type &) noexcept;
  using get_cache_index_fn = std::uint8_t (*)(const void *) noexcept;
  next_block_fn next_block;
  get_state_fn get_state;
  set_state_fn set_state;
  get_cache_index_fn get_cache_index;
  std::size_t simd_size;
};

/**
 * Functor used by xsimd::dispatch to initialize a ChaChaSIMD instance.
 */
template <std::uint8_t R> struct ChaChaSIMDInitFunctor {
  void *state_storage;
  const std::array<std::uint32_t, 8> key;
  const std::uint64_t counter, nonce;

  template <class Arch> ChaChaSIMDInitResult operator()(Arch /*arch*/) const noexcept;
};

template <std::uint8_t R>
template <class Arch>
ChaChaSIMDInitResult ChaChaSIMDInitFunctor<R>::operator()(Arch /*arch*/) const noexcept {
  using State = ChaChaState<Arch, R>;
  static_assert(sizeof(State) <= 2176, "ChaChaState exceeds StateStorage capacity");
  static_assert(alignof(State) <= 64, "ChaChaState exceeds StateStorage alignment");
  new (state_storage) State(key, counter, nonce);
  return {
      +[](void *SIMDRNG_RESTRICT s) noexcept -> ChaChaSIMDInitResult::matrix_type {
        return static_cast<State *>(s)->next_block();
      },
      +[](const void *s, bool prev) noexcept -> ChaChaSIMDInitResult::matrix_type {
        return static_cast<const State *>(s)->getState(prev);
      },
      +[](void *s, const ChaChaSIMDInitResult::matrix_type &matrix) noexcept {
        auto *state = static_cast<State *>(s);
        state->m_state = matrix;
        state->m_cache_index = State::CACHE_BLOCKCOUNT;
      },
      +[](const void *s) noexcept -> std::uint8_t { return static_cast<const State *>(s)->m_cache_index; },
      std::size_t{State::SIMD_WIDTH},
  };
}

#define SIMDRNG_CHACHA_EXTERN_TEMPLATE(R, Arch)                                                                        \
  extern template SIMDRNG_LOCAL ChaChaSIMDInitResult ChaChaSIMDInitFunctor<R>::operator()<Arch>(Arch) const noexcept

#if SIMDRNG_ARCH_X86_64
SIMDRNG_CHACHA_EXTERN_TEMPLATE(8, xsimd::sse2);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(12, xsimd::sse2);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(20, xsimd::sse2);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(8, xsimd::avx2);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(12, xsimd::avx2);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(20, xsimd::avx2);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(8, xsimd::avx512bw);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(12, xsimd::avx512bw);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(20, xsimd::avx512bw);
#elif SIMDRNG_ARCH_AARCH64
SIMDRNG_CHACHA_EXTERN_TEMPLATE(8, xsimd::neon64);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(12, xsimd::neon64);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(20, xsimd::neon64);
#if XSIMD_WITH_SVE
SIMDRNG_CHACHA_EXTERN_TEMPLATE(8, xsimd::sve);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(12, xsimd::sve);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(20, xsimd::sve);
#endif
#elif SIMDRNG_ARCH_RISCV64
SIMDRNG_CHACHA_EXTERN_TEMPLATE(8, xsimd::detail::rvv<128>);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(12, xsimd::detail::rvv<128>);
SIMDRNG_CHACHA_EXTERN_TEMPLATE(20, xsimd::detail::rvv<128>);
#endif

#undef SIMDRNG_CHACHA_EXTERN_TEMPLATE

} // namespace internal

/**
 * ChaChaSIMD: runtime SIMD dispatch via inline union + function pointers.
 * No heap allocation, no virtual dispatch.
 *
 * @tparam R Number of ChaCha rounds.
 */
template <std::uint8_t R = 20> class ChaChaSIMD {
public:
  static constexpr auto MATRIX_WORDCOUNT = std::uint8_t{16};
  static constexpr auto KEY_WORDCOUNT = std::uint8_t{8};

  using result_type = std::uint64_t;
  using input_word = std::uint64_t;
  using matrix_word = std::uint32_t;
  using matrix_type = std::array<matrix_word, MATRIX_WORDCOUNT>;
  using result_cache_type = std::array<result_type, MATRIX_WORDCOUNT / 2>;

  static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept { return (std::numeric_limits<result_type>::min)(); }
  static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept { return (std::numeric_limits<result_type>::max)(); }

  static constexpr SIMDRNG_ALWAYS_INLINE matrix_type results_to_block(const result_cache_type &results) noexcept {
    return simdrng_bit_cast<matrix_type>(results);
  }

  static constexpr SIMDRNG_ALWAYS_INLINE result_cache_type block_to_results(const matrix_type &block) noexcept {
    return simdrng_bit_cast<result_cache_type>(block);
  }

  static constexpr std::array<matrix_word, KEY_WORDCOUNT> seed_to_key(result_type seed) noexcept {
    std::array<matrix_word, KEY_WORDCOUNT> key{};
    // SplitMix64 expansion: 1 uint64 seed -> 4 uint64 -> 8 uint32
    auto state = seed;
    for (std::uint8_t i = 0; i < 4; ++i) {
      state += 0x9e3779b97f4a7c15ULL;
      auto z = state;
      z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
      z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
      z = z ^ (z >> 31);
      key[std::size_t{i} * 2] = static_cast<matrix_word>(z);
      key[std::size_t{i} * 2 + 1] = static_cast<matrix_word>(z >> 32);
    }
    return key;
  }

  explicit SIMDRNG_ALWAYS_INLINE ChaChaSIMD(result_type seed, const input_word counter = 0, const input_word nonce = 0)
      : ChaChaSIMD(seed_to_key(seed), counter, nonce) {}

  explicit SIMDRNG_ALWAYS_INLINE ChaChaSIMD(const std::array<matrix_word, KEY_WORDCOUNT> &key, const input_word counter,
                                            const input_word nonce) {
    auto result =
        xsimd::dispatch<dispatch_arch_list>(internal::ChaChaSIMDInitFunctor<R>{m_state.data, key, counter, nonce})();
    m_next_block = result.next_block;
    m_get_state = result.get_state;
    m_set_state = result.set_state;
    m_get_cache_index = result.get_cache_index;
    m_simd_size = result.simd_size;
  }

  SIMDRNG_ALWAYS_INLINE constexpr result_type operator()() noexcept {
    if (m_result_index >= m_result_cache.size()) SIMDRNG_UNLIKELY {
      m_result_cache = block_to_results(m_next_block(m_state.data));
      m_result_index = 0;
    }
    return m_result_cache[m_result_index++];
  }

  SIMDRNG_ALWAYS_INLINE constexpr double uniform() noexcept {
    return static_cast<double>(operator()() >> 11) * 0x1.0p-53;
  }

  // Bulk fill, bit-identical to n consecutive operator() calls. Drains the
  // partial result-cache prefix, then refills a block (8 results) at a time via
  // the dispatched next_block and copies straight to `out`, always parking the
  // last block in m_result_cache and the cursor so the next operator() resumes
  // the exact stream.
  void generate(result_type *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    constexpr std::size_t sz = MATRIX_WORDCOUNT / 2; // results per block (8)
    std::size_t produced = 0;
    std::uint8_t ri = m_result_index;
    if (ri < sz) {
      const std::size_t avail = sz - ri;
      const std::size_t take = avail < n ? avail : n;
      std::memcpy(out, m_result_cache.data() + ri, take * sizeof(result_type));
      ri = static_cast<std::uint8_t>(ri + take);
      produced = take;
    }
    while (produced < n) {
      m_result_cache = block_to_results(m_next_block(m_state.data));
      const std::size_t rem = n - produced;
      const std::size_t take = rem < sz ? rem : sz;
      std::memcpy(out + produced, m_result_cache.data(), take * sizeof(result_type));
      produced += take;
      ri = static_cast<std::uint8_t>(take); // sz -> cursor at end (exhausted)
    }
    m_result_index = ri;
  }

  void fill_uniform(double *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    constexpr std::size_t kChunk = 256;
    alignas(64) std::array<result_type, kChunk> buf;
    std::size_t done = 0;
    while (done < n) {
      const std::size_t take = (n - done) < kChunk ? (n - done) : kChunk;
      generate(buf.data(), take);
      for (std::size_t i = 0; i < take; ++i)
        out[done + i] = static_cast<double>(buf[i] >> 11) * 0x1.0p-53;
      done += take;
    }
  }

  SIMDRNG_ALWAYS_INLINE constexpr matrix_type block() noexcept {
    if (m_result_index < m_result_cache.size()) {
      auto cached_block = results_to_block(m_result_cache);
      m_result_index = static_cast<std::uint8_t>(m_result_cache.size());
      return cached_block;
    }
    return m_next_block(m_state.data);
  }

  SIMDRNG_ALWAYS_INLINE constexpr matrix_type getState() const noexcept {
    return m_get_state(m_state.data, m_result_index < m_result_cache.size());
  }

  matrix_type getStateForSerde() const noexcept { return m_get_state(m_state.data, false); }

  void setState(const matrix_type &matrix) noexcept { m_set_state(m_state.data, matrix); }

  const result_cache_type &result_cache() const noexcept { return m_result_cache; }
  void set_result_cache(const result_cache_type &cache) noexcept { m_result_cache = cache; }
  std::uint8_t result_index() const noexcept { return m_result_index; }
  void set_result_index(std::uint8_t idx) noexcept { m_result_index = idx; }

  SIMDRNG_ALWAYS_INLINE size_t getSIMDSize() const noexcept { return m_simd_size; }

private:
  using next_block_fn = internal::ChaChaSIMDInitResult::next_block_fn;
  using get_state_fn = internal::ChaChaSIMDInitResult::get_state_fn;
  using set_state_fn = internal::ChaChaSIMDInitResult::set_state_fn;
  using get_cache_index_fn = internal::ChaChaSIMDInitResult::get_cache_index_fn;

  // Raw byte storage for the arch-specific ChaChaState.
  // Typed union is not viable: xsimd batch types have different sizeof
  // across TUs compiled with different -march flags (ODR divergence).
  // Max is avx512bw: 64B state + 2048B cache + 1B index + padding = 2176 bytes.
  struct StateStorage {
    static constexpr std::size_t SIZE = 2176;
    static constexpr std::size_t ALIGN = 64;
    alignas(ALIGN) unsigned char data[SIZE];
  };

  // Value-initialised so the type-erased storage is never read uninitialised
  // (the per-arch State is written into m_state.data by the dispatch functor in
  // the constructor body). Zeroing 2176 B once per construction is negligible
  // next to the dispatch call that follows.
  alignas(64) StateStorage m_state{};
  next_block_fn m_next_block = nullptr;
  get_state_fn m_get_state = nullptr;
  set_state_fn m_set_state = nullptr;
  get_cache_index_fn m_get_cache_index = nullptr;
  std::size_t m_simd_size = 0;
  result_cache_type m_result_cache{};
  std::uint8_t m_result_index = static_cast<std::uint8_t>(m_result_cache.size());
};

#ifndef XSIMD_NO_SUPPORTED_ARCHITECTURE
/**
 * ChaChaNative: uses the best architecture available at compile time.
 * Zero indirection — direct calls to ChaChaState methods.
 *
 * @tparam R Number of ChaCha rounds.
 */
template <std::uint8_t R = 20> class ChaChaNative {
public:
  static constexpr auto MATRIX_WORDCOUNT = std::uint8_t{16};
  static constexpr auto KEY_WORDCOUNT = std::uint8_t{8};

  using result_type = std::uint64_t;
  using input_word = std::uint64_t;
  using matrix_word = std::uint32_t;
  using matrix_type = std::array<matrix_word, MATRIX_WORDCOUNT>;
  using result_cache_type = std::array<result_type, MATRIX_WORDCOUNT / 2>;

  static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept { return (std::numeric_limits<result_type>::min)(); }
  static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept { return (std::numeric_limits<result_type>::max)(); }

  explicit ChaChaNative(result_type seed, const input_word counter = 0, const input_word nonce = 0)
      : ChaChaNative(ChaChaSIMD<R>::seed_to_key(seed), counter, nonce) {}

  ChaChaNative(const std::array<matrix_word, KEY_WORDCOUNT> &key, const input_word counter, const input_word nonce)
      : m_state(key, counter, nonce) {}

  SIMDRNG_ALWAYS_INLINE constexpr result_type operator()() noexcept {
    if (m_result_index >= m_result_cache.size()) SIMDRNG_UNLIKELY {
      m_result_cache = ChaChaSIMD<R>::block_to_results(m_state.next_block());
      m_result_index = 0;
    }
    return m_result_cache[m_result_index++];
  }

  SIMDRNG_ALWAYS_INLINE constexpr double uniform() noexcept {
    return static_cast<double>(operator()() >> 11) * 0x1.0p-53;
  }

  // Bulk fill, bit-identical to n consecutive operator() calls (see ChaChaSIMD).
  void generate(result_type *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    constexpr std::size_t sz = MATRIX_WORDCOUNT / 2;
    std::size_t produced = 0;
    std::uint8_t ri = m_result_index;
    if (ri < sz) {
      const std::size_t avail = sz - ri;
      const std::size_t take = avail < n ? avail : n;
      std::memcpy(out, m_result_cache.data() + ri, take * sizeof(result_type));
      ri = static_cast<std::uint8_t>(ri + take);
      produced = take;
    }
    while (produced < n) {
      m_result_cache = ChaChaSIMD<R>::block_to_results(m_state.next_block());
      const std::size_t rem = n - produced;
      const std::size_t take = rem < sz ? rem : sz;
      std::memcpy(out + produced, m_result_cache.data(), take * sizeof(result_type));
      produced += take;
      ri = static_cast<std::uint8_t>(take);
    }
    m_result_index = ri;
  }

  void fill_uniform(double *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    constexpr std::size_t kChunk = 256;
    alignas(64) std::array<result_type, kChunk> buf;
    std::size_t done = 0;
    while (done < n) {
      const std::size_t take = (n - done) < kChunk ? (n - done) : kChunk;
      generate(buf.data(), take);
      for (std::size_t i = 0; i < take; ++i)
        out[done + i] = static_cast<double>(buf[i] >> 11) * 0x1.0p-53;
      done += take;
    }
  }

  SIMDRNG_ALWAYS_INLINE constexpr matrix_type block() noexcept {
    if (m_result_index < m_result_cache.size()) {
      auto cached_block = ChaChaSIMD<R>::results_to_block(m_result_cache);
      m_result_index = static_cast<std::uint8_t>(m_result_cache.size());
      return cached_block;
    }
    return m_state.next_block();
  }

  SIMDRNG_ALWAYS_INLINE constexpr matrix_type getState() const noexcept {
    return m_state.getState(m_result_index < m_result_cache.size());
  }

  matrix_type getStateForSerde() const noexcept { return m_state.getState(false); }

  void setState(const matrix_type &matrix) noexcept {
    m_state.m_state = matrix;
    m_state.m_cache_index = State::CACHE_BLOCKCOUNT;
  }

  const result_cache_type &result_cache() const noexcept { return m_result_cache; }
  void set_result_cache(const result_cache_type &cache) noexcept { m_result_cache = cache; }
  std::uint8_t result_index() const noexcept { return m_result_index; }
  void set_result_index(std::uint8_t idx) noexcept { m_result_index = idx; }

  SIMDRNG_ALWAYS_INLINE size_t getSIMDSize() const noexcept { return std::size_t{State::SIMD_WIDTH}; }

private:
  using State = internal::ChaChaState<xsimd::best_arch, R>;
  State m_state;
  result_cache_type m_result_cache{};
  std::uint8_t m_result_index = static_cast<std::uint8_t>(m_result_cache.size());
};
#endif // XSIMD_NO_SUPPORTED_ARCHITECTURE

// Convenience aliases for common ChaCha variants.
using ChaCha8SIMD = ChaChaSIMD<8>;
using ChaCha12SIMD = ChaChaSIMD<12>;
using ChaCha20SIMD = ChaChaSIMD<20>;

#ifndef XSIMD_NO_SUPPORTED_ARCHITECTURE
using ChaCha8Native = ChaChaNative<8>;
using ChaCha12Native = ChaChaNative<12>;
using ChaCha20Native = ChaChaNative<20>;
#endif // XSIMD_NO_SUPPORTED_ARCHITECTURE

} // namespace simdrng
// END_FILE: chacha_simd.hpp
/* End inline (quoted): chacha_simd.hpp */
/* Begin inline (quoted): philox_simd.hpp */
// BEGIN_FILE: philox_simd.hpp

#include <array>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <type_traits>

/* Begin inline (angle): poet.hpp */
/* Skipped already inlined: poet.hpp */
/* End inline (angle): poet.hpp */

/* Begin inline (quoted): dispatch_arch.hpp */
/* Skipped already inlined: dispatch_arch.hpp */
/* End inline (quoted): dispatch_arch.hpp */
/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */
/* Begin inline (quoted): philox.hpp */
/* Skipped already inlined: philox.hpp */
/* End inline (quoted): philox.hpp */

namespace simdrng {

namespace internal {

template <class Arch, std::uint8_t N, std::uint8_t W, std::uint8_t R> struct PhiloxState {
  static_assert(N == 2 || N == 4, "Philox N must be 2 or 4");
  static_assert(W == 32 || W == 64, "Philox W must be 32 or 64");

  using word_type = std::conditional_t<W == 32, std::uint32_t, std::uint64_t>;
  using counter_type = std::array<word_type, N>;
  using key_type = std::array<word_type, N / 2>;
  using result_type = std::uint64_t;
  static constexpr auto RESULTS_PER_BLOCK = std::uint8_t{N * W / 64};

  using simd_type = xsimd::batch<word_type, Arch>;
  static constexpr std::uint8_t SIMD_WIDTH = std::uint8_t{simd_type::size};

  static constexpr std::uint16_t CACHE_SIZE = 256;
  static constexpr std::uint16_t BLOCKS_PER_CACHE = CACHE_SIZE / RESULTS_PER_BLOCK;
  static_assert(CACHE_SIZE % RESULTS_PER_BLOCK == 0, "CACHE_SIZE must be a multiple of RESULTS_PER_BLOCK");
  static constexpr std::uint16_t BATCHES_PER_CACHE = SIMD_WIDTH == 0 ? 1 : BLOCKS_PER_CACHE / SIMD_WIDTH;
  static_assert(SIMD_WIDTH == 0 || BLOCKS_PER_CACHE % SIMD_WIDTH == 0,
                "BLOCKS_PER_CACHE must be a multiple of SIMD_WIDTH");

  // How many independent counter batches to run with their R-round chains
  // interleaved. Each batch is a serial multiply-dependency chain that leaves
  // most ALU ports idle while it waits on latency; interleaving K of them fills
  // those ports. K is budgeted from the vector register file for *this* arch
  // (poet::vector_register_count() is consteval and reflects the ISA the TU is
  // compiled for: 16 for SSE2/AVX2, 32 for AVX-512), shared between the K*N live
  // counter words and the per-round multiply transients — no per-combo literals.
  //
  // The scratch reserve scales with the widening-multiply cost, which depends on
  // W. The 64-bit mul_hilo synthesises 64x64->128 from four 32x32 partials plus
  // a carry/shift tree (~half the file of live transients); reserving VREG/2
  // gives K=(VREG/2)/N. On avx2 N=4 that is K=2, which is the *measured optimum*:
  // the 64-bit kernel is ALU-port-bound (~925 vector-ALU uops per 2-batch group
  // / 3 ports ~= 308 cyc floor), so more interleave only adds register pressure
  // and slips (K=3..6 all regress; a K=2..6 sweep confirms K=2 is the peak).
  //
  // The 32-bit path multiplies with a cheap mulhi and leaves the kernel
  // latency-bound rather than port-bound, so extra interleave keeps paying off:
  // devote the *whole* file to counters (reserve 0 -> K=VREG/N) and let the wider
  // ILP hide the multiply latency. The counter spills this costs land on the
  // otherwise-idle load ports. Measured avx2 N=4 W=32 optimum is K=4 (+5% over
  // the old K=2; the K=2..6 sweep peaks there and falls off by K=5). For W=64
  // this expression is identical to the prior (VREG/2)/N, so the 64-bit codegen
  // is unchanged.
  static constexpr std::uint16_t INTERLEAVE = []() constexpr -> std::uint16_t {
#if defined(_MSC_VER) && !defined(__clang__)
    // MSVC's frontend cost is superlinear in inlined-body size, and gen_block_group<K>
    // expands to R*K fully-inlined round chains (each with the multi-partial fused
    // mul_hilo). At the register-budgeted K (up to 8 on AVX-512) that is minutes per
    // dispatch TU — the build blew past the CI cap. K only reorders independent batches
    // for ILP; the cache output is bit-identical for any K (see gen_block_group). MSVC's
    // codegen isn't what this knob tunes, so pin K=1 there: same results, tractable build.
    return std::uint16_t{1};
#else
    const std::size_t vreg = poet::vector_register_count();
    const std::size_t scratch = (W >= 64) ? vreg / 2 : 0;
    std::size_t k = (vreg - scratch) / N;
    if (k < 1)
      k = 1;
    if (k > BATCHES_PER_CACHE)
      k = BATCHES_PER_CACHE;
    return static_cast<std::uint16_t>(k);
#endif
  }();

  counter_type m_counter;
  key_type m_key;

  explicit SIMDRNG_ALWAYS_INLINE PhiloxState(const key_type &key, const counter_type &counter) noexcept
      : m_counter(counter), m_key(key) {}

  SIMDRNG_ALWAYS_INLINE void populate_cache(std::array<result_type, CACHE_SIZE> &SIMDRNG_RESTRICT cache) noexcept {
    constexpr std::uint16_t K = INTERLEAVE;
    // Index/extent arithmetic uses std::size_t (the native pointer-width index
    // on this target): a narrow fixed-width loop counter would force the
    // compiler to re-mask to width on every increment/compare. word_type stays
    // exact (it defines the RNG/SIMD-lane semantics).
    constexpr std::size_t STRIDE = static_cast<std::size_t>(SIMD_WIDTH) * RESULTS_PER_BLOCK;
    constexpr std::size_t FULL_GROUPS = BATCHES_PER_CACHE / K;
    constexpr std::size_t REMAINDER = BATCHES_PER_CACHE % K;

    auto counter = m_counter;
    result_type *out = cache.data();
    // Runtime loop (not static_for) over the full K-batch groups: this bounds
    // the live set GCC sees to one group, so it can't unroll all
    // BATCHES_PER_CACHE batches into one block and spill. The loop-carried
    // counter/out keep iterations from being interleaved (and re-spilling).
    for (std::size_t g = 0; g < FULL_GROUPS; ++g) {
      gen_block_group<K>(out, counter, m_key);
      out += static_cast<std::size_t>(K) * STRIDE;
      advance_counter(counter, static_cast<word_type>(K * SIMD_WIDTH));
    }
    if constexpr (REMAINDER > 0) {
      gen_block_group<REMAINDER>(out, counter, m_key);
      advance_counter(counter, static_cast<word_type>(REMAINDER * SIMD_WIDTH));
    }
    m_counter = counter;
  }

  counter_type getCounter(bool prev, std::uint16_t cache_index) const noexcept {
    counter_type ctr = m_counter;
    auto consumed = static_cast<word_type>(cache_index / RESULTS_PER_BLOCK);
    auto back_off = static_cast<word_type>(BLOCKS_PER_CACHE) - consumed;
    if (prev)
      ++back_off;
    // Two's-complement: subtract back_off via advance_counter(-back_off).
    advance_counter(ctr, static_cast<word_type>(0) - back_off);
    return ctr;
  }

  const counter_type &getRawCounter() const noexcept { return m_counter; }

  const key_type &getKey() const noexcept { return m_key; }

  void setState(const counter_type &ctr, const key_type &key) noexcept {
    m_counter = ctr;
    m_key = key;
  }

private:
  using C = PhiloxConstants<N, W>;

  static SIMDRNG_ALWAYS_INLINE void advance_counter(counter_type &ctr, word_type amount) noexcept {
    word_type old = ctr[0];
    ctr[0] += amount;
    if constexpr (N >= 2) {
      if (ctr[0] < old) { // carry
        for (std::uint8_t i = 1; i < N; ++i) {
          if (++ctr[i] != 0)
            break;
        }
      }
    }
  }

  static SIMDRNG_ALWAYS_INLINE void simd_single_round(std::array<simd_type, N> &ctr, key_type &key) noexcept {
    // Data-driven round, generic over N/2 counter pairs (see PhiloxConstants).
    // poet::static_for unrolls at compile time so the PERM lookups and lane
    // indices fold away. The lambda bodies carry SIMDRNG_ALWAYS_INLINE_LAMBDA so
    // GCC inlines them instead of cloning each heavy round into its own function.
    constexpr std::uint8_t PAIRS = N / 2;
    std::array<simd_type, PAIRS> hi;
    std::array<simd_type, PAIRS> lo;
    poet::static_for<0, PAIRS>([&](auto J) SIMDRNG_ALWAYS_INLINE_LAMBDA {
      auto [h, l] = xsimd::mul_hilo(ctr[2 * J], simd_type::broadcast(C::MUL[J]));
      hi[J] = h;
      lo[J] = l;
    });
    // Write the permuted result back into `ctr` in place. Pair J reads only its
    // own old odd word ctr[2J+1] (consumed before being overwritten) and the
    // already-computed hi/lo[PERM[J]]; the even word ctr[2J] is dead after the
    // multiply above. So no extra `out[N]` array is needed — the per-batch
    // persistent footprint stays at the N counter registers, which is the
    // headroom the interleaved kernel below spends on ILP.
    poet::static_for<0, PAIRS>([&](auto J) SIMDRNG_ALWAYS_INLINE_LAMBDA {
      constexpr std::uint8_t S = C::PERM[J];
      const simd_type even = hi[S] ^ ctr[2 * J + 1] ^ simd_type::broadcast(key[J]);
      ctr[2 * J + 1] = lo[S];
      ctr[2 * J] = even;
    });
    poet::static_for<0, PAIRS>([&](auto J) SIMDRNG_ALWAYS_INLINE_LAMBDA { key[J] += C::BUMP[J]; });
  }

  static SIMDRNG_ALWAYS_INLINE void init_counter_batch(std::array<simd_type, N> &ctr_simd,
                                                       const counter_type &counter) noexcept {
    alignas(simd_type::arch_type::alignment()) std::array<word_type, SIMD_WIDTH> offsets{};
    poet::static_for<0, SIMD_WIDTH>([&](auto I)
                                        SIMDRNG_ALWAYS_INLINE_LAMBDA { offsets[I] = static_cast<word_type>(I.value); });

    auto carry = simd_type::load_aligned(offsets.data());
    poet::static_for<0, N>([&](auto I) SIMDRNG_ALWAYS_INLINE_LAMBDA {
      auto base = simd_type::broadcast(counter[I]);
      auto val = base + carry;
      ctr_simd[I] = val;
      if constexpr (I + 1 < N) {
        carry = xsimd::select(val < base, simd_type::broadcast(word_type{1}), simd_type::broadcast(word_type{0}));
      }
    });
  }

  static SIMDRNG_ALWAYS_INLINE void store_blocks_to_cache(result_type *cache,
                                                          const std::array<simd_type, N> &ctr_simd) noexcept {
    // A block is RESULTS_PER_BLOCK u64 outputs; each output is assembled from
    // WORDS_PER_RESULT = 64/W consecutive lane-words (1 for W=64, 2 for W=32).
    // When each word maps 1:1 to an output (RESULTS_PER_BLOCK == N, i.e. every
    // counter word is already a full u64) and the matrix is square
    // (N == SIMD_WIDTH), the block-major layout is exactly the transpose of the
    // N x SIMD_WIDTH counter matrix — a few shuffles instead of N*SIMD_WIDTH
    // scalar lane extracts. This geometric predicate replaces the old `W == 64`
    // literal; the generic scatter below handles every other (N, W, Arch) combo.
    constexpr bool kSquareTranspose = (RESULTS_PER_BLOCK == N) && (N == SIMD_WIDTH);
    if constexpr (kSquareTranspose) {
      std::array<simd_type, SIMD_WIDTH> regs;
      poet::static_for<0, N>([&](auto I) SIMDRNG_ALWAYS_INLINE_LAMBDA { regs[I] = ctr_simd[I]; });
      xsimd::transpose(regs.data(), regs.data() + SIMD_WIDTH);
      poet::static_for<0, SIMD_WIDTH>(
          [&](auto Lane) SIMDRNG_ALWAYS_INLINE_LAMBDA { regs[Lane].store_aligned(cache + Lane * RESULTS_PER_BLOCK); });
    } else {
      constexpr std::uint8_t WORDS_PER_RESULT = static_cast<std::uint8_t>(64 / W);
      alignas(simd_type::arch_type::alignment()) std::array<word_type, SIMD_WIDTH> regs[N];
      poet::static_for<0, N>([&](auto I) SIMDRNG_ALWAYS_INLINE_LAMBDA { ctr_simd[I].store_aligned(regs[I].data()); });
      // One dynamic_for over the lanes, in the (lane) running-index form: Unroll ==
      // SIMD_WIDTH so the block is fully unrolled at compile time, but `lane` stays a
      // *runtime* running value, so the per-lane base address is one induction value
      // rather than SIMD_WIDTH materialized constants — no scatter-offset spills.
      // The within-block assembly (RESULTS_PER_BLOCK results, each WORDS_PER_RESULT =
      // 64/W lane-words) is two plain loops over built-in std::size_t with constant
      // bounds: the optimizer unrolls them (so codegen matches a full static unroll),
      // the size_t subscript dodges the MSVC integral_constant chained-subscript parse
      // bug, and — critically — flattening to a single dynamic_for avoids the nested
      // pack-expansion-of-pack-expansion that makes MSVC's frontend blow up (the
      // triple-nested form compiled but never finished within the 6h CI build cap).
      poet::dynamic_for<SIMD_WIDTH>(std::size_t{SIMD_WIDTH}, [&](std::size_t lane) SIMDRNG_ALWAYS_INLINE_LAMBDA {
        result_type *const out = cache + lane * RESULTS_PER_BLOCK;
        for (std::size_t k = 0; k < RESULTS_PER_BLOCK; ++k) {
          result_type acc = 0;
          for (std::size_t wd = 0; wd < WORDS_PER_RESULT; ++wd) {
            acc |= static_cast<result_type>(regs[k * WORDS_PER_RESULT + wd][lane]) << (wd * W);
          }
          out[k] = acc;
        }
      });
    }
  }

  // Generate G consecutive SIMD batches with their round chains interleaved.
  // `counter` is the base for batch 0; batch b uses counter + b*SIMD_WIDTH and
  // writes to cache + b*SIMD_WIDTH*RESULTS_PER_BLOCK, exactly as G separate
  // sequential gen_block_batch calls would — so the output stays bit-identical;
  // only the instruction schedule changes. G==1 is the plain single-batch path.
  template <std::uint16_t G>
  static SIMDRNG_ALWAYS_INLINE void gen_block_group(result_type *cache, counter_type counter,
                                                    const key_type &key) noexcept {
    std::array<std::array<simd_type, N>, G> ctr_simd;
    std::array<key_type, G> round_key;
    poet::static_for<0, G>([&](auto B) SIMDRNG_ALWAYS_INLINE_LAMBDA {
      init_counter_batch(ctr_simd[B.value], counter);
      round_key[B.value] = key;
      advance_counter(counter, static_cast<word_type>(SIMD_WIDTH));
    });

    // Round-major over batch-minor: advance every batch by one round before
    // moving to the next round, so the G independent multiply chains overlap.
    poet::static_for<0, R>([&](auto) SIMDRNG_ALWAYS_INLINE_LAMBDA {
      poet::static_for<0, G>(
          [&](auto B) SIMDRNG_ALWAYS_INLINE_LAMBDA { simd_single_round(ctr_simd[B.value], round_key[B.value]); });
    });

    poet::static_for<0, G>([&](auto B) SIMDRNG_ALWAYS_INLINE_LAMBDA {
      store_blocks_to_cache(cache + B.value * SIMD_WIDTH * RESULTS_PER_BLOCK, ctr_simd[B.value]);
    });
  }
};

// Dispatch result: function pointers for the type-erased PhiloxSIMD wrapper.
template <std::uint8_t N, std::uint8_t W> struct PhiloxSIMDInitResult {
  using word_type = std::conditional_t<W == 32, std::uint32_t, std::uint64_t>;
  using counter_type = std::array<word_type, N>;
  using key_type = std::array<word_type, N / 2>;
  using result_type = std::uint64_t;
  static constexpr std::uint16_t CACHE_SIZE = 256;

  using populate_fn = void (*)(void *SIMDRNG_RESTRICT, std::array<result_type, CACHE_SIZE> &SIMDRNG_RESTRICT) noexcept;
  using get_counter_fn = counter_type (*)(const void *, bool, std::uint16_t) noexcept;
  using get_raw_counter_fn = counter_type (*)(const void *) noexcept;
  using get_key_fn = key_type (*)(const void *) noexcept;
  using set_state_fn = void (*)(void *, const counter_type &, const key_type &) noexcept;

  populate_fn populate_cache;
  get_counter_fn get_counter;
  get_raw_counter_fn get_raw_counter;
  get_key_fn get_key;
  set_state_fn set_state;
  std::size_t simd_size;
};

template <std::uint8_t N, std::uint8_t W, std::uint8_t R> struct PhiloxSIMDInitFunctor {
  void *state_storage;
  using word_type = std::conditional_t<W == 32, std::uint32_t, std::uint64_t>;
  using counter_type = std::array<word_type, N>;
  using key_type = std::array<word_type, N / 2>;
  const key_type key;
  const counter_type counter;

  template <class Arch> PhiloxSIMDInitResult<N, W> operator()(Arch /*arch*/) const noexcept;
};

template <std::uint8_t N, std::uint8_t W, std::uint8_t R>
template <class Arch>
PhiloxSIMDInitResult<N, W> PhiloxSIMDInitFunctor<N, W, R>::operator()(Arch /*arch*/) const noexcept {
  using State = PhiloxState<Arch, N, W, R>;
  using InitResult = PhiloxSIMDInitResult<N, W>;
  static_assert(sizeof(State) <= 256, "PhiloxState exceeds StateStorage capacity");
  static_assert(alignof(State) <= 64, "PhiloxState exceeds StateStorage alignment");
  new (state_storage) State(key, counter);
  return {
      +[](void *SIMDRNG_RESTRICT s,
          std::array<typename InitResult::result_type, InitResult::CACHE_SIZE> &SIMDRNG_RESTRICT cache) noexcept {
        static_cast<State *>(s)->populate_cache(cache);
      },
      +[](const void *s, bool prev, std::uint16_t idx) noexcept ->
      typename InitResult::counter_type { return static_cast<const State *>(s)->getCounter(prev, idx); },
      +[](const void *s) noexcept ->
      typename InitResult::counter_type { return static_cast<const State *>(s)->getRawCounter(); },
      +[](const void *s) noexcept -> typename InitResult::key_type { return static_cast<const State *>(s)->getKey(); },
      +[](void *s, const typename InitResult::counter_type &ctr, const typename InitResult::key_type &k) noexcept {
        static_cast<State *>(s)->setState(ctr, k);
      },
      std::size_t{State::SIMD_WIDTH},
  };
}

// Extern template declarations for all NxW combos and architectures
#define SIMDRNG_PHILOX_EXTERN_TEMPLATE(N, W, R, Arch)                                                                  \
  extern template SIMDRNG_LOCAL PhiloxSIMDInitResult<N, W> PhiloxSIMDInitFunctor<N, W, R>::operator()<Arch>(Arch)      \
      const noexcept

#define SIMDRNG_PHILOX_EXTERN_TEMPLATES_FOR_ARCH(Arch)                                                                 \
  SIMDRNG_PHILOX_EXTERN_TEMPLATE(4, 32, 10, Arch);                                                                     \
  SIMDRNG_PHILOX_EXTERN_TEMPLATE(2, 32, 10, Arch);                                                                     \
  SIMDRNG_PHILOX_EXTERN_TEMPLATE(4, 64, 10, Arch);                                                                     \
  SIMDRNG_PHILOX_EXTERN_TEMPLATE(2, 64, 10, Arch)

#if SIMDRNG_ARCH_X86_64
SIMDRNG_PHILOX_EXTERN_TEMPLATES_FOR_ARCH(xsimd::sse2);
SIMDRNG_PHILOX_EXTERN_TEMPLATES_FOR_ARCH(xsimd::avx2);
SIMDRNG_PHILOX_EXTERN_TEMPLATES_FOR_ARCH(xsimd::avx512bw);
#elif SIMDRNG_ARCH_AARCH64
SIMDRNG_PHILOX_EXTERN_TEMPLATES_FOR_ARCH(xsimd::neon64);
#if XSIMD_WITH_SVE
SIMDRNG_PHILOX_EXTERN_TEMPLATES_FOR_ARCH(xsimd::sve);
#endif
#elif SIMDRNG_ARCH_RISCV64
SIMDRNG_PHILOX_EXTERN_TEMPLATES_FOR_ARCH(xsimd::detail::rvv<128>);
#endif

#undef SIMDRNG_PHILOX_EXTERN_TEMPLATES_FOR_ARCH
#undef SIMDRNG_PHILOX_EXTERN_TEMPLATE

} // namespace internal

// PhiloxSIMD: runtime SIMD dispatch via inline storage + function pointers.
template <std::uint8_t N = 4, std::uint8_t W = 32, std::uint8_t R = 10> class PhiloxSIMD {
public:
  using result_type = std::uint64_t;
  using word_type = std::conditional_t<W == 32, std::uint32_t, std::uint64_t>;
  using counter_type = std::array<word_type, N>;
  using key_type = std::array<word_type, N / 2>;
  static constexpr std::uint16_t CACHE_SIZE = 256;

  static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept { return (std::numeric_limits<result_type>::min)(); }
  static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept { return (std::numeric_limits<result_type>::max)(); }

  static constexpr key_type seed_to_key(result_type seed) noexcept { return Philox<N, W, R>::seed_to_key(seed); }

  static constexpr counter_type counter_from_uint64(result_type counter) noexcept {
    return Philox<N, W, R>::counter_from_uint64(counter);
  }

  explicit SIMDRNG_ALWAYS_INLINE PhiloxSIMD(result_type seed, result_type counter = 0) noexcept
      : PhiloxSIMD(seed_to_key(seed), counter_from_uint64(counter)) {}

  explicit SIMDRNG_ALWAYS_INLINE PhiloxSIMD(const key_type &key, const counter_type &counter) noexcept {
    auto result =
        xsimd::dispatch<dispatch_arch_list>(internal::PhiloxSIMDInitFunctor<N, W, R>{m_state.data, key, counter})();
    m_populate_cache = result.populate_cache;
    m_get_counter = result.get_counter;
    m_get_raw_counter = result.get_raw_counter;
    m_get_key = result.get_key;
    m_set_state = result.set_state;
    m_simd_size = result.simd_size;
  }

  SIMDRNG_ALWAYS_INLINE result_type operator()() noexcept {
    if (m_index == 0) SIMDRNG_UNLIKELY {
      m_populate_cache(m_state.data, m_cache);
    }
    return m_cache[m_index++];
  }

  SIMDRNG_ALWAYS_INLINE double uniform() noexcept { return static_cast<double>(operator()() >> 11) * 0x1.0p-53; }

  // Bulk fill, bit-identical to n consecutive operator() calls. Drains the
  // partial cache prefix, then refills the (SIMD-aligned) cache a block at a
  // time and copies straight to `out`, parking the cursor for the tail so the
  // next operator() resumes the exact stream. The cursor is a non-escaping
  // local, so it stays in a register across the dispatched refill.
  void generate(result_type *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    std::size_t produced = 0;
    std::uint8_t idx = m_index;
    if (idx != 0) {
      const std::size_t avail = CACHE_SIZE - idx;
      const std::size_t take = avail < n ? avail : n;
      std::memcpy(out, m_cache.data() + idx, take * sizeof(result_type));
      idx = static_cast<std::uint8_t>(idx + take);
      produced = take;
    }
    while (produced < n) {
      m_populate_cache(m_state.data, m_cache);
      const std::size_t rem = n - produced;
      const std::size_t take = rem < CACHE_SIZE ? rem : CACHE_SIZE;
      std::memcpy(out + produced, m_cache.data(), take * sizeof(result_type));
      produced += take;
      idx = static_cast<std::uint8_t>(take); // CACHE_SIZE -> 0 (uint8 wrap)
    }
    m_index = idx;
  }

  void fill_uniform(double *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    alignas(64) std::array<result_type, CACHE_SIZE> buf;
    std::size_t done = 0;
    while (done < n) {
      const std::size_t take = (n - done) < CACHE_SIZE ? (n - done) : CACHE_SIZE;
      generate(buf.data(), take);
      for (std::size_t i = 0; i < take; ++i)
        out[done + i] = static_cast<double>(buf[i] >> 11) * 0x1.0p-53;
      done += take;
    }
  }

  counter_type getCounter() const noexcept { return m_get_counter(m_state.data, m_index != 0, m_index); }

  key_type getKey() const noexcept { return m_get_key(m_state.data); }

  counter_type getCounterForSerde() const noexcept { return m_get_raw_counter(m_state.data); }

  void setState(const counter_type &ctr, const key_type &key) noexcept {
    m_set_state(m_state.data, ctr, key);
    m_index = 0;
  }

  std::uint8_t cache_index() const noexcept { return m_index; }
  void set_cache_index(std::uint8_t idx) noexcept { m_index = idx; }
  const std::array<result_type, CACHE_SIZE> &cache() const noexcept { return m_cache; }
  std::array<result_type, CACHE_SIZE> &cache() noexcept { return m_cache; }

  SIMDRNG_ALWAYS_INLINE std::size_t getSIMDSize() const noexcept { return m_simd_size; }

private:
  using InitResult = internal::PhiloxSIMDInitResult<N, W>;
  using populate_fn = typename InitResult::populate_fn;
  using get_counter_fn = typename InitResult::get_counter_fn;
  using get_raw_counter_fn = typename InitResult::get_raw_counter_fn;
  using get_key_fn = typename InitResult::get_key_fn;
  using set_state_fn = typename InitResult::set_state_fn;

  struct StateStorage {
    static constexpr std::size_t SIZE = 256;
    static constexpr std::size_t ALIGN = 64;
    alignas(ALIGN) unsigned char data[SIZE];
  };

  alignas(64) std::array<result_type, CACHE_SIZE> m_cache{};
  // Value-initialised so the type-erased storage is never read uninitialised
  // (the per-arch State is written into m_state.data by the dispatch functor in
  // the constructor body).
  alignas(64) StateStorage m_state{};
  populate_fn m_populate_cache = nullptr;
  get_counter_fn m_get_counter = nullptr;
  get_raw_counter_fn m_get_raw_counter = nullptr;
  get_key_fn m_get_key = nullptr;
  set_state_fn m_set_state = nullptr;
  std::size_t m_simd_size = 0;
  std::uint8_t m_index = 0;
};

#ifndef XSIMD_NO_SUPPORTED_ARCHITECTURE
template <std::uint8_t N = 4, std::uint8_t W = 32, std::uint8_t R = 10> class PhiloxNative {
public:
  using result_type = std::uint64_t;
  using word_type = std::conditional_t<W == 32, std::uint32_t, std::uint64_t>;
  using counter_type = std::array<word_type, N>;
  using key_type = std::array<word_type, N / 2>;
  static constexpr std::uint16_t CACHE_SIZE = 256;

  static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept { return (std::numeric_limits<result_type>::min)(); }
  static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept { return (std::numeric_limits<result_type>::max)(); }

  explicit PhiloxNative(result_type seed, result_type counter = 0) noexcept
      : PhiloxNative(Philox<N, W, R>::seed_to_key(seed), Philox<N, W, R>::counter_from_uint64(counter)) {}

  PhiloxNative(const key_type &key, const counter_type &counter) noexcept : m_state(key, counter) {}

  SIMDRNG_ALWAYS_INLINE result_type operator()() noexcept {
    if (m_index == 0) SIMDRNG_UNLIKELY {
      m_state.populate_cache(m_cache);
    }
    return m_cache[m_index++];
  }

  SIMDRNG_ALWAYS_INLINE double uniform() noexcept { return static_cast<double>(operator()() >> 11) * 0x1.0p-53; }

  // Bulk fill, bit-identical to n consecutive operator() calls (see PhiloxSIMD).
  void generate(result_type *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    std::size_t produced = 0;
    std::uint8_t idx = m_index;
    if (idx != 0) {
      const std::size_t avail = CACHE_SIZE - idx;
      const std::size_t take = avail < n ? avail : n;
      std::memcpy(out, m_cache.data() + idx, take * sizeof(result_type));
      idx = static_cast<std::uint8_t>(idx + take);
      produced = take;
    }
    while (produced < n) {
      m_state.populate_cache(m_cache);
      const std::size_t rem = n - produced;
      const std::size_t take = rem < CACHE_SIZE ? rem : CACHE_SIZE;
      std::memcpy(out + produced, m_cache.data(), take * sizeof(result_type));
      produced += take;
      idx = static_cast<std::uint8_t>(take);
    }
    m_index = idx;
  }

  void fill_uniform(double *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    alignas(64) std::array<result_type, CACHE_SIZE> buf;
    std::size_t done = 0;
    while (done < n) {
      const std::size_t take = (n - done) < CACHE_SIZE ? (n - done) : CACHE_SIZE;
      generate(buf.data(), take);
      for (std::size_t i = 0; i < take; ++i)
        out[done + i] = static_cast<double>(buf[i] >> 11) * 0x1.0p-53;
      done += take;
    }
  }

  counter_type getCounter() const noexcept { return m_state.getCounter(m_index != 0, m_index); }

  key_type getKey() const noexcept { return m_state.getKey(); }

  counter_type getCounterForSerde() const noexcept { return m_state.getRawCounter(); }

  void setState(const counter_type &ctr, const key_type &key) noexcept {
    m_state.setState(ctr, key);
    m_index = 0;
  }

  std::uint8_t cache_index() const noexcept { return m_index; }
  void set_cache_index(std::uint8_t idx) noexcept { m_index = idx; }
  const std::array<result_type, CACHE_SIZE> &cache() const noexcept { return m_cache; }
  std::array<result_type, CACHE_SIZE> &cache() noexcept { return m_cache; }

  SIMDRNG_ALWAYS_INLINE std::size_t getSIMDSize() const noexcept { return std::size_t{State::SIMD_WIDTH}; }

private:
  using State = internal::PhiloxState<xsimd::best_arch, N, W, R>;
  alignas(State::simd_type::arch_type::alignment()) std::array<result_type, CACHE_SIZE> m_cache{};
  State m_state;
  std::uint8_t m_index = 0;
};
#endif // XSIMD_NO_SUPPORTED_ARCHITECTURE

// Convenience aliases
using Philox4x32SIMD = PhiloxSIMD<4, 32, 10>;
using Philox2x32SIMD = PhiloxSIMD<2, 32, 10>;
using Philox4x64SIMD = PhiloxSIMD<4, 64, 10>;
using Philox2x64SIMD = PhiloxSIMD<2, 64, 10>;

#ifndef XSIMD_NO_SUPPORTED_ARCHITECTURE
using Philox4x32Native = PhiloxNative<4, 32, 10>;
using Philox2x32Native = PhiloxNative<2, 32, 10>;
using Philox4x64Native = PhiloxNative<4, 64, 10>;
using Philox2x64Native = PhiloxNative<2, 64, 10>;
#endif // XSIMD_NO_SUPPORTED_ARCHITECTURE

} // namespace simdrng
// END_FILE: philox_simd.hpp
/* End inline (quoted): philox_simd.hpp */
/* Begin inline (quoted): xoshiro.hpp */
// BEGIN_FILE: xoshiro.hpp

// Umbrella header: `Xoshiro` is the runtime-dispatched SIMD generator when the
// library is built with SIMDRNG_DISPATCH, otherwise the native (best_arch) one.
/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */
/* Begin inline (quoted): xoshiro_simd.hpp */
// BEGIN_FILE: xoshiro_simd.hpp
/*  Written in 2019 by David Blackman and Sebastiano Vigna (vigna@acm.org)

To the extent possible under law, the author has dedicated all copyright
and related and neighboring rights to this software to the public domain
worldwide.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR
IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

Ported to C++, vectorized, and optimized by Marco Barbone.
Original implementation by David Blackman and Sebastiano
Vigna.
*/


#include <array>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>

/* Begin inline (angle): poet.hpp */
/* Skipped already inlined: poet.hpp */
/* End inline (angle): poet.hpp */

/* Begin inline (quoted): dispatch_arch.hpp */
/* Skipped already inlined: dispatch_arch.hpp */
/* End inline (quoted): dispatch_arch.hpp */
/* Begin inline (quoted): macros.hpp */
/* Skipped already inlined: macros.hpp */
/* End inline (quoted): macros.hpp */
/* Begin inline (quoted): xoshiro_scalar.hpp */
/* Skipped already inlined: xoshiro_scalar.hpp */
/* End inline (quoted): xoshiro_scalar.hpp */

namespace simdrng {

class XoshiroSIMD;

namespace internal {

// Logical lane count of the SIMD generators. Fixed, so the stream does not depend on the ISA.
inline constexpr std::uint8_t XOSHIRO_LANES = 8;

/**
 * SIMD state for the vectorized Xoshiro256++ generator.
 *
 * The generator runs LANES = 8 independent xoshiro256++ streams. Lane i starts
 * at the seed state advanced by i jump() calls (i * 2^128 steps). Each step
 * outputs lanes 0..7 in order. LANES does not depend on the ISA, so one seed
 * gives one stream on every CPU. An ISA with SIMD_WIDTH < LANES runs
 * BATCHES = LANES / SIMD_WIDTH independent batches each step.
 *
 * @tparam Arch The xsimd architecture type.
 */
template <class Arch> struct XoshiroState {
  using result_type = std::uint64_t;
  using simd_type = xsimd::batch<result_type, Arch>;
  static constexpr std::uint8_t RNG_WIDTH = 4;
  static constexpr std::uint8_t LANES = XOSHIRO_LANES;
  static constexpr std::uint8_t SIMD_WIDTH = simd_type::size;
  static_assert(LANES % SIMD_WIDTH == 0, "the SIMD width must divide the fixed lane count");
  static constexpr std::uint8_t BATCHES = LANES / SIMD_WIDTH;
  static constexpr std::uint16_t CACHE_SIZE = std::numeric_limits<std::uint8_t>::max() + 1;
  static_assert(CACHE_SIZE % LANES == 0, "the cache must hold whole steps");

  using batch_state = std::array<simd_type, RNG_WIDTH>;

  // s[b] holds lanes b*SIMD_WIDTH .. (b+1)*SIMD_WIDTH-1.
  alignas(simd_type::arch_type::alignment()) std::array<batch_state, BATCHES> s{};

  /**
   * Seed the SIMD state from a scalar seed, with optional thread and cluster offsets.
   */
  SIMDRNG_ALWAYS_INLINE constexpr void seed(result_type seed_val, result_type thread_id = 0,
                                            result_type cluster_id = 0) noexcept {
    XoshiroScalar rng{seed_val};
    std::array<std::array<result_type, LANES>, RNG_WIDTH> states{};
    for (auto i = 0UL; i < LANES; ++i) {
      for (auto j = 0UL; j < RNG_WIDTH; ++j) {
        states[j][i] = rng.getState()[j];
      }
      rng.jump();
    }
    poet::static_for<0, BATCHES>([&](auto B) {
      poet::static_for<0, RNG_WIDTH>(
          [&](auto I) { s[B][I] = simd_type::load_unaligned(states[I].data() + B * SIMD_WIDTH); });
    });
    for (result_type i = 0; i < thread_id; ++i) {
      mid_jump();
    }
    for (result_type i = 0; i < cluster_id; ++i) {
      long_jump();
    }
  }

  // One xoshiro256++ step of one batch.
  static SIMDRNG_ALWAYS_INLINE constexpr simd_type step(batch_state &st) noexcept {
    const auto result = xsimd::rotl<23>(st[0] + st[3]) + st[0];
    const auto t = xsimd::bitwise_lshift<17>(st[1]);

    st[2] ^= st[0];
    st[3] ^= st[1];

    st[1] ^= st[2];
    st[0] ^= st[3];

    st[2] ^= t;

    st[3] = xsimd::rotl<45>(st[3]);

    return result;
  }

  // One step of all lanes: LANES outputs to dst, in lane order.
  template <bool Aligned> SIMDRNG_ALWAYS_INLINE void next_to(result_type *SIMDRNG_RESTRICT dst) noexcept {
    poet::static_for<0, BATCHES>([&](auto B) {
      const auto r = step(s[B]);
      if constexpr (Aligned)
        r.store_aligned(dst + B * SIMD_WIDTH);
      else
        r.store_unaligned(dst + B * SIMD_WIDTH);
    });
  }

  SIMDRNG_ALWAYS_INLINE constexpr void
  populate_cache(std::array<result_type, CACHE_SIZE> &SIMDRNG_RESTRICT cache) noexcept {
    poet::static_for<0, CACHE_SIZE / LANES>([&](auto I) { next_to<true>(cache.data() + I * LANES); });
  }

  // Generate `blocks` full CACHE_SIZE-value blocks straight to `out` (wide
  // unaligned stores, no cache bounce). Advances the state by blocks*CACHE_SIZE
  // outputs, exactly as that many populate_cache() calls would.
  SIMDRNG_ALWAYS_INLINE void generate_blocks(result_type *SIMDRNG_RESTRICT out, std::size_t blocks) noexcept {
    for (std::size_t b = 0; b < blocks; ++b) {
      result_type *SIMDRNG_RESTRICT dst = out + b * CACHE_SIZE;
      poet::static_for<0, CACHE_SIZE / LANES>([&](auto I) { next_to<false>(dst + I * LANES); });
    }
  }

  /**
   * Apply a jump polynomial to every lane: state <- poly(T) · state. All lanes
   * share the same polynomial (same jump count). Shared by every jump variant.
   */
  SIMDRNG_ALWAYS_INLINE constexpr void jump_poly(const result_type *SIMDRNG_RESTRICT poly) noexcept {
    static_assert(detail::jump_poly_t::size() == RNG_WIDTH, "jump polynomial word count must match the state width");
    std::array<batch_state, BATCHES> acc;
    for (auto &b : acc)
      b.fill(simd_type(0));
    for (std::uint8_t w = 0; w < RNG_WIDTH; ++w)
      for (auto bit = 0; bit < 64; bit++) {
        const bool set = (poly[w] & result_type{1} << bit) != 0U;
        poet::static_for<0, BATCHES>([&](auto B) {
          if (set) {
            poet::static_for<0, RNG_WIDTH>([&](auto I) { acc[B][I] ^= s[B][I]; });
          }
          step(s[B]);
        });
      }
    s = acc;
  }

  /**
   * Jump function. Advances every lane by 2^128 steps.
   */
  SIMDRNG_ALWAYS_INLINE constexpr void jump() noexcept {
    constexpr result_type JUMP[] = {0x180ec6d33cfd0aba, 0xd5a61266f0c9392c, 0xa9582618e03fc9aa, 0x39abdc4529b1661c};
    jump_poly(JUMP);
  }

  /**
   * Mid-jump function. Advances every lane by 2^160 steps.
   */
  SIMDRNG_ALWAYS_INLINE constexpr void mid_jump() noexcept {
    constexpr result_type MID_JUMP[] = {0xc04b4f9c5d26c200, 0x69e6e6e431a2d40b, 0x4823b45b89dc689c, 0xf567382197055bf0};
    jump_poly(MID_JUMP);
  }

  /**
   * Long-jump function. Advances every lane by 2^192 steps.
   */
  SIMDRNG_ALWAYS_INLINE constexpr void long_jump() noexcept {
    constexpr result_type LONG_JUMP[] = {0x76e15d3efefdcbbf, 0xc5004e441c522fb3, 0x77710069854ee241,
                                         0x39109bb02acbe635};
    jump_poly(LONG_JUMP);
  }

  /**
   * Arbitrary jump-ahead: advances every lane by exactly n steps via x^n mod P(x).
   * Overload of jump(); no-argument jump() remains the fixed 2^128 stride.
   */
  SIMDRNG_ALWAYS_INLINE constexpr void jump(std::uint64_t n) noexcept { jump_poly(detail::jump_poly_n(n).data()); }

  /**
   * Power-of-two jump-ahead: advances every lane by 2^p.exponent steps via x^(2^e) mod P(x).
   */
  SIMDRNG_ALWAYS_INLINE constexpr void jump(pow2 p) noexcept { jump_poly(detail::jump_poly_pow2(p.exponent).data()); }

  SIMDRNG_ALWAYS_INLINE constexpr std::array<result_type, RNG_WIDTH> getState(const std::size_t index) const noexcept {
    std::array<result_type, RNG_WIDTH> state{};
    poet::static_for<0, RNG_WIDTH>([&](auto I) { state[I] = s[index / SIMD_WIDTH][I].get(index % SIMD_WIDTH); });
    return state;
  }

  // Flat layout out[reg * LANES + lane]: the same on every ISA.
  void get_flat_state(result_type *out) const noexcept {
    for (std::uint8_t reg = 0; reg < RNG_WIDTH; ++reg)
      for (std::uint8_t lane = 0; lane < LANES; ++lane)
        out[reg * LANES + lane] = s[lane / SIMD_WIDTH][reg].get(lane % SIMD_WIDTH);
  }

  void set_flat_state(const result_type *in) noexcept {
    for (std::uint8_t reg = 0; reg < RNG_WIDTH; ++reg)
      for (std::uint8_t b = 0; b < BATCHES; ++b)
        s[b][reg] = simd_type::load_unaligned(in + reg * LANES + b * SIMD_WIDTH);
  }
};

/**
 * Result from the runtime dispatch initialization.
 */
struct XoshiroSIMDInitResult {
  using populate_fn = void (*)(void *SIMDRNG_RESTRICT, std::array<std::uint64_t, 256> &SIMDRNG_RESTRICT) noexcept;
  using generate_fn = void (*)(void *SIMDRNG_RESTRICT, std::uint64_t *SIMDRNG_RESTRICT, std::size_t) noexcept;
  using jump_fn = void (*)(void *) noexcept;
  using jump_n_fn = void (*)(void *, const std::uint64_t *) noexcept;
  using get_state_fn = void (*)(const void *, std::uint64_t *) noexcept;
  using set_state_fn = void (*)(void *, const std::uint64_t *) noexcept;
  using simd_width_fn = std::uint8_t (*)() noexcept;
  populate_fn populate_cache;
  generate_fn generate_blocks;
  jump_fn jump;
  jump_fn mid_jump;
  jump_fn long_jump;
  jump_n_fn jump_n;
  get_state_fn get_state;
  set_state_fn set_state;
  simd_width_fn simd_width;
};

/**
 * Functor used by xsimd::dispatch to initialize a XoshiroSIMD instance.
 * Placement-news the correct XoshiroState<Arch> into the byte storage and returns function pointers.
 */
struct XoshiroSIMDInitFunctor {
  void *state_storage;
  std::uint64_t seed, thread_id, cluster_id;

  template <class Arch> XoshiroSIMDInitResult operator()(Arch /*arch*/) const noexcept;
};

template <class Arch> XoshiroSIMDInitResult XoshiroSIMDInitFunctor::operator()(Arch /*arch*/) const noexcept {
  using State = XoshiroState<Arch>;
  static_assert(sizeof(State) <= 256, "XoshiroState exceeds StateStorage capacity");
  static_assert(alignof(State) <= 64, "XoshiroState exceeds StateStorage alignment");
  auto *state = new (state_storage) State();
  state->seed(seed, thread_id, cluster_id);
  return {
      +[](void *SIMDRNG_RESTRICT s, std::array<std::uint64_t, 256> &SIMDRNG_RESTRICT cache) noexcept {
        static_cast<State *>(s)->populate_cache(cache);
      },
      +[](void *SIMDRNG_RESTRICT s, std::uint64_t *SIMDRNG_RESTRICT out, std::size_t blocks) noexcept {
        static_cast<State *>(s)->generate_blocks(out, blocks);
      },
      +[](void *s) noexcept { static_cast<State *>(s)->jump(); },
      +[](void *s) noexcept { static_cast<State *>(s)->mid_jump(); },
      +[](void *s) noexcept { static_cast<State *>(s)->long_jump(); },
      +[](void *s, const std::uint64_t *poly) noexcept { static_cast<State *>(s)->jump_poly(poly); },
      +[](const void *s, std::uint64_t *out) noexcept { static_cast<const State *>(s)->get_flat_state(out); },
      +[](void *s, const std::uint64_t *in) noexcept { static_cast<State *>(s)->set_flat_state(in); },
      +[]() noexcept -> std::uint8_t { return State::SIMD_WIDTH; },
  };
}

#if SIMDRNG_ARCH_X86_64
extern template SIMDRNG_LOCAL
    XoshiroSIMDInitResult XoshiroSIMDInitFunctor::operator()<xsimd::sse2>(xsimd::sse2) const noexcept;
extern template SIMDRNG_LOCAL XoshiroSIMDInitResult
XoshiroSIMDInitFunctor::operator()<xsimd::avx2>(xsimd::avx2) const noexcept;
extern template SIMDRNG_LOCAL XoshiroSIMDInitResult
XoshiroSIMDInitFunctor::operator()<xsimd::avx512bw>(xsimd::avx512bw) const noexcept;
#elif SIMDRNG_ARCH_AARCH64
extern template SIMDRNG_LOCAL
    XoshiroSIMDInitResult XoshiroSIMDInitFunctor::operator()<xsimd::neon64>(xsimd::neon64) const noexcept;
#if XSIMD_WITH_SVE
extern template SIMDRNG_LOCAL
    XoshiroSIMDInitResult XoshiroSIMDInitFunctor::operator()<xsimd::sve>(xsimd::sve) const noexcept;
#endif
#elif SIMDRNG_ARCH_RISCV64
extern template SIMDRNG_LOCAL XoshiroSIMDInitResult
XoshiroSIMDInitFunctor::operator()<xsimd::detail::rvv<128>>(xsimd::detail::rvv<128>) const noexcept;
#endif

} // namespace internal

#ifndef XSIMD_NO_SUPPORTED_ARCHITECTURE
/**
 * XoshiroNative: uses the best architecture available at compile time.
 * Zero indirection — direct calls to XoshiroState methods.
 */
class XoshiroNative {
  using State = internal::XoshiroState<xsimd::best_arch>;
  static constexpr auto CACHE_SIZE = State::CACHE_SIZE;

public:
  using result_type = std::uint64_t;
  static constexpr SIMDRNG_ALWAYS_INLINE auto(min)() noexcept { return (std::numeric_limits<result_type>::min)(); }
  static constexpr SIMDRNG_ALWAYS_INLINE auto(max)() noexcept { return (std::numeric_limits<result_type>::max)(); }
  static constexpr SIMDRNG_ALWAYS_INLINE auto stateSize() noexcept { return State::RNG_WIDTH; }
  // Logical lane count; get_flat_state() writes stateSize() * LANES words.
  static constexpr std::uint8_t LANES = State::LANES;

  SIMDRNG_ALWAYS_INLINE explicit XoshiroNative(const result_type seed) noexcept { m_state.seed(seed); }
  SIMDRNG_ALWAYS_INLINE explicit XoshiroNative(const result_type seed, const result_type thread_id) noexcept {
    m_state.seed(seed, thread_id);
  }
  SIMDRNG_ALWAYS_INLINE explicit XoshiroNative(const result_type seed, const result_type thread_id,
                                               const result_type cluster_id) noexcept {
    m_state.seed(seed, thread_id, cluster_id);
  }

  SIMDRNG_ALWAYS_INLINE result_type operator()() noexcept {
    if (m_index == 0) SIMDRNG_UNLIKELY {
      m_state.populate_cache(m_cache);
    }
    return m_cache[m_index++];
  }

  SIMDRNG_ALWAYS_INLINE double uniform() noexcept { return static_cast<double>(operator()() >> 11) * 0x1.0p-53; }

  // Bulk fill, bit-identical to n consecutive operator() calls (see XoshiroSIMD).
  void generate(result_type *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    std::size_t produced = 0;
    std::uint8_t idx = m_index;
    if (idx != 0) {
      const std::size_t avail = CACHE_SIZE - idx;
      const std::size_t take = avail < n ? avail : n;
      std::memcpy(out, m_cache.data() + idx, take * sizeof(result_type));
      idx = static_cast<std::uint8_t>(idx + take);
      produced = take;
    }
    const std::size_t mid_blocks = (n - produced) / CACHE_SIZE;
    if (mid_blocks != 0) {
      m_state.generate_blocks(out + produced, mid_blocks);
      produced += mid_blocks * CACHE_SIZE;
    }
    if (produced < n) {
      m_state.populate_cache(m_cache);
      const std::size_t rem = n - produced;
      std::memcpy(out + produced, m_cache.data(), rem * sizeof(result_type));
      idx = static_cast<std::uint8_t>(rem);
    }
    m_index = idx;
  }

  void fill_uniform(double *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    alignas(64) std::array<result_type, CACHE_SIZE> buf;
    std::size_t done = 0;
    while (done < n) {
      const std::size_t take = (n - done) < CACHE_SIZE ? (n - done) : CACHE_SIZE;
      generate(buf.data(), take);
      for (std::size_t i = 0; i < take; ++i)
        out[done + i] = static_cast<double>(buf[i] >> 11) * 0x1.0p-53;
      done += take;
    }
  }

  SIMDRNG_ALWAYS_INLINE auto getState(const std::size_t index) const noexcept { return m_state.getState(index); }

  SIMDRNG_ALWAYS_INLINE void jump() noexcept { m_state.jump(); }
  SIMDRNG_ALWAYS_INLINE void mid_jump() noexcept { m_state.mid_jump(); }
  SIMDRNG_ALWAYS_INLINE void long_jump() noexcept { m_state.long_jump(); }
  SIMDRNG_ALWAYS_INLINE void jump(result_type n) noexcept { m_state.jump(n); }
  SIMDRNG_ALWAYS_INLINE void jump(pow2 p) noexcept { m_state.jump(p); }

  void get_flat_state(result_type *out) const noexcept { m_state.get_flat_state(out); }
  void set_flat_state(const result_type *in) noexcept { m_state.set_flat_state(in); }
  static constexpr std::uint8_t simd_width() noexcept { return State::SIMD_WIDTH; }

  std::uint8_t cache_index() const noexcept { return m_index; }
  void set_cache_index(std::uint8_t idx) noexcept { m_index = idx; }
  const std::array<result_type, CACHE_SIZE> &cache() const noexcept { return m_cache; }
  std::array<result_type, CACHE_SIZE> &cache() noexcept { return m_cache; }

private:
  alignas(State::simd_type::arch_type::alignment()) std::array<result_type, CACHE_SIZE> m_cache{};
  State m_state{};
  std::uint8_t m_index{0};
};
#endif // XSIMD_NO_SUPPORTED_ARCHITECTURE

/**
 * XoshiroSIMD: runtime SIMD dispatch via inline union + function pointers.
 * No heap allocation, no virtual dispatch.
 */
class XoshiroSIMD {
public:
  using result_type = std::uint64_t;
  static constexpr SIMDRNG_ALWAYS_INLINE result_type(min)() noexcept {
    return (std::numeric_limits<result_type>::min)();
  }
  static constexpr SIMDRNG_ALWAYS_INLINE result_type(max)() noexcept {
    return (std::numeric_limits<result_type>::max)();
  }

  // Logical lane count; get_flat_state() writes 4 * LANES words.
  static constexpr std::uint8_t LANES = internal::XOSHIRO_LANES;

  SIMDRNG_LOCAL explicit XoshiroSIMD(result_type seed, result_type thread_id = 0, result_type cluster_id = 0) noexcept;

  SIMDRNG_ALWAYS_INLINE result_type operator()() noexcept {
    if (m_index == 0) SIMDRNG_UNLIKELY {
      m_populate_cache(m_state.data, m_cache);
    }
    return m_cache[m_index++];
  }

  SIMDRNG_ALWAYS_INLINE double uniform() noexcept { return static_cast<double>(operator()() >> 11) * 0x1.0p-53; }

  // Bulk fill: bit-identical to n consecutive operator() calls. Drains the
  // partial cache prefix, generates the aligned middle with wide stores
  // straight to `out` via a single dispatched call, then refills the cache for
  // the < CACHE_SIZE tail and parks the cursor so the next operator() resumes
  // the exact stream.
  void generate(result_type *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    std::size_t produced = 0;
    std::uint8_t idx = m_index;
    if (idx != 0) {
      const std::size_t avail = CACHE_SIZE - idx;
      const std::size_t take = avail < n ? avail : n;
      std::memcpy(out, m_cache.data() + idx, take * sizeof(result_type));
      idx = static_cast<std::uint8_t>(idx + take);
      produced = take;
    }
    const std::size_t mid_blocks = (n - produced) / CACHE_SIZE;
    if (mid_blocks != 0) {
      m_generate(m_state.data, out + produced, mid_blocks);
      produced += mid_blocks * CACHE_SIZE;
    }
    if (produced < n) {
      m_populate_cache(m_state.data, m_cache);
      const std::size_t rem = n - produced;
      std::memcpy(out + produced, m_cache.data(), rem * sizeof(result_type));
      idx = static_cast<std::uint8_t>(rem);
    }
    m_index = idx;
  }

  void fill_uniform(double *SIMDRNG_RESTRICT out, std::size_t n) noexcept {
    alignas(64) std::array<result_type, CACHE_SIZE> buf;
    std::size_t done = 0;
    while (done < n) {
      const std::size_t take = (n - done) < CACHE_SIZE ? (n - done) : CACHE_SIZE;
      generate(buf.data(), take);
      for (std::size_t i = 0; i < take; ++i)
        out[done + i] = static_cast<double>(buf[i] >> 11) * 0x1.0p-53;
      done += take;
    }
  }

  SIMDRNG_ALWAYS_INLINE void jump() noexcept { m_jump(m_state.data); }
  SIMDRNG_ALWAYS_INLINE void mid_jump() noexcept { m_mid_jump(m_state.data); }
  SIMDRNG_ALWAYS_INLINE void long_jump() noexcept { m_long_jump(m_state.data); }

  // Arbitrary jump-ahead. The jump polynomial x^n mod P(x) is arch-independent
  // (pure scalar math), so it is computed once here and applied to every lane.
  SIMDRNG_ALWAYS_INLINE void jump(result_type n) noexcept { m_jump_n(m_state.data, detail::jump_poly_n(n).data()); }

  // Power-of-two jump-ahead: 2^p.exponent steps. Same arch-independent poly path.
  SIMDRNG_ALWAYS_INLINE void jump(pow2 p) noexcept {
    m_jump_n(m_state.data, detail::jump_poly_pow2(p.exponent).data());
  }

  void get_flat_state(result_type *out) const noexcept { m_get_state(m_state.data, out); }
  void set_flat_state(const result_type *in) noexcept { m_set_state(m_state.data, in); }
  std::uint8_t simd_width() const noexcept { return m_simd_width(); }

  std::uint8_t cache_index() const noexcept { return m_index; }
  void set_cache_index(std::uint8_t idx) noexcept { m_index = idx; }
  const std::array<result_type, std::numeric_limits<std::uint8_t>::max() + 1> &cache() const noexcept {
    return m_cache;
  }
  std::array<result_type, std::numeric_limits<std::uint8_t>::max() + 1> &cache() noexcept { return m_cache; }

protected:
  static constexpr std::uint16_t CACHE_SIZE = std::numeric_limits<std::uint8_t>::max() + 1;
  using populate_fn = void (*)(void *SIMDRNG_RESTRICT, std::array<result_type, CACHE_SIZE> &SIMDRNG_RESTRICT) noexcept;
  using generate_fn = void (*)(void *SIMDRNG_RESTRICT, result_type *SIMDRNG_RESTRICT, std::size_t) noexcept;
  using jump_fn = void (*)(void *) noexcept;
  using jump_n_fn = void (*)(void *, const result_type *) noexcept;
  using get_state_fn = void (*)(const void *, result_type *) noexcept;
  using set_state_fn = void (*)(void *, const result_type *) noexcept;
  using simd_width_fn = std::uint8_t (*)() noexcept;

  // Raw byte storage for the arch-specific XoshiroState.
  // Typed union is not viable: xsimd batch types have different sizeof
  // across TUs compiled with different -march flags (ODR divergence).
  // 4 state words x 8 lanes x 8 bytes = 256 bytes on every arch, align 64.
  struct StateStorage {
    static constexpr std::size_t SIZE = 256;
    static constexpr std::size_t ALIGN = 64;
    alignas(ALIGN) unsigned char data[SIZE];
  };

  alignas(64) std::array<result_type, CACHE_SIZE> m_cache{};
  alignas(64) StateStorage m_state{};
  populate_fn m_populate_cache = nullptr;
  generate_fn m_generate = nullptr;
  jump_fn m_jump = nullptr;
  jump_fn m_mid_jump = nullptr;
  jump_fn m_long_jump = nullptr;
  jump_n_fn m_jump_n = nullptr;
  get_state_fn m_get_state = nullptr;
  set_state_fn m_set_state = nullptr;
  simd_width_fn m_simd_width = nullptr;
  std::uint8_t m_index{0};
};

} // namespace simdrng
// END_FILE: xoshiro_simd.hpp
/* End inline (quoted): xoshiro_simd.hpp */

namespace simdrng {
#if SIMDRNG_DISPATCH
using Xoshiro = XoshiroSIMD;
#else
using Xoshiro = XoshiroNative;
#endif
} // namespace simdrng
// END_FILE: xoshiro.hpp
/* End inline (quoted): xoshiro.hpp */
// END_FILE: simdrng.hpp

#endif // SIMDRNG_SINGLE_HEADER_HPP
