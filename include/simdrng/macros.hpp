#pragma once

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
