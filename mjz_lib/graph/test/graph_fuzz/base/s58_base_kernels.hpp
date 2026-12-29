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

// 58. the base kernels round : the two runtime kernels of graph/base.hpp
// against independent models --
//   58a. range_bijective_inv : the random bijective face ( the full
//        round trip both ways ) , the partial injective face ( the - 1
//        holes : mapped ids claim their slot , unmapped slots keep the
//        hole ) and the empty range .
//   58b. word_call_stack_t : the whole public face driven with the
//        rename_ssa discipline ( the reference member object structs ,
//        the frame nesting , the object push / pop round trips , the
//        frame drain ) against a plain model of the word arena -- the
//        stack 's sp / bp mirrors , every op checked , the untouched
//        sentinel words must never move .
// ( the identity passthrough face of range_bijective_inv is s32a 's ;
// the dedup worklist kernel is 42b / 42c 's ; basic_iota_forest_t is a
// plain aggregate and the concepts are compile time -- instantiate
// check 's . )

// the s58 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s58_base_kernels_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s58_base_kernels_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s58_base_kernels(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s58]\n");
  { // 58a. the inverse kernel : range_bijective_inv over its whole
    //      documented domain . the ids are < size or exactly - 1 (
    //      the caller 's contract -- the 6080d24 kernel now GUARDS the
    //      past-the-end ids ( skips them ) , the junk + the two-arg
    //      boards r s130 's ) .
    { // the bijective face : a random permutation of 0..n-1 , the
      // inverse must invert it BOTH ways ( inv[perm[i]] == i for
      // every i , perm[inv[j]] == j for every j ) .
      const uintlen_t n = uintlen_t(g_div.mod(rng(), 12, seed));
      std::vector<uintlen_t> perm(n);
      for (uintlen_t i = 0; i < n; ++i)
        perm[i] = i;
      for (uintlen_t i = 0; i + 1 < n; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), n - i, seed));
        std::swap(perm[i], perm[j]);
      }
      const auto inv = range_bijective_inv<pi_version_v>(perm);
      if (inv.size() != n)
        fail("base-inv-size", seed);
      for (uintlen_t i = 0; i < n; ++i)
        if (inv[perm[i]] != i)
          fail("base-inv-forward", seed);
      for (uintlen_t j = 0; j < n; ++j)
        if (perm[inv[j]] != j)
          fail("base-inverse-backward", seed);
      g_checks++;
    }
    {
      // the partial injective face : k of the n ids keep a shuffled
      // injective image , the rest are - 1 holes . the mapped ids
      // claim exactly their slot , every unmapped slot keeps the - 1
      // hole .
      const uintlen_t n = uintlen_t(1 + g_div.mod(rng(), 12, seed));
      const uintlen_t k = uintlen_t(g_div.mod(rng(), n + 1, seed));
      std::vector<uintlen_t> domain(n);
      for (uintlen_t i = 0; i < n; ++i)
        domain[i] = i;
      for (uintlen_t i = 0; i + 1 < n; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), n - i, seed));
        std::swap(domain[i], domain[j]);
      }
      std::vector<uintlen_t> targets(n);
      for (uintlen_t i = 0; i < n; ++i)
        targets[i] = i;
      for (uintlen_t i = 0; i + 1 < n; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), n - i, seed));
        std::swap(targets[i], targets[j]);
      }
      std::vector<uintlen_t> map(n, uintlen_t(-1));
      std::vector<bool> mapped(n, false);
      for (uintlen_t j = 0; j < k; ++j) {
        map[domain[j]] = targets[j];
        mapped[targets[j]] = true;
      }
      const auto inv = range_bijective_inv<pi_version_v>(map);
      if (inv.size() != n)
        fail("base-inv-partial-size", seed);
      for (uintlen_t i = 0; i < n; ++i) {
        if (map[i] != uintlen_t(-1) && inv[map[i]] != i)
          fail("base-inv-partial-claim", seed);
      }
      for (uintlen_t t = 0; t < n; ++t)
        if (!mapped[t] && inv[t] != uintlen_t(-1))
          fail("base-inv-partial-hole", seed);
      g_checks++;
    }
    {
      // the empty face : the empty range 's inverse is empty .
      const std::vector<uintlen_t> empty{};
      const auto inv = range_bijective_inv<pi_version_v>(empty);
      if (!inv.empty())
        fail("base-inv-empty", seed);
      g_checks++;
    }
    {
      // the singleton face : the identity map of one .
      const std::vector<uintlen_t> one{0};
      const auto inv = range_bijective_inv<pi_version_v>(one);
      if (inv.size() != 1 || inv[0] != 0)
        fail("base-inv-singleton", seed);
      g_checks++;
    }
  } // namespace fuzz_ns
  {
    // 58b. the word call stack kernel : word_call_stack_t against a
    //      plain model of the word arena , driven with the
    //      rename_ssa discipline -- reference member object structs ,
    //      push_frame_object for the frames , push_object / pop_object
    //      for the payload , the remain_frame_size drain , the
    //      frame_word / word reads . the sp / bp mirrors are checked
    //      after EVERY op , the untouched sentinel words must never
    //      move .
    struct frame_ref_t {
      uintlen_t &child_idx;
    };
    struct write_ref_t {
      uintlen_t &variable_index;
      uintlen_t &source_index;
    };
    // the object sizing is the kernel 's own arithmetic ( the
    // sizeof / word count ) -- the model uses the same faces .
    const uintlen_t frame_words =
        uintlen_t(sizeof(frame_ref_t) / sizeof(uintlen_t *));
    const uintlen_t write_words =
        uintlen_t(sizeof(write_ref_t) / sizeof(uintlen_t *));

    const uintlen_t words = uintlen_t(8 + g_div.mod(rng(), 40, seed));
    std::vector<uintlen_t> arena(words, 0);
    for (uintlen_t w = 0; w < words; ++w)
      arena[w] = uintlen_t(0x5eed0000ull + uint64_t(w));
    // the model : the arena mirror , the sp / bp mirrors .
    std::vector<uintlen_t> mem(arena);
    uintlen_t sp{};
    uintlen_t bp{};

    word_call_stack_t stack{arena.begin()};

    // the face checks after every op : has_data / has_frame /
    // frame_size against the mirrors .
    const auto check_face = [&]() {
      if (stack.has_data() != (sp != 0))
        fail("word-stack-has-data", seed);
      if (stack.has_frame() != (bp != 0))
        fail("word-stack-has-frame", seed);
      if (stack.frame_size() != sp - bp)
        fail("word-stack-frame-size", seed);
    };

    const uintlen_t steps = uintlen_t(32 + g_div.mod(rng(), 96, seed));
    for (uintlen_t step = 0; step < steps; ++step) {
      const uintlen_t room = words - sp;
      const uintlen_t op = uintlen_t(g_div.mod(rng(), 8, seed));
      if (op == 0) {
        // the word push : the top word lands at sp .
        if (!room)
          continue;
        const uintlen_t v = uintlen_t(g_div.mod(rng(), 1000, seed));
        stack.push(v);
        mem[sp++] = v;
      } else if (op == 1) {
        // the word pop : LIFO , the top word returns . the discipline
        // guard : a pop at sp == bp would eat the frame 's SAVED
        // base word and drive sp below bp ( the caller contract --
        // rename_ssa 's raw word pops never go below the frame base ,
        // the wrap would poison every later face ) .
        if (sp == bp)
          continue;
        const uintlen_t want = mem[sp - 1];
        if (stack.pop() != want)
          fail("word-stack-pop", seed);
        --sp;
      } else if (op == 2) {
        // the frame push : the old bp is stored as a word , the new
        // base is the old top , the object words are reserved and
        // the reference write lands in the ARENA ( rename_ssa 's
        // push_block_frame : f.child_idx = -1 through the bound
        // reference ) .
        if (room < 1 + frame_words)
          continue;
        mem[sp] = bp; // the saved base word
        sp++;
        bp = sp;           // the new base
        sp += frame_words; // the reserved object words
        auto f = stack.template push_frame_object<frame_ref_t>();
        const uintlen_t v = uintlen_t(g_div.mod(rng(), 64, seed));
        f.child_idx = v; // the write through the reference
        mem[bp] = v;     // the model mirror
        if (arena[bp] != v)
          fail("word-stack-frame-object", seed);
      } else if (op == 3) {
        // the frame pop : the unwind restores the saved base , the
        // frame 's words die ( rename_ssa 's pop_frame ) .
        if (bp == 0)
          continue;
        const uintlen_t saved = mem[bp - 1];
        stack.pop_frame();
        sp = bp - 1;
        bp = saved;
      } else if (op == 4) {
        // the payload push : push_object binds the new slot , the
        // write through the references lands in the ARENA ( the
        // push_def discipline ) , the sp mirror advances .
        if (room < write_words)
          continue;
        const uintlen_t slot = sp;
        auto def = stack.template push_object<write_ref_t>();
        sp += write_words;
        const uintlen_t var = uintlen_t(g_div.mod(rng(), 64, seed));
        const uintlen_t src = uintlen_t(g_div.mod(rng(), 64, seed));
        def.variable_index = var; // the write through the reference
        def.source_index = src;
        mem[slot] = var; // the model mirror
        mem[slot + 1] = src;
        if (arena[slot] != var || arena[slot + 1] != src)
          fail("word-stack-push-object", seed);
      } else if (op == 5) {
        // the payload pop : pop_object binds the popped words , the
        // values read back are the ones stored ( the pop_def
        // discipline ) , the sp mirror rewinds .
        if (sp - bp < write_words)
          continue;
        sp -= write_words;
        write_ref_t def = stack.template pop_object<write_ref_t>();
        if (def.variable_index != mem[sp] || def.source_index != mem[sp + 1])
          fail("word-stack-pop-object", seed);
      } else if (op == 6) {
        // the reads : word ( absolute ) and frame_word ( frame
        // relative ) against the mirror .
        if (!sp)
          continue;
        const uintlen_t a = uintlen_t(g_div.mod(rng(), words, seed));
        if (stack.word(a) != mem[a])
          fail("word-stack-word", seed);
        if (sp > bp) {
          const uintlen_t fi = uintlen_t(g_div.mod(rng(), sp - bp, seed));
          if (stack.frame_word(fi) != mem[bp + fi])
            fail("word-stack-frame-word", seed);
        }
      } else {
        // the drain : remain_frame_size is the kernel 's face for
        // the pop_def loop ( rename_ssa unwinds its def log with
        // it ) -- checked against the model arithmetic in its safe
        // domain ( frame_size >= the object 's words , the consumer
        // never calls it smaller ) .
        if (bp == 0 || sp - bp < write_words)
          continue;
        if (stack.template remain_frame_size<write_ref_t>() !=
            sp - bp - write_words)
          fail("word-stack-remain", seed);
        while (sp - bp >= write_words) {
          sp -= write_words;
          write_ref_t def = stack.template pop_object<write_ref_t>();
          if (def.variable_index != mem[sp] || def.source_index != mem[sp + 1])
            fail("word-stack-drain", seed);
        }
      }
      check_face();
    }
    // the unwind : every frame pops , the pre frame words drain with
    // pop ( ) , the arena holds the mirror EXACTLY ( the untouched
    // sentinels never moved ) .
    while (bp != 0) {
      const uintlen_t saved = mem[bp - 1];
      stack.pop_frame();
      sp = bp - 1;
      bp = saved;
      check_face();
    }
    while (sp) {
      const uintlen_t want = mem[sp - 1];
      if (stack.pop() != want)
        fail("word-stack-drain-pop", seed);
      --sp;
      check_face();
    }
    if (stack.has_data() || stack.has_frame())
      fail("word-stack-drain-tail", seed);
    for (uintlen_t w = 0; w < words; ++w)
      if (arena[w] != mem[w])
        fail("word-stack-arena", seed);
    g_checks++;
  }
} // namespace graph_fuzz_detail_ns

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_base_s58_base_kernels(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s58_base_kernels",
      [](fn::fuzz_state_t &st) { fn::s58_base_kernels(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
