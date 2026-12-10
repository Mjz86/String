/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#ifndef MJZ_SRC_OPT_aes_FILE_
#define MJZ_SRC_OPT_aes_FILE_
#include "../../uintN.hpp"
#include <array>
#include <cstdint>

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// aes_ns: the constexpr AES-256 single-block faces over the lib 's own u256
// ---------------------------------------------------------------------------
//
// THE CONTRACT. The faces speak the FIPS-197 AES-256 cipher ( Nk = 8 ,
// Nb = 4 , Nr = 14 ) one block at a time , with the key and the block
// both carried as the lib 's fixed 256-bit big integer (
// uintN_t<version_v,256> ) :
//   - the KEY is the full u256 -- its 32 little-endian bytes are the
//     key bytes in FIPS order ( key byte j = LE byte j of the value ) ;
//   - the BLOCK rides the LOW 128 bits of its u256 -- the 16 LE bytes
//     are the block bytes in FIPS input order , and the high 128 bits
//     of the block argument are IGNORED ;
//   - the ANSWER is the 128-bit ciphertext ( plaintext for the decrypt
//     face ) zero-extended into a u256 the same way -- LE byte order ,
//     high half zero .
// Both faces are constexpr : the whole cipher ( the compile-time-built
// S-box / inverse-S-box / Rcon tables , the 240-byte key schedule and
// the 14 rounds ) runs equally at compile time and at runtime , on the
// same uintN_t word plumbing whatever the version 's word order is .
//
// the byte view is the value 's own : byte j = the j-th LITTLE-ENDIAN
// byte ( bits [8j , 8j+8) ) of the u256 -- spelled through nth_word ,
// so the version 's word storage order never leaks into the answer .
namespace aes_ns {

// the little-endian byte face of a fixed big int : LE byte j of the value .
template <version_t version_v, uintlen_t n_bits>
MJZ_CX_FN uint8_t le_byte_of(const uintN_t<version_v, n_bits> &v,
                             uintlen_t j) noexcept {
  return uint8_t((v.nth_word(j >> 3) >> ((j & 7) * 8)) & uint8_t(0xff));
}

// the u256 built back from LE bytes ( n_bytes <= 32 , the rest stays zero ) .
template <version_t version_v, uintlen_t n_bytes>
MJZ_CX_FN uintN_t<version_v, 256>
u256_from_le_bytes(const std::array<uint8_t, n_bytes> &bytes) noexcept {
  static_assert(n_bytes <= 32);
  uintN_t<version_v, 256> ret{};
  for (uintlen_t j{}; j < n_bytes; ++j)
    ret.nth_word(j >> 3) |= uint64_t(bytes[j]) << ((j & 7) * 8);
  return ret;
}

namespace aes_detail_ns {
// -----------------------------------------------------------------------
// the GF ( 2^8 ) arithmetic and the compile-time tables .
// every table is COMPUTED by its constexpr factory -- nothing is
// hand-copied -- and the KAT + the live OpenSSL differential in
// graph/test/aes_test.hpp pin the whole construction .
// -----------------------------------------------------------------------

// the GF ( 2^8 ) product , the xtime carry chain ( modulus x^8+x^4+x^3+x+1 ) .
MJZ_CX_FN uint8_t gf_mul(uint8_t a, uint8_t b) noexcept {
  uint8_t p{};
  for (uintlen_t i{}; i < 8; ++i) {
    p ^= uint8_t((b & 1) ? a : 0);
    const bool carry = (a & 0x80) != 0;
    a <<= 1;
    if (carry)
      a ^= 0x1b;
    b >>= 1;
  }
  return p;
}

// the multiplicative inverse : a^254 by squaring ( a^0 = 0 maps to 0 ) .
MJZ_CX_FN uint8_t gf_inv(uint8_t a) noexcept {
  uint8_t x = gf_mul(a, a); // a^2
  uint8_t r = x;
  for (uintlen_t i{}; i < 6; ++i) {
    x = gf_mul(x, x);
    r = gf_mul(r, x);
  }
  return r;
}

// the S-box entry : the inverse then the affine map
// ( b'_i = b_i + b_(i+4) + b_(i+5) + b_(i+6) + b_(i+7) + c_i , c = 0x63 ) .
MJZ_CX_FN uint8_t sbox_byte(uint8_t a) noexcept {
  const uint8_t inv = a ? gf_inv(a) : uint8_t(0);
  uint8_t r{};
  for (uintlen_t i{}; i < 8; ++i) {
    const uint8_t bit =
        uint8_t((uint8_t(inv >> i) ^ uint8_t(inv >> ((i + 4) & 7)) ^
                 uint8_t(inv >> ((i + 5) & 7)) ^ uint8_t(inv >> ((i + 6) & 7)) ^
                 uint8_t(inv >> ((i + 7) & 7)) ^ uint8_t(0x63 >> i)) &
                uint8_t(1));
    r |= uint8_t(bit << i);
  }
  return r;
}

MJZ_CX_FN std::array<uint8_t, 256> make_sbox() noexcept {
  std::array<uint8_t, 256> t{};
  for (uintlen_t i{}; i < 256; ++i)
    t[i] = sbox_byte(uint8_t(i));
  return t;
}
// the inverse permutation of the S-box ( the decrypt table ) .
MJZ_CX_FN std::array<uint8_t, 256> make_inv_sbox() noexcept {
  const std::array<uint8_t, 256> sbox = make_sbox();
  std::array<uint8_t, 256> t{};
  for (uintlen_t i{}; i < 256; ++i)
    t[sbox[i]] = uint8_t(i);
  return t;
}
// the key-schedule round constants ( rcon [ i ] = x^(i-1) in GF ( 2^8 ) ) .
MJZ_CX_FN std::array<uint8_t, 12> make_rcon() noexcept {
  std::array<uint8_t, 12> t{};
  for (uintlen_t i{1}; i < t.size(); ++i)
    t[i] = t[i - 1] ? uint8_t((t[i - 1] << 1) ^ ((t[i - 1] & 0x80) ? 0x1b : 0))
                    : uint8_t(1);
  return t;
}

MJZ_MCONSTANT(auto) aes_sbox_v = make_sbox();
MJZ_MCONSTANT(auto) aes_inv_sbox_v = make_inv_sbox();
MJZ_MCONSTANT(auto) aes_rcon_v = make_rcon();

inline constexpr uintlen_t aes_block_bytes_v = 16;
inline constexpr uintlen_t aes_key256_bytes_v = 32;
inline constexpr uintlen_t aes_round_count_v = 14;
inline constexpr uintlen_t aes_schedule_bytes_v =
    16 * (aes_round_count_v + 1); // 240

// the 240-byte key schedule ( the 60 four-byte words , flat , FIPS order :
// word w 's byte j sits at [4*w+j] , the master key 's first 32 bytes ARE
// words 0..7 ) . AES-256 's extra SubWord at w % 8 == 4 rides the same loop .
MJZ_CX_FN std::array<uint8_t, aes_schedule_bytes_v>
make_schedule256(const std::array<uint8_t, 32> &key) noexcept {
  std::array<uint8_t, aes_schedule_bytes_v> w{};
  for (uintlen_t i{}; i < aes_key256_bytes_v; ++i)
    w[i] = key[i];
  for (uintlen_t wd{8}; wd < 4 * (aes_round_count_v + 1); ++wd) {
    std::array<uint8_t, 4> t{w[4 * (wd - 1)], w[4 * (wd - 1) + 1],
                             w[4 * (wd - 1) + 2], w[4 * (wd - 1) + 3]};
    if (0 == wd % 8) {
      // RotWord then SubWord then the Rcon xor .
      const uint8_t head = t[0];
      for (uintlen_t i{}; i + 1 < 4; ++i)
        t[i] = t[i + 1];
      t[3] = head;
      for (uint8_t &b : t)
        b = aes_sbox_v[b];
      t[0] ^= aes_rcon_v[wd / 8];
    } else if (4 == wd % 8) {
      for (uint8_t &b : t)
        b = aes_sbox_v[b];
    }
    for (uintlen_t i{}; i < 4; ++i)
      w[4 * wd + i] = uint8_t(w[4 * (wd - 8) + i] ^ t[i]);
  }
  return w;
}

// the state is the FIPS flat order : st [ r + 4c ] = s [ r ][ c ] , i.e.
// byte i of the block IS state position i -- the AddRoundKey byte i
// then lands at schedule [16*round + i] positionally .
using aes_state_t = std::array<uint8_t, aes_block_bytes_v>;

MJZ_CX_FN void add_round_key(aes_state_t &st, const std::array<uint8_t, 240> &w,
                             uintlen_t round) noexcept {
  for (uintlen_t i{}; i < aes_block_bytes_v; ++i)
    st[i] ^= w[16 * round + i];
}

MJZ_CX_FN void sub_bytes(aes_state_t &st) noexcept {
  for (uint8_t &b : st)
    b = aes_sbox_v[b];
}
MJZ_CX_FN void inv_sub_bytes(aes_state_t &st) noexcept {
  for (uint8_t &b : st)
    b = aes_inv_sbox_v[b];
}

// row r rotates LEFT by r columns .
MJZ_CX_FN void shift_rows(aes_state_t &st) noexcept {
  aes_state_t in = st;
  for (uintlen_t r{1}; r < 4; ++r)
    for (uintlen_t c{}; c < 4; ++c)
      st[r + 4 * c] = in[r + 4 * ((c + r) & 3)];
}
// row r rotates RIGHT by r columns .
MJZ_CX_FN void inv_shift_rows(aes_state_t &st) noexcept {
  aes_state_t in = st;
  for (uintlen_t r{1}; r < 4; ++r)
    for (uintlen_t c{}; c < 4; ++c)
      st[r + 4 * c] = in[r + 4 * ((c + 4 - r) & 3)];
}

MJZ_CX_FN void mix_columns(aes_state_t &st) noexcept {
  for (uintlen_t c{}; c < 4; ++c) {
    const uint8_t a0 = st[4 * c], a1 = st[4 * c + 1], a2 = st[4 * c + 2],
                  a3 = st[4 * c + 3];
    st[4 * c + 0] = uint8_t(gf_mul(a0, 2) ^ gf_mul(a1, 3) ^ a2 ^ a3);
    st[4 * c + 1] = uint8_t(a0 ^ gf_mul(a1, 2) ^ gf_mul(a2, 3) ^ a3);
    st[4 * c + 2] = uint8_t(a0 ^ a1 ^ gf_mul(a2, 2) ^ gf_mul(a3, 3));
    st[4 * c + 3] = uint8_t(gf_mul(a0, 3) ^ a1 ^ a2 ^ gf_mul(a3, 2));
  }
}
MJZ_CX_FN void inv_mix_columns(aes_state_t &st) noexcept {
  for (uintlen_t c{}; c < 4; ++c) {
    const uint8_t a0 = st[4 * c], a1 = st[4 * c + 1], a2 = st[4 * c + 2],
                  a3 = st[4 * c + 3];
    st[4 * c + 0] = uint8_t(gf_mul(a0, 14) ^ gf_mul(a1, 11) ^ gf_mul(a2, 13) ^
                            gf_mul(a3, 9));
    st[4 * c + 1] = uint8_t(gf_mul(a0, 9) ^ gf_mul(a1, 14) ^ gf_mul(a2, 11) ^
                            gf_mul(a3, 13));
    st[4 * c + 2] = uint8_t(gf_mul(a0, 13) ^ gf_mul(a1, 9) ^ gf_mul(a2, 14) ^
                            gf_mul(a3, 11));
    st[4 * c + 3] = uint8_t(gf_mul(a0, 11) ^ gf_mul(a1, 13) ^ gf_mul(a2, 9) ^
                            gf_mul(a3, 14));
  }
}

} // namespace aes_detail_ns

// ---------------------------------------------------------------------------
// THE TWO FACES . aes256_encrypt_block ( key , block ) and
// aes256_decrypt_block ( key , block ) -- both pure , both constexpr ,
// both u256 in / u256 out per the banner 's byte contract .
// ---------------------------------------------------------------------------

template <version_t version_v>
MJZ_CX_FN uintN_t<version_v, 256>
aes256_encrypt_block(const uintN_t<version_v, 256> &key,
                     const uintN_t<version_v, 256> &block) noexcept {
  namespace d = aes_detail_ns;
  std::array<uint8_t, 32> kb{};
  for (uintlen_t j{}; j < 32; ++j)
    kb[j] = le_byte_of(key, j);
  d::aes_state_t st{};
  for (uintlen_t j{}; j < d::aes_block_bytes_v; ++j)
    st[j] = le_byte_of(block, j);
  const std::array<uint8_t, 240> w = d::make_schedule256(kb);
  d::add_round_key(st, w, 0);
  for (uintlen_t round{1}; round < d::aes_round_count_v; ++round) {
    d::sub_bytes(st);
    d::shift_rows(st);
    d::mix_columns(st);
    d::add_round_key(st, w, round);
  }
  d::sub_bytes(st);
  d::shift_rows(st);
  d::add_round_key(st, w, d::aes_round_count_v);
  return u256_from_le_bytes<version_v>(st);
}

template <version_t version_v>
MJZ_CX_FN uintN_t<version_v, 256>
aes256_decrypt_block(const uintN_t<version_v, 256> &key,
                     const uintN_t<version_v, 256> &block) noexcept {
  namespace d = aes_detail_ns;
  std::array<uint8_t, 32> kb{};
  for (uintlen_t j{}; j < 32; ++j)
    kb[j] = le_byte_of(key, j);
  d::aes_state_t st{};
  for (uintlen_t j{}; j < d::aes_block_bytes_v; ++j)
    st[j] = le_byte_of(block, j);
  const std::array<uint8_t, 240> w = d::make_schedule256(kb);
  d::add_round_key(st, w, d::aes_round_count_v);
  for (uintlen_t ri{1}; ri < d::aes_round_count_v; ++ri) {
    const uintlen_t round = d::aes_round_count_v - ri;
    d::inv_shift_rows(st);
    d::inv_sub_bytes(st);
    d::add_round_key(st, w, round);
    d::inv_mix_columns(st);
  }
  d::inv_shift_rows(st);
  d::inv_sub_bytes(st);
  d::add_round_key(st, w, 0);
  return u256_from_le_bytes<version_v>(st);
}

using aes_detail_ns::aes_block_bytes_v;
using aes_detail_ns::aes_key256_bytes_v;
using aes_detail_ns::aes_round_count_v;

} // namespace aes_ns
using aes_ns::aes256_decrypt_block;
using aes_ns::aes256_encrypt_block;
};     // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_aes_FILE_
