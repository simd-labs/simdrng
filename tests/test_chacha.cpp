#include <cstring>
#include <random>

#include <catch2/catch_all.hpp>
#include <monocypher.h>

#include <simdrng/chacha.hpp>

static constexpr auto tests = 1 << 15;

TEST_CASE("ChaChaScalar", "[chacha]") {
  using ChaCha20 = simdrng::ChaCha<20>;

  auto seed = std::random_device{}();
  INFO("SEED: " << seed);
  std::mt19937 rng32(seed);
  std::mt19937_64 rng64(seed);
  ChaCha20::input_word counter = rng64(), nonce = rng64();
  std::array<ChaCha20::matrix_word, 8> key;
  for (int i = 0; i < 8; i++) {
    key[i] = rng32();
  }

  ChaCha20 rngChaCha(key, counter, nonce);
  for (int i = 0; i < tests; ++i) {
    // In a correct implementation, the internal state should neccsarily be
    // a validly arranged input for the algorithm and thus the reference impl.
    const auto input = rngChaCha.getState();
    uint8_t referenceOutput[64];

    // Assemble key (8 words -> 32 bytes) and nonce (2 words -> 8 bytes)
    uint8_t keyBytes[32];
    for (int k = 0; k < 8; ++k) {
      uint32_t w = input[4 + k];
      keyBytes[4 * k + 0] = static_cast<uint8_t>(w & 0xFF);
      keyBytes[4 * k + 1] = static_cast<uint8_t>((w >> 8) & 0xFF);
      keyBytes[4 * k + 2] = static_cast<uint8_t>((w >> 16) & 0xFF);
      keyBytes[4 * k + 3] = static_cast<uint8_t>((w >> 24) & 0xFF);
    }
    uint8_t nonceBytes[8];
    uint32_t n0 = input[14];
    uint32_t n1 = input[15];
    nonceBytes[0] = static_cast<uint8_t>(n0 & 0xFF);
    nonceBytes[1] = static_cast<uint8_t>((n0 >> 8) & 0xFF);
    nonceBytes[2] = static_cast<uint8_t>((n0 >> 16) & 0xFF);
    nonceBytes[3] = static_cast<uint8_t>((n0 >> 24) & 0xFF);
    nonceBytes[4] = static_cast<uint8_t>(n1 & 0xFF);
    nonceBytes[5] = static_cast<uint8_t>((n1 >> 8) & 0xFF);
    nonceBytes[6] = static_cast<uint8_t>((n1 >> 16) & 0xFF);
    nonceBytes[7] = static_cast<uint8_t>((n1 >> 24) & 0xFF);
    uint64_t ctr = (static_cast<uint64_t>(input[13]) << 32) | static_cast<uint64_t>(input[12]);
    uint8_t zeros[64] = {0};
    // Use Monocypher's ChaCha20 DJB variant to produce the keystream block.
    crypto_chacha20_djb(referenceOutput, zeros, 64, keyBytes, nonceBytes, ctr);

    const auto chachaOutput = rngChaCha.block();
    REQUIRE(std::memcmp(referenceOutput, chachaOutput.data(), 64) == 0);
  }
}

namespace {

using ChaCha20 = simdrng::ChaCha<20>;

constexpr simdrng::array<ChaCha20::matrix_word, 8> kStreamKey = {0x01020304, 0x05060708, 0x09101112, 0x13141516,
                                                                 0x17181920, 0x21222324, 0x25262728, 0x29303132};

} // namespace

// stream() must be usable in constant expressions.
static_assert(ChaCha20::stream(kStreamKey, 3)() != ChaCha20::stream(kStreamKey, 4)());

TEST_CASE("ChaCha stream nonce word holds the stream index", "[chacha][stream]") {
  for (const std::uint64_t i :
       {std::uint64_t{0}, std::uint64_t{1}, std::uint64_t{2}, std::uint64_t{3}, std::uint64_t{4}, std::uint64_t{5},
        std::uint64_t{6}, std::uint64_t{7}, std::uint64_t{8}, std::uint64_t{1} << 40}) {
    INFO("i: " << i);
    const auto st = ChaCha20::stream(kStreamKey, i).getState();
    REQUIRE(st[12] == 0);
    REQUIRE(st[13] == 0);
    REQUIRE(st[14] == static_cast<std::uint32_t>(i));
    REQUIRE(st[15] == static_cast<std::uint32_t>(i >> 32));
  }
}

TEST_CASE("ChaCha stream draws only advance the counter", "[chacha][stream]") {
  for (const std::uint64_t i : {std::uint64_t{0}, std::uint64_t{3}, std::uint64_t{1} << 40}) {
    INFO("i: " << i);
    auto s = ChaCha20::stream(kStreamKey, i);
    for (int k = 0; k < 16; ++k) {
      s();
    }
    // 16 outputs = 2 blocks: counter word 2, nonce words unchanged.
    const auto st = s.getState();
    REQUIRE(st[12] == 2);
    REQUIRE(st[13] == 0);
    REQUIRE(st[14] == static_cast<std::uint32_t>(i));
    REQUIRE(st[15] == static_cast<std::uint32_t>(i >> 32));
  }
}

// getState() names the block of the next output, result_index() its position:
// a generator rebuilt from the two continues the stream.
TEST_CASE("ChaCha getState and result_index give the stream position", "[chacha]") {
  const std::array<ChaCha20::matrix_word, 8> key = {1, 2, 3, 4, 5, 6, 7, 8};
  ChaCha20 g(key, 5, 9);
  REQUIRE(g.result_index() == 8);
  for (int k = 1; k <= 20; ++k) {
    INFO("k: " << k);
    g();
    REQUIRE(g.result_index() == (k - 1) % 8 + 1);
    const auto st = g.getState();
    const std::uint64_t counter = (std::uint64_t{st[13]} << 32) | st[12];
    REQUIRE(counter == 5 + static_cast<std::uint64_t>(k / 8));
    ChaCha20 r(key, counter, 9);
    for (int i = 0; i < g.result_index() % 8; ++i)
      r();
    auto copy = g;
    REQUIRE(r() == copy());
  }
}

TEST_CASE("ChaCha adjacent streams share no value", "[chacha][stream]") {
  for (const std::uint64_t i : {std::uint64_t{0}, std::uint64_t{1}, std::uint64_t{1} << 40}) {
    INFO("i: " << i);
    auto a = ChaCha20::stream(kStreamKey, i);
    auto b = ChaCha20::stream(kStreamKey, i + 1);
    std::array<std::uint64_t, 64> oa{}, ob{};
    for (auto &v : oa) {
      v = a();
    }
    for (auto &v : ob) {
      v = b();
    }
    int shared = 0;
    for (const auto xv : oa) {
      for (const auto yv : ob) {
        shared += (xv == yv);
      }
    }
    REQUIRE(shared == 0);
  }
}
