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

// the standalone AES-256 test ( mjz_lib/aes.hpp 's struct faces ) -- its own
// TU , its own binary , SEPARATE from the graph fuzzing :
//
//   - the known-answer battery : the FIPS-197 appendix C.3 vector ( the
//     canonical AES-256 KAT , ciphertext 8ea2b7ca516745bfeafc49904b496089 )
//     plus six pinned vectors whose spellings were generated and
//     verified against an independent OpenSSL-backed python , each
//     checked ENCRYPT and DECRYPT , at COMPILE time ( static_assert ,
//     the " run both in compiler and runtime to check UB " discipline )
//     and again at runtime ;
//   - both version instantiations : every check runs on the default
//     version AND on a big-endian-words version ( the version_t
//     template face -- the struct must answer identically whatever the
//     version 's storage flavor is ) ;
//   - THE REAL DEAL differential : the fuzz draws random keys and
//     blocks and compares the cipher against OpenSSL 's own
//     AES-256-ECB single block ( EVP , padding off , -lcrypto ) ,
//     byte for byte -- THREE blocks per key on ONE cipher object ,
//     pinning the schedule-reuse contract ( the ctor expands the
//     schedule once ; the block faces ride it ) ;
//   - the roundtrip : decrypt ( encrypt ( k , b ) ) == b on every draw .
//
// run : aes_test [--iters N] [--seconds T] [--seed S] [--quiet]
// ( a separate runner -- scripts/aes_runner.cpp -- is the TU ; link
// with -lcrypto . NOT part of run_all_graph_tests for exactly that
// reason : the battery TU stays OpenSSL-free . )

#ifndef MJZ_SRC_GRAPH_TEST_aes_test_FILE_
#define MJZ_SRC_GRAPH_TEST_aes_test_FILE_

