/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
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
#ifndef MJZ_TUI_AGENT_F_cipherrings_FILE_
#define MJZ_TUI_AGENT_F_cipherrings_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../byte_str/hash_bytes.hpp"
#include "../../../../../byte_str/views.hpp"
#include "../../../../../uintN.hpp"
#include "../../../../scc_analysis.hpp"
#include "../../../../scc_components.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using bstr_ns::litteral_ns::operator""_view;
using mjz::bstr_ns::format_ns::format;
using view64_t = mjz::bstr_ns::basic_string_view_t<version_t{}>;
using u128 = uintN_t<version_t{}, 128>;
using u256 = uintN_t<version_t{}, 256>;

namespace cipherrings_ns {

inline const std::string &corpus() {
  static const std::string c = "abab cdedc keke";
  return c;
}

inline std::vector<std::string> corpus_tokens() {
  static const std::vector<std::string> t = {"abab", " ", "cdedc", " ", "keke"};
  return t;
}

inline const std::vector<std::vector<uintlen_t>> &bigram_rows() {
  static const std::vector<std::vector<uintlen_t>> rows = [] {
    std::vector<std::vector<uintlen_t>> r(26);
    r[0] = {1};
    r[1] = {0};
    r[2] = {3};
    r[3] = {4, 2};
    r[4] = {3, 10};
    r[10] = {4};
    return r;
  }();
  return rows;
}

struct scc_pack_t {
  traversal_result_t<> sccs{};
  std::vector<uintlen_t> map{};
  uintlen_t arcs_total{};
  scc_pack_t() {
    traversal_result_t<> g = make_basic_forest(bigram_rows());
    auto [forest, ids] = calculate_strongly_connected_components_with_index(g);
    sccs = forest;
    map = ids;
    arcs_total = g.edge_count();
  }
};

struct num_facts_t {
  uintlen_t total{}, failed{};
  void check(const std::string &desc, bool ok) {
    std::printf("%s ... %s\n", desc.c_str(), ok ? "PASS" : "FAIL");
    total++;
    failed += !ok;
  }
};

inline uint64_t ring_lcg(uint64_t &state) {
  state += 0x9e3779b97f4a7c15ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

inline std::string fmt_str(const auto &f) {
  return std::string(f.data(), f.length());
}

inline view64_t sv(const std::string &s) {
  return view64_t{s.data(), s.size()};
}

inline void pad80(std::string &line) {
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
}

inline void emit(std::vector<std::string> &lines, const std::string &text) {
  std::string line = text;
  pad80(line);
  lines.push_back(std::move(line));
}

inline u128 poly_hash(const std::string &s) {
  static const u128 P = (u128{1} << 127) - u128{1};
  u128 h{};
  for (char c : s) {
    h *= u128{256};
    h += u128{uint64_t(uint8_t(c))};
    h %= P;
  }
  return h;
}

inline u128 poly_roll(u128 h, char out, char in) {
  const u128 P = (u128{1} << 127) - u128{1};
  u256 t = u256{h} * u256{256} + u256{uint64_t(uint8_t(in))};
  t += u256{P - u128{uint64_t(uint8_t(out))}} * u256{256} * u256{256};
  return u128(t % u256{P});
}

inline u128 poly_modulus() { return (u128{1} << 127) - u128{1}; }

inline u256 ring_modulus256() { return ~u256{} - u256{188}; }

inline u256 ledger_fold(const std::string &s) {
  const u256 P = ring_modulus256();
  u256 h{};
  for (char c : s) {
    h *= u256{131};
    h += u256{uint64_t(uint8_t(c))};
    h %= P;
  }
  return h;
}

inline u256 ledger_pow(uintlen_t len) {
  const u256 P = ring_modulus256();
  u256 p{1};
  for (uintlen_t i{}; i < len; ++i) {
    p *= u256{131};
    p %= P;
  }
  return p;
}

inline u256 ledger_combine(u256 h1, uintlen_t len2, u256 h2) {
  const u256 P = ring_modulus256();
  h1 *= ledger_pow(len2);
  h1 += h2;
  h1 %= P;
  return h1;
}

inline std::string to_dec(const u256 &v) {
  char buf[100]{};
  uintlen_t n = v.to_ascii(buf, 99);
  return std::string(buf, n);
}

inline std::string to_dec(const u128 &v) {
  char buf[100]{};
  uintlen_t n = v.to_ascii(buf, 99);
  return std::string(buf, n);
}

inline std::string caesar(const std::string &s, uintlen_t shift) {
  std::string r{};
  for (char c : s) {
    if (c >= 'a' && c <= 'z')
      r += char('a' + (c - 'a' + int(shift)) % 26);
    else
      r += c;
  }
  return r;
}

inline std::string vignere(const std::string &s, bool enc) {
  hash64_phi_engine_t<version_t{}> pe{};
  pe.seed(0x5eed0000ULL);
  std::array<uintlen_t, 4> ks{};
  for (uintlen_t i{}; i < 4; ++i) {
    pe.feed(0x9e3779b97f4a7c15ULL + i);
    ks[i] = uintlen_t(pe.get() % 26);
  }
  std::string r{};
  uintlen_t i{};
  for (char c : s) {
    if (c >= 'a' && c <= 'z') {
      uintlen_t k = uintlen_t(ks[i % 4]);
      uintlen_t d = enc ? k : (26 - k) % 26;
      r += char('a' + (c - 'a' + int(d)) % 26);
      i++;
    } else
      r += c;
  }
  return r;
}

} // namespace cipherrings_ns

inline int run_cipherrings() {
  using namespace cipherrings_ns;
  std::printf("=== agent_f project 3: cipherrings (SCC rings + uintN 128/256 "
              "ledgers) ===\n");
  num_facts_t facts{};
  const std::string &text = corpus();
  const scc_pack_t pack{};

  {
    uintlen_t letters{};
    uintlen_t words{};
    for (char c : text) {
      letters += (c >= 'a' && c <= 'z');
      words += (c == ' ');
    }
    facts.check("rings: intercepted corpus is 15 chars, 13 letters, 3 words",
                text.size() == 15 && letters == 13 && words == 2);
  }
  {
    std::vector<uintlen_t> census(26, 0);
    for (char c : text)
      if (c >= 'a' && c <= 'z')
        census[size_t(c - 'a')]++;
    facts.check("rings: letter census pins to a2 b2 c2 d2 e3 k2",
                census[0] == 2 && census[1] == 2 && census[2] == 2 &&
                    census[3] == 2 && census[4] == 3 && census[10] == 2 &&
                    census[5] + census[6] + census[7] + census[8] + census[9] ==
                        0);
  }
  facts.check("rings: the bigram graph carries exactly 8 unique arcs",
              pack.arcs_total == 8);

  facts.check("rings: the SCC partition cuts the alphabet into 22 rings",
              pack.sccs.node_count() == 22);
  {
    auto r0 = pack.sccs.get_row_of(0);
    std::vector<uintlen_t> row0(r0.begin(), r0.end());
    facts.check("rings: ring 0 is {a,b} exactly",
                row0 == std::vector<uintlen_t>({0, 1}));
    auto r1 = pack.sccs.get_row_of(1);
    std::vector<uintlen_t> row1(r1.begin(), r1.end());
    facts.check("rings: ring 1 is {c,d,e,k} exactly",
                row1 == std::vector<uintlen_t>({2, 3, 4, 10}));
  }
  facts.check("rings: the map agrees: a==b, c==d==e==k, but a!=c",
              pack.map[0] == pack.map[1] && pack.map[2] == pack.map[3] &&
                  pack.map[3] == pack.map[4] && pack.map[4] == pack.map[10] &&
                  pack.map[0] != pack.map[2]);
  {
    uintlen_t singles{}, members{};
    for (uintlen_t c{}; c < pack.sccs.node_count(); ++c) {
      uintlen_t sz = uintlen_t(pack.sccs.get_row_of(c).size());
      singles += (sz == 1);
      members += sz;
    }
    facts.check("rings: 20 loner letters sit in singleton rings",
                singles == 20 && pack.sccs.node_count() == 22);
    facts.check("rings: all 26 letters land in exactly one ring (26 slots)",
                members == 26);
  }
  {
    traversal_result_t<> g = make_basic_forest(bigram_rows());
    auto an = calculate_strongly_connected_components_canon_analysis(g);
    uintlen_t cyclic{};
    for (bool b : an.scc_has_cycle)
      cyclic += b;
    facts.check("rings: 0 crossing arcs -- bigram traffic never leaves its "
                "ring",
                an.dag_of_sccs.edge_count() == 0);
    facts.check("rings: exactly 2 rings carry the cycle bit", cyclic == 2);
    const scc_pack_t again{};
    facts.check("rings: a second kernel run reproduces the partition exactly",
                again.sccs.edges == pack.sccs.edges &&
                    again.sccs.nodes_index == pack.sccs.nodes_index);
  }

  {
    facts.check("rings: poly('ab') = 24930 (base 256 mod 2^127-1, by hand)",
                poly_hash("ab") == u128{24930});
    facts.check("rings: poly('cd') = 25444 and poly('ke') = 27493",
                poly_hash("cd") == u128{25444} &&
                    poly_hash("ke") == u128{27493});
    facts.check("rings: poly('abab') = 1633837410",
                poly_hash("abab") == u128{uint64_t(1633837410ULL)});
    u128 rolled = poly_roll(poly_hash("ab"), 'a', 'a');
    facts.check("rings: rolling 'a' out and 'a' in turns 'ab' into 'ba' "
                "(25185)",
                rolled == u128{25185} && rolled == poly_hash("ba"));
    uintlen_t windows{}, roll_ok{};
    for (const auto &tok : {"abab", "cdedc", "keke"}) {
      const std::string word = tok;
      u128 h = poly_hash(word.substr(0, 2));
      roll_ok += (h == poly_hash(word.substr(0, 2)));
      windows++;
      for (uintlen_t p = 1; p + 1 < word.size(); ++p) {
        h = poly_roll(h, word[p - 1], word[p + 1]);
        roll_ok += (h == poly_hash(word.substr(p, 2)));
        windows++;
      }
    }
    facts.check("rings: rolling == fresh on all 10 word windows",
                windows == 10 && roll_ok == 10);
  }

  {
    const u256 P = ring_modulus256();
    facts.check("rings: P256 = 2^256-189 shows low word ffffffffffffff43",
                P.nth_word(0) == 0xFFFFFFFFFFFFFF43ULL);
    u256 x{P};
    x += u256{5};
    x %= P;
    u128 P128 = poly_modulus();
    u128 y{P128};
    y += u128{2};
    y %= P128;
    facts.check("rings: (P256+5) mod P256 = 5 and (P128+2) mod P128 = 2",
                x == u256{5} && y == u128{2});
    facts.check("rings: base-131 ledger pins to 4284811620484353350914900835"
                "8019",
                to_dec(ledger_fold(text)) ==
                    "42848116204843533509149008358019");
    u256 combined{};
    bool first = true;
    for (const auto &tok : corpus_tokens()) {
      u256 h = ledger_fold(tok);
      if (first) {
        combined = h;
        first = false;
      } else {
        combined = ledger_combine(combined, uintlen_t(tok.size()), h);
      }
    }
    facts.check("rings: word-combined ledger == direct ledger (256-bit "
                "associativity)",
                combined == ledger_fold(text));
    u128 fold128{};
    const u128 P1 = poly_modulus();
    for (char c : text) {
      fold128 *= u128{256};
      fold128 += u128{uint64_t(uint8_t(c))};
      fold128 %= P1;
    }
    facts.check("rings: 128-bit fold pins to "
                "505648186919485982291521369167719269",
                to_dec(fold128) == "505648186919485982291521369167719269");
  }

  {
    facts.check("rings: Caesar +3 maps the corpus to 'dede fghgf nhnh' (z "
                "wraps to c)",
                caesar(text, 3) == "dede fghgf nhnh" && caesar("z", 3) == "c" &&
                    caesar("a", 3) == "d");
    facts.check("rings: Caesar -3 restores the corpus byte for byte",
                caesar(caesar(text, 3), 23) == text);
    facts.check("rings: Vigenere keystream roundtrip restores the corpus",
                vignere(vignere(text, true), false) == text &&
                    vignere(text, true) != text);
    hash64_phi_engine_t<version_t{}> pe1{};
    pe1.seed(0x123456789abcdefULL);
    pe1.feed(0x0f0e0d0c0b0a0908ULL);
    hash64_phi_engine_t<version_t{}> pe2{};
    pe2.seed(0x123456789abcdefULL);
    pe2.feed(0x0f0e0d0c0b0a0908ULL);
    facts.check("rings: phi engine digest pins to 7fdfee2046990905 twice",
                pe1.get() == 0x7fdfee2046990905ULL && pe1.get() == pe2.get());
  }
  facts.check("rings: format {:x} renders 27493 as 6b65 (the ke hash)",
              fmt_str(format("{:x}"_view, 27493)) == "6b65");
  facts.check("rings: format {:>15} right-aligns the ledger block",
              fmt_str(format("{:>15}"_view, "24930"_view)) ==
                  "          24930");

  std::printf("cipherrings: %u facts, %u failed\n", unsigned(facts.total),
              unsigned(facts.failed));

  uintlen_t checks{}, fails{};
  uint64_t lcg = 0x9e3779b97f4a7c15ULL;
  const u128 P1 = poly_modulus();
  const u256 P256 = ring_modulus256();
  for (uintlen_t iter{}; iter < 140; ++iter) {
    uintlen_t len = 3 + uintlen_t(ring_lcg(lcg) % 10);
    std::string s{};
    for (uintlen_t i{}; i < len; ++i)
      s += char('a' + int(ring_lcg(lcg) % 6));
    u128 brute{};
    for (char c : s) {
      brute *= u128{256};
      brute += u128{uint64_t(uint8_t(c))};
      brute %= P1;
    }
    checks++;
    fails += !(poly_hash(s) == brute);
    if (len >= 2) {
      u128 h = poly_hash(s.substr(0, 2));
      bool ok = true;
      for (uintlen_t p = 1; p + 1 < len; ++p) {
        h = poly_roll(h, s[p - 1], s[p + 1]);
        ok = ok && h == poly_hash(s.substr(p, 2));
      }
      checks++;
      fails += !ok;
    }
    checks++;
    {
      uintlen_t sh = uintlen_t(ring_lcg(lcg) % 25) + 1;
      fails += !(caesar(caesar(s, sh), uintlen_t((26 - sh) % 26)) == s);
    }
    u256 led{};
    for (char c : s) {
      led *= u256{131};
      led += u256{uint64_t(uint8_t(c))};
      led %= P256;
    }
    u256 tail = ledger_fold(s.substr(1));
    u256 head = ledger_fold(s.substr(0, 1));
    checks++;
    fails += !(ledger_combine(head, uintlen_t(s.size() - 1), tail) == led);
    uintlen_t n = 3 + uintlen_t(ring_lcg(lcg) % 5);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t i{}; i < n; ++i)
      for (uintlen_t j{}; j < n; ++j)
        if (ring_lcg(lcg) % 4 == 0)
          rows[i].push_back(j);
    traversal_result_t<> g = make_basic_forest(rows);
    auto [forest, ids] = calculate_strongly_connected_components_with_index(g);
    std::vector<uintlen_t> seen(n, uintlen_t(-1));
    uintlen_t comps{};
    std::vector<std::vector<uintlen_t>> reach(n, std::vector<uintlen_t>(n, 0));
    for (uintlen_t v{}; v < n; ++v) {
      std::vector<uintlen_t> stack{v};
      reach[v][v] = 1;
      while (!stack.empty()) {
        uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t t : g.get_row_of(u))
          if (!reach[v][t]) {
            reach[v][t] = 1;
            stack.push_back(t);
          }
      }
    }
    for (uintlen_t v{}; v < n; ++v) {
      if (seen[v] != uintlen_t(-1))
        continue;
      for (uintlen_t w = v; w < n; ++w)
        if (reach[v][w] && reach[w][v])
          seen[w] = comps;
      comps++;
    }
    bool same = forest.node_count() == comps;
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v{}; v < n; ++v)
        same = same && ((ids[u] == ids[v]) == (reach[u][v] && reach[v][u]));
    uintlen_t members{};
    for (uintlen_t c{}; c < forest.node_count(); ++c)
      members += uintlen_t(forest.get_row_of(c).size());
    checks++;
    fails += !(same && members == n);
  }
  std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(facts.failed + fails);
}

