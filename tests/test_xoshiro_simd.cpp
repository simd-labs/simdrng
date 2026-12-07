#include <random>
#include <vector>

#include <catch2/catch_all.hpp>
#include <simdrng/xoshiro_simd.hpp>

static constexpr auto tests = 1 << 12; // 4096

TEST_CASE("SIMD DISPATCH JUMP", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroSIMD simd(seed);
  simdrng::XoshiroSIMD simd2(seed);
  // Both should produce the same output
  for (int i = 0; i < 1024; ++i) {
    REQUIRE(simd() == simd2());
  }
  // After jump, they should diverge
  simd.jump();
  REQUIRE(simd() != simd2());
}

TEST_CASE("SIMD DISPATCH MID JUMP", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroSIMD simd(seed);
  simdrng::XoshiroSIMD simd2(seed);
  simd.mid_jump();
  REQUIRE(simd() != simd2());
}

// The dispatched stream is 8 interleaved xoshiro256++ lanes, lane i = seed
// state jumped i times, on every ISA tier. Run under sde64 (-hsw, -nhm, -spr)
// to exercise each tier.
TEST_CASE("SIMD DISPATCH STREAM IS 8 INTERLEAVED LANES", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  simdrng::XoshiroSIMD rng(seed);
  INFO("SEED: " << seed << " SIMD width: " << int(rng.simd_width()));
  static_assert(simdrng::XoshiroSIMD::LANES == 8);
  std::vector<simdrng::XoshiroScalar> reference(8, simdrng::XoshiroScalar(seed));
  for (auto i = 1U; i < 8; ++i)
    for (auto j = 0U; j < i; ++j)
      reference[i].jump();
  for (auto i = 0; i < tests; i += 8)
    for (auto lane = 0U; lane < 8; ++lane) {
      INFO("i: " << i << " lane: " << lane);
      REQUIRE(rng() == reference[lane]());
    }
  // Bulk path: 3 full blocks straight to out, then a 5-value tail via the cache.
  std::vector<std::uint64_t> bulk(3 * 256 + 5);
  rng.generate(bulk.data(), bulk.size());
  for (std::size_t i = 0; i < bulk.size(); ++i) {
    INFO("bulk i: " << i);
    REQUIRE(bulk[i] == reference[i % 8]());
  }
  // Flat state layout out[reg * 8 + lane] is the lane state after the last
  // refill: (tests + 3 * 256 + 256) / 8 steps per lane.
  REQUIRE(rng.cache_index() == 5);
  std::vector<std::uint64_t> flat(4 * 8);
  rng.get_flat_state(flat.data());
  const auto steps_after_refill = (tests + 4 * 256) / 8;
  for (auto lane = 0U; lane < 8; ++lane) {
    auto ref = reference[lane];
    const auto done = (tests + 3 * 256) / 8 + (lane < 5 ? 1 : 0);
    for (auto k = done; k < steps_after_refill; ++k)
      ref();
    for (auto reg = 0U; reg < 4; ++reg) {
      INFO("lane: " << lane << " reg: " << reg);
      REQUIRE(flat[reg * 8 + lane] == ref.getState()[reg]);
    }
  }
}

#ifndef XSIMD_NO_SUPPORTED_ARCHITECTURE
constexpr auto LANES = simdrng::XoshiroNative::LANES;

TEST_CASE("SEED", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroScalar reference(seed);
  simdrng::XoshiroNative rng(seed);
  REQUIRE(rng.getState(0) == reference.getState());
  for (auto i = 1UL; i < LANES; ++i) {
    reference.jump();
    REQUIRE(rng.getState(i) == reference.getState());
  }
}

TEST_CASE("JUMP", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroScalar reference(seed);
  simdrng::XoshiroNative rng(seed);
  for (auto i = 0UL; i < LANES; ++i) {
    REQUIRE(rng.getState(i) == reference.getState());
    reference.jump();
  }
  for (auto i = 0UL; i < LANES; ++i) {
    rng.jump();
  }
  for (auto i = 0U; i < LANES; ++i) {
    INFO("i: " << i);
    REQUIRE(rng.getState(i) == reference.getState());
    reference.jump();
  }
}

TEST_CASE("LONG JUMP", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroScalar reference(seed);
  simdrng::XoshiroNative rng(seed);
  rng.long_jump();
  reference.long_jump();
  for (auto i = 0UL; i < LANES; ++i) {
    INFO("i: " << i);
    REQUIRE(rng.getState(i) == reference.getState());
    reference.jump();
  }
}

