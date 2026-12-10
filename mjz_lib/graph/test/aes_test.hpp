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

// the standalone AES-256 test ( opt/aes.hpp 's two faces ) -- its own
// TU , its own binary , SEPARATE from the graph fuzzing :
//
//   - the known-answer battery : the FIPS-197 appendix C.3 vector ( the
//     canonical AES-256 KAT , ciphertext 8ea2b7ca516745bfeafc49904b496089 )
//     plus six pinned vectors whose u256 spellings were generated and
//     verified against an independent OpenSSL-backed python , each
//     checked ENCRYPT and DECRYPT , at COMPILE time ( static_assert ,
//     the " run both in compiler and runtime to check UB " discipline )
//     and again at runtime ;
//   - the two word orders of the u256 : every check runs on the default
//     version AND on a big-endian-words version ( the uintN_t storage
//     face -- nth_word 's reversed indexing must answer identically ) ;
//   - THE REAL DEAL differential : the fuzz draws random keys and
//     blocks and compares both faces against OpenSSL 's own AES-256-ECB
//     single block ( EVP , padding off , -lcrypto ) , byte for byte ;
//   - the u256 carry contracts : the block 's high 128 bits are IGNORED
//     ( junk up there must not change the answer ) and the answer 's
//     high 128 bits are ZERO ( the zero-extended out state ) ;
//   - the roundtrip : decrypt ( encrypt ( k , b ) ) == b on every draw .
//
// run : aes_test [--iters N] [--seconds T] [--seed S] [--quiet]
// ( a separate runner -- scripts/aes_runner.cpp -- is the TU ; link
// with -lcrypto . NOT part of run_all_graph_tests for exactly that
// reason : the battery TU stays OpenSSL-free . )

#ifndef MJZ_SRC_GRAPH_TEST_aes_test_FILE_
#define MJZ_SRC_GRAPH_TEST_aes_test_FILE_

#include "../opt/aes.hpp"
#include "cmdline.hpp"
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <openssl/evp.h>
#include <random>
#include <string>