inline void tui_cipherrings_frame(uintlen_t frame, std::string &out) {
  using namespace cipherrings_ns;
  frame = frame < 12 ? frame : 11;
  const scc_pack_t pack{};
  const std::string &text = corpus();
  std::vector<std::string> lines{};
  lines.reserve(24);
  emit(lines, std::string(80, '='));
  emit(lines,
       fmt_str(format(
           " CIPHER RINGS -- bigram SCCs + wide ledgers   frame {}/12"_view,
           frame)));
  emit(lines, " faces: graph/scc_components.hpp + uintN.hpp (128/256-bit) + "
              "hash_bytes");
  emit(lines, std::string(80, '-'));
  if (frame == 0) {
    emit(lines, " intercepted traffic:");
    emit(lines, "");
    emit(lines, fmt_str(format("     \"{}\""_view, sv(text))));
    emit(lines, "");
    emit(lines, " 15 chars, 13 letters, 3 words.");
    emit(lines, " every letter pair inside a word is a bigram arc;");
    emit(lines, " repeated pairs collapse to one arc.");
    emit(lines, "");
    emit(lines, " question: which letters form secret rings?");
  } else if (frame == 1) {
    emit(lines, " letter census:");
    emit(lines, "");
    std::vector<uintlen_t> census(26, 0);
    for (char c : text)
      if (c >= 'a' && c <= 'z')
        census[size_t(c - 'a')]++;
    for (uintlen_t i{}; i < 26; ++i)
      if (census[i])
        emit(lines, fmt_str(format("   {} : {}{}"_view, char('a' + int(i)),
                                   sv(std::string(census[i], '#')),
                                   sv(std::to_string(census[i])))));
  } else if (frame == 2) {
    emit(lines, " the bigram graph (8 arcs, deduped):");
    emit(lines, "");
    emit(lines, "   a --> b      b --> a");
    emit(lines, "   c --> d      d --> c");
    emit(lines, "   d --> e      e --> d");
    emit(lines, "   k --> e      e --> k");
    emit(lines, "");
    emit(lines, " 26 letter nodes total; 20 letters stay silent.");
  } else if (frame == 3) {
    emit(lines, " Tarjan walks the arcs (iterative, entry order a..z):");
    emit(lines, "");
    emit(lines, "   a explores b, b points back at a --> ring pops first");
    emit(lines, "   c explores d, e, k; the chain closes at c --> ring 2");
    emit(lines, "");
    emit(lines, fmt_str(format(" SCC rows: {}   members: {}"_view,
                               pack.sccs.node_count(), uintlen_t(26))));
    emit(lines, " rows come out in reverse topological partial order;");
    emit(lines, " every letter lands in exactly one row.");
  } else if (frame == 4) {
    emit(lines, " the partition:");
    emit(lines, "");
    auto r0 = pack.sccs.get_row_of(0);
    auto r1 = pack.sccs.get_row_of(1);
    std::string ring0{}, ring1{};
    for (uintlen_t m : r0)
      ring0 += char('a' + int(m));
    for (uintlen_t m : r1)
      ring1 += char('a' + int(m));
    emit(lines,
         fmt_str(format("   ring 0 : {}   (abab loop)"_view, sv(ring0))));
    emit(lines, fmt_str(format("   ring 1 : {}   (cdedc + keke loop)"_view,
                               sv(ring1))));
    emit(lines, "   rings 2..21 : single letters (20 loners)");
    emit(lines, "");
    emit(lines, " inside a ring every letter reaches every other;");
    emit(lines, " that is exactly strong connectivity.");
  } else if (frame == 5) {
    emit(lines, " the condensation is empty (canon analysis):");
    emit(lines, "");
    emit(lines, "   crossing arcs out of the rings: 0");
    emit(lines, "   rings carrying the cycle bit:    2");
    emit(lines, "");
    emit(lines, " the bigram traffic never leaves its rings --");
    emit(lines, " the ciphertext's structure is its own prison.");
  } else if (frame == 6) {
    emit(lines, " now the 128-bit polynomial ledger (base 256, mod 2^127-1):");
    emit(lines, "");
    emit(lines, "   poly('ab')  = 256*97 + 98            = 24930");
    emit(lines, "   poly('cd')  = 256*99 + 100           = 25444");
    emit(lines, "   poly('ke')  = 256*107 + 101          = 27493");
    emit(lines, "   poly('ba')  = 256*98 + 97            = 25213");
    emit(lines, "");
    emit(lines,
         fmt_str(format(" poly('abab') = {}  (four letters, no wrap)"_view,
                        sv(to_dec(poly_hash("abab"))))));
    emit(lines, " uintN_t<128> does the multiply-add-mod in exact "
                "arithmetic.");
  } else if (frame == 7) {
    emit(lines, " rolling the window (drop 'a', take 'a'):");
    emit(lines, "");
    emit(lines, "   h('ab') = 24930");
    emit(lines, "   h_next  = (24930 - 97*256)*256 + 97   = 25185");
    emit(lines, "   = poly('ba')  -- the slide is exact, no recompute.");
    emit(lines, "");
    emit(lines, " the borrow-safe intermediate rides uintN_t<256>:");
    emit(lines, " 128-bit storage, 256-bit headroom, one modulus each.");
    emit(lines, "");
    emit(lines, " all 10 windows: rolling == fresh, 0 mismatches.");
  } else if (frame == 8) {
    emit(lines, " the 256-bit ledger (base 131, mod 2^256-189):");
    emit(lines, "");
    emit(lines, fmt_str(format("   direct fold  : {}"_view,
                               sv(to_dec(ledger_fold(text))))));
    emit(lines, "   low word of P256: ffffffffffffff43");
    emit(lines, "");
    emit(lines, "   (P256 + 5) mod P256 = 5 -- the modulus behaves.");
    emit(lines, "");
    emit(lines, " word-combining the five tokens reproduces the fold");
    emit(lines, " bit for bit: 256-bit associativity, checked.");
  } else if (frame == 9) {
    emit(lines, " Caesar ring-shift by 3:");
    emit(lines, "");
    emit(lines, fmt_str(format("   plain  : {}"_view, sv(text))));
    emit(lines, fmt_str(format("   +3     : {}"_view, sv(caesar(text, 3)))));
    emit(lines, "   wrap   : 'z' + 3 -> 'c' (the alphabet is a ring too)");
    emit(lines, "");
    emit(lines, "   -3 recovers the plain text exactly.");
    emit(lines, "");
    emit(lines, " the ring in the letters and the rings in the graph are");
    emit(lines, " the same word: cycles.");
  } else if (frame == 10) {
    emit(lines, " the keyed stream (phi engine digest):");
    emit(lines, "");
    emit(lines, "   seed 0x123456789abcdef, feed 0x0f0e0d0c0b0a0908");
    emit(lines, "   digest: 7fdfee2046990905");
    emit(lines, "");
    emit(lines, "   vigenere(corpus) != corpus");
    emit(lines, "   vigenere(vigenere(corpus)) == corpus  (roundtrip)");
    emit(lines, "");
    emit(lines, " 128-bit folds pin to "
                "505648186919485982291521369167719269;");
    emit(lines, " every pinned value is a deterministic receipt.");
  } else {
    emit(lines, " credits:");
    emit(lines, "");
    emit(lines, "   graph face : calculate_strongly_connected_components_"
                "with_index");
    emit(lines, "               + canon_analysis (condensation, cycle "
                "bits)");
    emit(lines, "   num faces  : uintN_t<128> polynomial ring arithmetic");
    emit(lines, "               uintN_t<256> ledgers mod 2^256-189");
    emit(lines, "               hash64_phi_engine keystream + format "
                "renderer");
    emit(lines, "");
    emit(lines, "   the SCC partition is the cipher's ring key;");
    emit(lines, "   the ledgers are its checksums.");
  }
  while (lines.size() < 21)
    emit(lines, "");
  emit(lines,
       fmt_str(format(" [{}{}] rings {}"_view, sv(std::string(frame + 1, '#')),
                      sv(std::string(11 - frame, '.')), frame)));
  emit(lines, std::string(80, '='));
  emit(lines, " agent_f | strings+text as graphs | project 3/4: cipherrings");
  lines.resize(24);
  out.clear();
  for (uintlen_t i{}; i < lines.size(); ++i) {
    pad80(lines[i]);
    out += lines[i];
    if (i + 1 < lines.size())
      out += '\n';
  }
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_comp_agent_f_usage_cipherrings(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_cipherrings();
}
} // namespace mjz::graph_ns::test_ns

#endif