TEST_CASE("GENERATE UINT64", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroNative rng(seed);
  std::vector<simdrng::XoshiroScalar> reference;
  reference.reserve(LANES);
  for (auto i = 0UL; i < LANES; ++i) {
    reference.emplace_back(seed);
  }
  for (auto i = 1U; i < LANES; ++i) {
    for (auto j = 0UL; j < i; ++j) {
      reference[i].jump();
    }
  }
  for (auto i = 0UL; i < LANES; ++i) {
    REQUIRE(rng.getState(i) == reference[i].getState());
  }
  for (auto i = 0; i < tests; i += LANES) {
    for (auto j = 0UL; j < LANES; ++j) {
      INFO("i: " << i << " j: " << j);
      REQUIRE(rng() == reference[j]());
    }
  }
}

TEST_CASE("MID JUMP", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroScalar reference(seed);
  simdrng::XoshiroNative rng(seed);
  rng.mid_jump();
  reference.mid_jump();
  for (auto i = 0UL; i < LANES; ++i) {
    INFO("i: " << i);
    REQUIRE(rng.getState(i) == reference.getState());
    reference.jump();
  }
}

TEST_CASE("JUMP_N PER LANE", "[xoshiro256++][jump_n]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  // Lane i is seeded as the scalar generator after i jumps; jump(k) then
  // advances every lane by k. So lane i must match scalar(seed) + i jumps + jump(k).
  for (const std::uint64_t k :
       {std::uint64_t{0}, std::uint64_t{1}, std::uint64_t{5}, std::uint64_t{1000}, std::uint64_t{1} << 20}) {
    INFO("k: " << k);
    simdrng::XoshiroNative rng(seed);
    std::vector<simdrng::XoshiroScalar> reference;
    reference.reserve(LANES);
    for (auto i = 0UL; i < LANES; ++i) {
      reference.emplace_back(seed);
      for (auto j = 0UL; j < i; ++j)
        reference[i].jump();
    }
    rng.jump(k);
    for (auto &ref : reference)
      ref.jump(k);
    for (auto i = 0U; i < LANES; ++i) {
      INFO("i: " << i);
      REQUIRE(rng.getState(i) == reference[i].getState());
    }
  }
}

TEST_CASE("SIMD DISPATCH JUMP_N", "[xoshiro256++][jump_n]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  const std::uint64_t k = (std::uint64_t{1} << 30) + 12345;
  simdrng::XoshiroSIMD dispatched(seed);
  simdrng::XoshiroNative native(seed);
  dispatched.jump(k);
  native.jump(k);
  for (auto i = 0U; i < LANES; ++i) {
    INFO("i: " << i);
    REQUIRE(dispatched() == native());
  }
}

TEST_CASE("JUMP_N POW2 PER LANE", "[xoshiro256++][jump_n]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  // jump(pow2{128}) per lane must match the fixed jump() on the scalar reference.
  simdrng::XoshiroNative rng(seed);
  std::vector<simdrng::XoshiroScalar> reference;
  reference.reserve(LANES);
  for (auto i = 0UL; i < LANES; ++i) {
    reference.emplace_back(seed);
    for (auto j = 0UL; j < i; ++j)
      reference[i].jump();
  }
  rng.jump(simdrng::pow2{128});
  for (auto &ref : reference)
    ref.jump(); // jump() == 2^128 == pow2{128}
  for (auto i = 0U; i < LANES; ++i) {
    INFO("i: " << i);
    REQUIRE(rng.getState(i) == reference[i].getState());
  }
}

TEST_CASE("SIMD DISPATCH JUMP_N POW2", "[xoshiro256++][jump_n]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroSIMD dispatched(seed);
  simdrng::XoshiroNative native(seed);
  dispatched.jump(simdrng::pow2{200});
  native.jump(simdrng::pow2{200});
  for (auto i = 0U; i < LANES; ++i) {
    INFO("i: " << i);
    REQUIRE(dispatched() == native());
  }
}

TEST_CASE("GENERATE DOUBLE", "[xoshiro256++]") {
  const auto seed = std::random_device()();
  INFO("SEED: " << seed);
  simdrng::XoshiroNative rng(seed);
  std::vector<simdrng::XoshiroScalar> reference;
  reference.reserve(LANES);
  for (auto i = 0UL; i < LANES; ++i) {
    reference.emplace_back(seed);
  }
  for (auto i = 1U; i < LANES; ++i) {
    for (auto j = 0UL; j < i; ++j) {
      reference[i].jump();
    }
  }
  for (auto i = 0UL; i < LANES; ++i) {
    REQUIRE(rng.getState(i) == reference[i].getState());
  }
  for (auto i = 0; i < tests; i += LANES) {
    for (auto j = 0UL; j < LANES; ++j) {
      INFO("i: " << i << " j: " << j);
      REQUIRE(rng.uniform() == reference[j].uniform());
    }
  }
}
#endif // XSIMD_NO_SUPPORTED_ARCHITECTURE