#include "../../aes.hpp"
#include "cmdline.hpp"
#include <openssl/evp.h>
namespace mjz::graph_ns::test_ns {
namespace aes_test_detail_ns {

using namespace mjz;

// both version instantiations : the default version and a
// big-endian-words flavor ( the version_t template face -- the
// struct 's answers must not depend on the version 's storage ) .
inline constexpr version_t aes_le_version_v{};
inline constexpr version_t aes_be_version_v = [] {
  version_t v{};
  auto val = v.make();
  val.m_is_BE_ = 1;
  version_t r{};
  r.value_ = int64_t(val);
  return r;
}();

// the byte faces : the key is 32 bytes , the block 16 -- the FIPS
// byte order is the array 's own index order . the table stores the
// four u64 limbs of each key and the two limbs of each block/answer ,
// LOW word first ; the builders spell the little-endian byte view (
// key byte j = LE byte j of the key 's limbs ) .
template <uintlen_t n_bytes, uintlen_t n_limbs>
MJZ_CX_FN void le_bytes_of(const uint64_t (&words)[n_limbs],
                           std::array<uint8_t, n_bytes> &bytes) noexcept {
  static_assert(n_bytes <= n_limbs * 8);
  for (uintlen_t j{}; j < n_bytes; ++j)
    bytes[j] = uint8_t(words[j >> 3] >> ((j & 7) * 8));
}

// the known-answer table : the four u64 limbs of each u256 key and the
// two limbs of each u128 block/answer , LOW word first . the FIPS
// C.3 key 000102..1f / block 00112233..ff ride the LE-byte contract :
// key byte j = LE byte j of the key limbs , block byte j = LE byte j
// of the block limbs . the x0..x5 vectors were generated with
// python 's cryptography ( OpenSSL-backed ) over full-width keys .
struct kat_t {
  uint64_t key[4];
  uint64_t pt[2];
  uint64_t ct[2];
};
inline constexpr kat_t kats_v[] = {
    // fips-197-c3
    {{0x0706050403020100ull, 0x0f0e0d0c0b0a0908ull, 0x1716151413121110ull,
      0x1f1e1d1c1b1a1918ull},
     {0x7766554433221100ull, 0xffeeddccbbaa9988ull},
     {0xbf456751cab7a28eull, 0x8960494b9049fceaull}},
    // x0
    {{0x9fb3355b6f853267ull, 0x1d9cd9539548c6d3ull, 0xde0a0085ea0a7954ull,
      0xd13a50387af8b772ull},
     {0x691b8f8299365a72ull, 0x04c6488044cf824cull},
     {0x0eeebbd7cbfc1df8ull, 0xe815aa3569879735ull}},
    // x1
    {{0xb745a6dca197f57aull, 0xa4e201718cc2b7baull, 0x5f52d45c4332e7ebull,
      0x129dca9763cfae63ull},
     {0xcdeae550bf307347ull, 0xb5c2f711a1f9dce8ull},
     {0xfd24e3f5b3e5c990ull, 0x29dd0301dbce7cd4ull}},
    // x2
    {{0x6cec8a30b55f0d40ull, 0x87142429c6d1b955ull, 0x61f86b7473364cb5ull,
      0xd6637ff176a7c662ull},
     {0x68cdf8a7bb7b0d66ull, 0x1a08373b60986fbeull},
     {0x85842a375426a61full, 0x9b3297e0abadf44cull}},
    // x3
    {{0xfc3081d8c1261548ull, 0xcfc49a3db57c0cedull, 0xa37112e136499530ull,
      0xfeaee33fb61b465dull},
     {0x2f6211048d680079ull, 0x4d34420120f98b39ull},
     {0x4da390036f5c40c6ull, 0xa36c6c8c86ff8449ull}},
    // x4
    {{0x04f35e18063e06e2ull, 0x7a1fe80a79e4ba5eull, 0x110c45d38654a4eeull,
      0xab5ac8db0486e93dull},
     {0x9af1b24ef96b29c0ull, 0x7bc0f4a1024c0490ull},
     {0x8d2e3b016b80bac7ull, 0x9a2fc856de4056aaull}},
    // x5
    {{0x08aafe914c30e4b2ull, 0x8c6958a1d824f8c7ull, 0xc095bff1b12b479full,
      0xc87a15594eab6e62ull},
     {0x733fa6052c32ab3cull, 0xd1d698451d25cb5full},
     {0xfbf77770db86f728ull, 0x57547861a56678eeull}},
};

// the byte view of one KAT row ( the low-to-high limbs in , the FIPS
// byte order out ) .
MJZ_CX_FN void kat_bytes_of(const kat_t &v, std::array<uint8_t, 32> &kb,
                            std::array<uint8_t, 16> &pt,
                            std::array<uint8_t, 16> &ct) noexcept {
  le_bytes_of<32>(v.key, kb);
  le_bytes_of<16>(v.pt, pt);
  le_bytes_of<16>(v.ct, ct);
}

// the whole known-answer battery under constexpr : both directions ,
// every vector , both version instantiations . a FALSE answer here is
// a compile error , so the TU itself refuses to build on a broken
// cipher .
template <version_t version_v> MJZ_CX_FN bool kats_pass_impl() noexcept {
  for (const kat_t &v : kats_v) {
    std::array<uint8_t, 32> kb{};
    std::array<uint8_t, 16> pt{}, ct{};
    kat_bytes_of(v, kb, pt, ct);
    const aes_state_t<version_v> cipher(kb);
    if (!(cipher.encrypt_block(pt) == ct))
      return false;
    if (!(cipher.decrypt_block(ct) == pt))
      return false;
  }
  return true;
}
static_assert(kats_pass_impl<aes_le_version_v>(),
              "AES-256 constexpr known-answer battery ( LE version ) failed");
static_assert(kats_pass_impl<aes_be_version_v>(),
              "AES-256 constexpr known-answer battery ( BE version ) failed");

// ---------- the runtime faces ----------
static uint64_t g_checks = 0;
static uint64_t g_fails = 0;
static bool g_quiet = false;

static void fail(const char *what, uint64_t seed) {
  g_fails++;
  std::printf("AES FAIL [%s] seed %llu\n", what, (unsigned long long)seed);
}

// the byte rows , printed in array order ( the FIPS order ) , 16 per
// line .
static void dump_key(const char *tag, const std::array<uint8_t, 32> &kb) {
  std::printf("    %-14s = ", tag);
  for (uintlen_t i{}; i < kb.size(); ++i)
    std::printf("%02x", kb[i]);
  std::printf("\n");
}
static void dump_block(const char *tag, const std::array<uint8_t, 16> &b) {
  std::printf("    %-14s = ", tag);
  for (uintlen_t i{}; i < b.size(); ++i)
    std::printf("%02x", b[i]);
  std::printf("\n");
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

template <version_t version_v> static void kat_runtime_round(uint64_t seed) {
  for (const kat_t &v : kats_v) {
    std::array<uint8_t, 32> kb{};
    std::array<uint8_t, 16> pt{}, ct{};
    kat_bytes_of(v, kb, pt, ct);
    const aes_state_t<version_v> cipher(kb);
    const std::array<uint8_t, 16> e = cipher.encrypt_block(pt);
    const std::array<uint8_t, 16> d = cipher.decrypt_block(ct);
    g_checks += 2;
    if (!(e == ct)) {
      fail("kat-encrypt", seed);
      dump_key("key", kb);
      dump_block("want", ct);
      dump_block("got", e);
    }
    if (!(d == pt)) {
      fail("kat-decrypt", seed);
      dump_key("key", kb);
      dump_block("want", pt);
      dump_block("got", d);
    }
  }
}

// one fuzz round over ONE version instantiation : the OpenSSL answers
// and the three contracts ( enc / dec vs the real deal , the roundtrip )
// on THREE blocks through ONE cipher object -- the schedule-reuse
// contract ( the ctor expanded it once ) . the key limbs come in
// LOW-word first ; the byte builders spell the FIPS order .
template <version_t version_v>
static void fuzz_round_of(const uint64_t (&kw)[4], const uint64_t (&bw)[3][2],
                          uint64_t seed) {
  std::array<uint8_t, 32> kb{};
  std::array<uint8_t, 16> blocks[3]{}, enc_ref[3]{}, dec_ref[3]{};
  le_bytes_of<32>(kw, kb);
  for (uintlen_t b{}; b < 3; ++b)
    le_bytes_of<16>(bw[b], blocks[b]);
  // the real deal : OpenSSL 's own single-block AES-256-ECB answers .
  for (uintlen_t b{}; b < 3; ++b) {
    if (!evp_aes256_block(true, kb.data(), blocks[b].data(),
                          enc_ref[b].data()) ||
        !evp_aes256_block(false, kb.data(), enc_ref[b].data(),
                          dec_ref[b].data())) {
      fail("openssl-evp", seed);
      return;
    }
  }
  const aes_state_t<version_v> cipher(kb);
  for (uintlen_t b{}; b < 3; ++b) {
    const std::array<uint8_t, 16> ct = cipher.encrypt_block(blocks[b]);
    const std::array<uint8_t, 16> pt = cipher.decrypt_block(ct);
    g_checks += 3;
    if (!(ct == enc_ref[b])) {
      fail("enc-vs-openssl", seed);
      dump_key("key", kb);
      dump_block("block", blocks[b]);
    }
    if (!(pt == dec_ref[b])) {
      fail("dec-vs-openssl", seed);
      dump_key("key", kb);
      dump_block("ct", ct);
    }
    if (!(pt == blocks[b])) {
      fail("roundtrip", seed);
      dump_key("key", kb);
      dump_block("block", blocks[b]);
    }
  }
}

// the draw : the key is a full-width random u256 , the three blocks
// random u128s , both version instantiations answer .
static void fuzz_round(std::mt19937_64 &rng, uint64_t seed) {
  uint64_t kw[4]{}, bw[3][2]{};
  for (uint64_t &w : kw)
    w = rng();
  for (uint64_t (&b)[2] : bw)
    for (uint64_t &w : b)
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

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_aes_test(int argc, char **argv) {
  return run_aes_test(argc, argv);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_aes_test_FILE_
