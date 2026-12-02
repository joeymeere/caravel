/*
 * SHA-256 for building reference trees on the host; constexpr, so it is
 * checked against a known digest at compile time.
 */
#ifndef MERKLE_TESTS_SHA256_HPP
#define MERKLE_TESTS_SHA256_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

using Digest = std::array<uint8_t, 32>;

class Sha256 {
  public:
    constexpr Sha256 &update(const auto *bytes, size_t len) {
        for (size_t i = 0; i < len; i++) push(static_cast<uint8_t>(bytes[i]));
        total_ += len;
        return *this;
    }

    constexpr Sha256 &update(std::string_view s) {
        return update(s.data(), s.size());
    }

    constexpr Digest digest() {
        uint64_t bits = total_ * 8;
        push(0x80);
        while (used_ != 56) push(0);
        for (int i = 7; i >= 0; i--) push(static_cast<uint8_t>(bits >> 8 * i));

        Digest out{};
        for (size_t i = 0; i < 32; i++)
            out[i] = static_cast<uint8_t>(h_[i / 4] >> (24 - 8 * (i % 4)));
        return out;
    }

  private:
    static constexpr uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1,
        0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
        0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
        0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
        0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
        0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
        0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
        0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
        0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
    };

    static constexpr uint32_t rotr(uint32_t x, int n) {
        return x >> n | x << (32 - n);
    }

    constexpr void push(uint8_t b) {
        block_[used_++] = b;
        if (used_ == 64) {
            compress();
            used_ = 0;
        }
    }

    constexpr void compress() {
        uint32_t w[64] = {};
        for (int i = 0; i < 16; i++)
            w[i] = uint32_t{block_[4 * i]} << 24 |
                   uint32_t{block_[4 * i + 1]} << 16 |
                   uint32_t{block_[4 * i + 2]} << 8 | block_[4 * i + 3];
        for (int i = 16; i < 64; i++) {
            uint32_t s0 =
                rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ w[i - 15] >> 3;
            uint32_t s1 =
                rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ w[i - 2] >> 10;
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3];
        uint32_t e = h_[4], f = h_[5], g = h_[6], h = h_[7];
        for (int i = 0; i < 64; i++) {
            uint32_t t1 = h + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) +
                          ((e & f) ^ (~e & g)) + K[i] + w[i];
            uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) +
                          ((a & b) ^ (a & c) ^ (b & c));

            h = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }
        h_[0] += a;
        h_[1] += b;
        h_[2] += c;
        h_[3] += d;
        h_[4] += e;
        h_[5] += f;
        h_[6] += g;
        h_[7] += h;
    }

    uint32_t h_[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19,
    };
    uint8_t block_[64] = {};
    size_t used_       = 0;
    uint64_t total_    = 0;
};

static_assert(
    Sha256().update("abc").digest() ==
    Digest{0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40,
           0xde, 0x5d, 0xae, 0x22, 0x23, 0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17,
           0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad}
);

#endif /* MERKLE_TESTS_SHA256_HPP */