namespace mjz::graph_ns::test_ns {
namespace aes_test_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;
using opt_ns::aes256_decrypt_block;
using opt_ns::aes256_encrypt_block;
using opt_ns::aes_ns::le_byte_of;

// the two word orders : the default version and a big-endian-words
// flavor ( the uintN_t storage face -- only the words[] layout flips ,
// nth_word keeps its logical low-to-high meaning ) .
inline constexpr version_t aes_le_version_v{};
inline constexpr version_t aes_be_version_v = [] {
  version_t v{};
  auto val = v.make();
  val.m_is_BE_ = 1;
  version_t r{};
  r.value_ = int64_t(val);
  return r;
}();

// the known-answer table : the four u64 limbs of each u256 , LOW word
// first ( the uintN_t ctor 's own " low to high " order ) . the FIPS
// C.3 key 000102..1f / block 00112233..ff ride the LE-byte contract :
// key byte j = LE byte j of the key u256 , block byte j = LE byte j of
// the block u256 's low half . the x0..x5 vectors were generated with
// python 's cryptography ( OpenSSL-backed ) over full-width keys .
struct kat_t {
  uint64_t key[4];
  uint64_t pt[4];
  uint64_t ct[4];
};
inline constexpr kat_t kats_v[] = {
    // fips-197-c3
    {{0x0706050403020100ull, 0x0f0e0d0c0b0a0908ull, 0x1716151413121110ull,
      0x1f1e1d1c1b1a1918ull},
     {0x7766554433221100ull, 0xffeeddccbbaa9988ull, 0x0000000000000000ull,
      0x0000000000000000ull},
     {0xbf456751cab7a28eull, 0x8960494b9049fceaull, 0x0000000000000000ull,
      0x0000000000000000ull}},
    // x0
    {{0x9fb3355b6f853267ull, 0x1d9cd9539548c6d3ull, 0xde0a0085ea0a7954ull,
      0xd13a50387af8b772ull},
     {0x691b8f8299365a72ull, 0x04c6488044cf824cull, 0x0000000000000000ull,
      0x0000000000000000ull},
     {0x0eeebbd7cbfc1df8ull, 0xe815aa3569879735ull, 0x0000000000000000ull,
      0x0000000000000000ull}},
    // x1
    {{0xb745a6dca197f57aull, 0xa4e201718cc2b7baull, 0x5f52d45c4332e7ebull,
      0x129dca9763cfae63ull},
     {0xcdeae550bf307347ull, 0xb5c2f711a1f9dce8ull, 0x0000000000000000ull,
      0x0000000000000000ull},
     {0xfd24e3f5b3e5c990ull, 0x29dd0301dbce7cd4ull, 0x0000000000000000ull,
      0x0000000000000000ull}},
    // x2
    {{0x6cec8a30b55f0d40ull, 0x87142429c6d1b955ull, 0x61f86b7473364cb5ull,
      0xd6637ff176a7c662ull},
     {0x68cdf8a7bb7b0d66ull, 0x1a08373b60986fbeull, 0x0000000000000000ull,
      0x0000000000000000ull},
     {0x85842a375426a61full, 0x9b3297e0abadf44cull, 0x0000000000000000ull,
      0x0000000000000000ull}},
    // x3
    {{0xfc3081d8c1261548ull, 0xcfc49a3db57c0cedull, 0xa37112e136499530ull,
      0xfeaee33fb61b465dull},
     {0x2f6211048d680079ull, 0x4d34420120f98b39ull, 0x0000000000000000ull,
      0x0000000000000000ull},
     {0x4da390036f5c40c6ull, 0xa36c6c8c86ff8449ull, 0x0000000000000000ull,
      0x0000000000000000ull}},
    // x4
    {{0x04f35e18063e06e2ull, 0x7a1fe80a79e4ba5eull, 0x110c45d38654a4eeull,
      0xab5ac8db0486e93dull},
     {0x9af1b24ef96b29c0ull, 0x7bc0f4a1024c0490ull, 0x0000000000000000ull,
      0x0000000000000000ull},
     {0x8d2e3b016b80bac7ull, 0x9a2fc856de4056aaull, 0x0000000000000000ull,
      0x0000000000000000ull}},
    // x5
    {{0x08aafe914c30e4b2ull, 0x8c6958a1d824f8c7ull, 0xc095bff1b12b479full,
      0xc87a15594eab6e62ull},
     {0x733fa6052c32ab3cull, 0xd1d698451d25cb5full, 0x0000000000000000ull,
      0x0000000000000000ull},
     {0xfbf77770db86f728ull, 0x57547861a56678eeull, 0x0000000000000000ull,
      0x0000000000000000ull}},
};

// the u256 from its four low-to-high limbs ( the explicit ctor ) .
template <version_t version_v>
MJZ_CX_FN uintN_t<version_v, 256> u256_limbs(const uint64_t (&w)[4]) noexcept {
  return uintN_t<version_v, 256>(w[0], w[1], w[2], w[3]);
}

// the whole known-answer battery under constexpr : both directions ,
// every vector . a FALSE answer here is a compile error , so the TU
// itself refuses to build on a broken cipher .
template <version_t version_v> MJZ_CX_FN bool kats_pass_impl() noexcept {
  for (const kat_t &v : kats_v) {
    const uintN_t<version_v, 256> key = u256_limbs<version_v>(v.key);
    const uintN_t<version_v, 256> pt = u256_limbs<version_v>(v.pt);
    const uintN_t<version_v, 256> ct = u256_limbs<version_v>(v.ct);
    if (!(aes256_encrypt_block<version_v>(key, pt) == ct))
      return false;
    if (!(aes256_decrypt_block<version_v>(key, ct) == pt))
      return false;
  }
  return true;
}
static_assert(kats_pass_impl<aes_le_version_v>(),
              "AES-256 constexpr known-answer battery ( LE words ) failed");
static_assert(kats_pass_impl<aes_be_version_v>(),
              "AES-256 constexpr known-answer battery ( BE words ) failed");

// ---------- the runtime faces ----------
static uint64_t g_checks = 0;
static uint64_t g_fails = 0;
static bool g_quiet = false;

static void fail(const char *what, uint64_t seed) {
  g_fails++;
  std::printf("AES FAIL [%s] seed %llu\n", what, (unsigned long long)seed);
}

// the four logical limbs , LOW word first ( nth_word 's own order ,
// whatever the storage face ) , printed high-to-low .
static void dump_u256(const char *tag, const uint64_t *w_low_first) {
  std::printf(
      "    %-14s = %016llx %016llx %016llx %016llx\n", tag,
      (unsigned long long)w_low_first[3], (unsigned long long)w_low_first[2],
      (unsigned long long)w_low_first[1], (unsigned long long)w_low_first[0]);
}
template <version_t version_v>
static void dump_answer(const char *tag, const uintN_t<version_v, 256> &v) {
  uint64_t w[4]{};
  for (uintlen_t i{}; i < 4; ++i)
    w[i] = v.nth_word(i);
  dump_u256(tag, w);
}

// THE REAL DEAL : OpenSSL 's own AES-256-ECB over exactly one block
// ( padding off ) -- the reference the fuzz differentials against .
static bool evp_aes256_block(bool encrypt, const uint8_t *key,
                             const uint8_t *in, uint8_t *out) noexcept {
  EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
  if (!ctx)
    return false;
  bool ok = 1 == EVP_CipherInit_ex(ctx, EVP_aes_256_ecb(), nullptr, key,
                                   nullptr, encrypt ? 1 : 0);
  ok = ok && 1 == EVP_CIPHER_CTX_set_padding(ctx, 0);
  int len = 0;
  ok = ok && 1 == EVP_CipherUpdate(ctx, out, &len, in, 16) && 16 == len;
  int fin = 0;
  ok = ok && 1 == EVP_CipherFinal_ex(ctx, out + len, &fin) && 0 == fin;
  EVP_CIPHER_CTX_free(ctx);
  return ok;
}

// the LE-byte views of a u256 ( the aes.hpp contract spelled again at
// the differential , so a convention drift fails loud ) .
template <version_t version_v>
static void key_bytes_of(const uintN_t<version_v, 256> &key,
                         uint8_t (&kb)[32]) noexcept {
  for (uintlen_t j{}; j < 32; ++j)
    kb[j] = le_byte_of(key, j);
}
template <version_t version_v>
static void block_bytes_of(const uintN_t<version_v, 256> &block,
                           uint8_t (&bb)[16]) noexcept {
  for (uintlen_t j{}; j < 16; ++j)
    bb[j] = le_byte_of(block, j);
}
static bool bytes_agree(const uint8_t *a, const uint8_t *b) noexcept {
  for (uintlen_t i{}; i < 16; ++i)
    if (a[i] != b[i])
      return false;
  return true;
}

template <version_t version_v> static void kat_runtime_round(uint64_t seed) {
  for (const kat_t &v : kats_v) {
    const uintN_t<version_v, 256> key = u256_limbs<version_v>(v.key);
    const uintN_t<version_v, 256> pt = u256_limbs<version_v>(v.pt);
    const uintN_t<version_v, 256> ct = u256_limbs<version_v>(v.ct);
    const uintN_t<version_v, 256> e = aes256_encrypt_block<version_v>(key, pt);
    const uintN_t<version_v, 256> d = aes256_decrypt_block<version_v>(key, ct);
    g_checks += 2;
    if (!(e == ct)) {
      fail("kat-encrypt", seed);
      dump_u256("key", v.key);
      dump_u256("pt", v.pt);
      dump_answer("got", e);
    }
    if (!(d == pt)) {
      fail("kat-decrypt", seed);
      dump_u256("key", v.key);
      dump_u256("ct", v.ct);
      dump_answer("got", d);
    }
  }
}

// one fuzz round over ONE word order : the OpenSSL answers and the
// five contracts ( enc / dec vs the real deal , the roundtrip , the
// ignore-high , the zero-extended-out ) . the limbs come in LOW-word
// first , the junk already sitting in the block 's high half .
template <version_t version_v>
static void fuzz_round_of(const uint64_t (&kw)[4], const uint64_t (&bw)[4],
                          uint64_t seed) {
  uint8_t kb[32]{}, in[16]{}, enc_ref[16]{}, dec_ref[16]{}, got[16]{};
  const uint64_t bl[4] = {bw[0], bw[1], 0, 0};
  const uintN_t<version_v, 256> key = u256_limbs<version_v>(kw);
  const uintN_t<version_v, 256> block = u256_limbs<version_v>(bl);
  const uintN_t<version_v, 256> block_junk = u256_limbs<version_v>(bw);
  key_bytes_of<version_v>(key, kb);
  block_bytes_of<version_v>(block, in);
  // the real deal : OpenSSL 's own single-block AES-256-ECB answers .
  if (!evp_aes256_block(true, kb, in, enc_ref) ||
      !evp_aes256_block(false, kb, enc_ref, dec_ref)) {
    fail("openssl-evp", seed);
    return;
  }
  const uintN_t<version_v, 256> ct =
      aes256_encrypt_block<version_v>(key, block);
  const uintN_t<version_v, 256> pt = aes256_decrypt_block<version_v>(key, ct);
  block_bytes_of<version_v>(ct, got);
  g_checks += 4;
  if (!bytes_agree(got, enc_ref)) {
    fail("enc-vs-openssl", seed);
    dump_u256("key", kw);
    dump_u256("block", bl);
  }
  block_bytes_of<version_v>(pt, got);
  if (!bytes_agree(got, in)) {
    fail("dec-vs-openssl", seed);
    dump_u256("key", kw);
    dump_u256("ct", bl);
  }
  if (!(pt == block)) {
    fail("roundtrip", seed);
    dump_u256("key", kw);
    dump_u256("block", bl);
  }
  // the carry contracts : junk in the high half ignored , the answer
  // 's high half zero .
  const uintN_t<version_v, 256> ct_junk =
      aes256_encrypt_block<version_v>(key, block_junk);
  g_checks += 2;
  if (!(ct_junk == ct)) {
    fail("ignore-high-128", seed);
    dump_u256("key", kw);
    dump_u256("junk", bw);
  }
  // the answer 's high 128 bits are zero : the word read ( no uintN_t
  // shift -- the lib 's own shift internals would instantiate under
  // the BE storage face for no extra coverage ) .
  if (!!(ct.nth_word(uintlen_t(2)) | ct.nth_word(uintlen_t(3)))) {
    fail("zero-extended-out", seed);
    dump_u256("key", kw);
    dump_u256("block", bl);
  }
}

// the draw : the key and the block are full-width random u256s ( the
// block 's high half IS the junk face ) , both word orders answer .
static void fuzz_round(std::mt19937_64 &rng, uint64_t seed) {
  uint64_t kw[4]{}, bw[4]{};
  for (uint64_t &w : kw)
    w = rng();
  for (uint64_t &w : bw)
    w = rng();
  fuzz_round_of<aes_le_version_v>(kw, bw, seed);
  fuzz_round_of<aes_be_version_v>(kw, bw, seed);
}

inline int run_aes_test_impl(const ::mjz::cmdline_ns::main_args_t &args) {
  g_checks = 0;
  g_fails = 0;
  g_quiet = false;
  // the typed option spec , the same constexpr machinery the graph fuzz
  // driver rides : --iters ( default 1000 ) , --seconds ( 0 ) , --seed
  // ( 0 = time based ) , --quiet .
  constexpr auto spec =
      ::mjz::tuple_t{::mjz::cmdline_ns::val_opt_t{"--iters", uint64_t(1000)},
                     ::mjz::cmdline_ns::val_opt_t{"--seconds", uint64_t(0)},
                     ::mjz::cmdline_ns::val_opt_t{"--seed", uint64_t(0)},
                     ::mjz::cmdline_ns::flag_opt_t{"--quiet"}};
  const auto parsed = args.parse(spec);
  if (!parsed) {
    std::printf("aes test : bad command line ( token %llu : '%.*s' : %s )\n",
                (unsigned long long)parsed.bad_token_,
                int(parsed.bad_name_.size()), parsed.bad_name_.data(),
                ::mjz::cmdline_ns::errc_message(parsed.errc()).data());
    ::mjz::cmdline_ns::print_usage("aes_test", spec);
    return 2;
  }
  const auto [iters, seconds, seed_opt, quiet] = parsed.values_;
  g_quiet = quiet;
  uint64_t seed = seed_opt;
  if (!seed)
    seed =
        uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()) &
        ~uint64_t(0xf);
  std::printf("aes test : seed %llu , iters %llu%s\n", (unsigned long long)seed,
              (unsigned long long)iters, seconds ? " ( or time limit )" : "");
  const auto t0 = std::chrono::steady_clock::now();
  std::printf("  [kat]\n");
  kat_runtime_round<aes_le_version_v>(seed);
  kat_runtime_round<aes_be_version_v>(seed);
  std::printf("  [fuzz]\n");
  std::mt19937_64 rng(seed);
  uint64_t done = 0;
  for (uint64_t i = 0; i < iters; ++i) {
    fuzz_round(rng, seed * 1000003ull + i);
    done++;
    if (seconds && std::chrono::duration_cast<std::chrono::seconds>(
                       std::chrono::steady_clock::now() - t0)
                           .count() >= int64_t(seconds))
      break;
    if (!g_quiet && (done % 250) == 0)
      std::printf("  iter %llu : %llu checks , %llu fails\n",
                  (unsigned long long)done, (unsigned long long)g_checks,
                  (unsigned long long)g_fails);
  }
  std::printf("aes test done : %llu iterations , %llu checks , %llu fails\n",
              (unsigned long long)done, (unsigned long long)g_checks,
              (unsigned long long)g_fails);
  return g_fails ? 1 : 0;
}

} // namespace aes_test_detail_ns

inline int run_aes_test(int argc, char **argv) {
  return aes_test_detail_ns::run_aes_test_impl(
      ::mjz::cmdline_ns::main_args_t::from_argc_argv(argc, argv));
}
// the plain-call form ( the same typed-spec route as the fuzz 's ) .
inline int run_aes_test(uint64_t iters_ = 0, uint64_t seed_ = 0,
                        bool quiet_ = false, uint64_t seconds_ = 0) {
  std::string cmdline = "aes_test";
  if (iters_) {
    cmdline += " --iters ";
    cmdline += std::to_string(iters_);
  }
  if (seed_) {
    cmdline += " --seed ";
    cmdline += std::to_string(seed_);
  }
  if (seconds_) {
    cmdline += " --seconds ";
    cmdline += std::to_string(seconds_);
  }
  if (quiet_)
    cmdline += " --quiet";
  return aes_test_detail_ns::run_aes_test_impl(
      ::mjz::cmdline_ns::main_args_t::from_string(cmdline));
}

} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_aes_test_FILE_
