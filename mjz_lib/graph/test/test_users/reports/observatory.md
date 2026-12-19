TASK ID: other-round-numerics

# observatory — a telescope drive controller over `uintN.hpp` + `uintdyn.hpp` + `mjz_uintconv.hpp` + `maths.hpp`

An honest first-time-user report (a continuation: the usage file itself was written by an
earlier session of this same task and left fully passing; this session re-read all four
headers end-to-end, re-derived every pinned number on paper, re-verified every derivation
against independent oracles, fixed one comment slip of mine, rebuilt on both compilers and
the sanitizers, and wrote this report). Deliverable:
`mjz_lib/test_users/usage_observatory.hpp` — a mount controller tracking local sidereal
time in a 128-bit microarcsecond counter, microstepping two worm axes by exact division
through the odd prime 1297, packing/unpacking star coordinates hexagesimally, keeping
variable-length log counters, and clamping/interpolating guide corrections —
**57/57 checks PASS, 0 FAIL, zero warnings on g++ 14.2 and clang 19.1.7, clean under
`-fsanitize=address,undefined`, exit 0.** Two genuine library bugs were pinned (not fixed —
semantic, not compile-breaking): the constexpr trig series of `mjz_sin`/`mjz_cos` disagree
with their own runtime path.

## 1. what I read (fully)

- `mjz_lib/uintN.hpp` (1635 lines) — the fixed-width big integers: word array (low→high
  ctor), `add/minus/negate` with carry semantics, `to_modulo_ret_devide` long division,
  `operator_devide_up` ceiling division, schoolbook/Karatsuba multiply, the bit/log faces,
  `rotr/rotl`, `byteswap/bitswap`, the `*_endian_bitcast` family, `pow<n>`, the
  `to_ascii`/`unchecked_from_ascii` faces, the `division_magic_t` /
  `calculate_division_magic_bit_plan` / `make_division_magic` machinery, the
  `vectorizable_conv_base_impl_t` SWAR base-10^8 converters, and the
  `conert_extended_uint_to_base10p8_u64` recursion.
- `mjz_lib/uintdyn.hpp` (1516 lines) — the span-backed dynamic-width integers: const/non-
  const span views, `operator_modulo_and_devide` (the restrict-span quotient+remainder
  face with its `cut_off` flag), `operator_mul`/`operator_muladd` (the Karatsuba machine
  with explicit stack frames in the scratch), `operator_muleq`, the deleted `%= /= *=`
  with deprecation macros, `to_rotl/to_rotr/to_byteswap/to_bitswap`, `set_bit_patch`/
  `find_bit_patch`, `pow10_dyn_uint_u64`, and the frame push/pop
  `conert_extended_dyn_uint_to_base10p8_u64_t` + `to_ascii_impl_` /
  `unchecked_from_ascii_impl_` (the 16-digit-chunk decimal parser).
- `mjz_lib/mjz_uintconv.hpp` (2997 lines — ~1100 of them the author's generated
  inverse-of-10 tables and generator transcripts) — `int_to_dec` / `int_to_dec_unchecked`
  / `int_to_dec_par`, `dec_width`/`signed_dec_width` with the assume-hint ladders, the
  `uint_to_dec_*` family (aligned/branchless/branching/semi-parallel), the
  division-magic-derived fixed-width digit extractors, `simd_8digit_conv_u64`, and the
  self-contained `fallback_u128_type_t_`.
- `mjz_lib/maths.hpp` (915 lines) — `exclusive_math_helper_t_` (`divide_modulo`,
  `signed_divide_modulo` truncating toward zero), `big_float_t` (62-bit coefficient +
  exponent; `float_from_i`/`float_from`/`float_from_big`, `to_float`, exact-rational
  `+ - * /` over optionals AND plain values, `normalize`, `to_integral_and_fraction`,
  `to_log_and_coeffient`), `power2_helper_t` (`get_log2`/`get_pow2`), `log_base_e`,
  `pow_base_e`, `mjz_sqrt`, `PI_num_`, `mjz_sin`/`mjz_cos`.
- Context (already-tested corner, read and NOT duplicated): `graph/test/div_magic_test.hpp`
  (226 lines), `graph/test/graph_fuzz/uint/s13_wide_division.hpp` (64 lines) +
  `fuzz_common.hpp`'s `fuzz_wide_division`/`div_magic_fuzzer_t` (the actual bodies),
  `graph/test/graph_fuzz/uint/s24_fixed_dynamic_width.hpp` (409 lines).
- Shape references: `graph/test/graph_users/usage_registers.hpp` and
  `graph/test/graph_users/reports/registers.md`; sibling voice checks:
  `test_users/reports/patchbay.md`.
- Also consulted: `versions.hpp` (`version_t`, `uintlen_t`, endianness),
  `memories.hpp` `byteswap`/`bitswap` free functions (to confirm the lib fixes below),
  `graph/test/instantiate_check.hpp` (compile-only smoke of the family).

## 2. the API surface (faces + one-line semantics)

| face | one-line semantics |
|---|---|
| `uintN_t<v, n_bits>` | fixed 64·k-bit unsigned; words low→high; explicit from smaller widths (truncating), integral ctors |
| `add(amount, carry=false)→bool` | `*this += amount + carry` mod 2^n; returns the CARRY-OUT |
| `minus(amount, carry=false)→bool` | `*this = *this - amount + carry` mod 2^n; returns the ADD-carry of `a + ~b + 1`, i.e. **`a >= b`** (NOT a borrow flag) |
| `negate()` / `operator-()` | two's complement, wraps `-(0)==0` |
| `to_modulo_ret_devide(rhs)` | restoring long division; `*this` becomes the REMAINDER, returns the quotient (so `/=` keeps the quotient, `%=` keeps the remainder) |
| `operator_assign_devide_up` / `operator_devide_up` | ceiling division: `q + (r != 0)` |
| `operator_mul_ret` | double-width multiply (schoolbook ≤4 words, Karatsuba above) |
| `operator*=(uint64_t)` | scalar multiply with a 128-bit carry chain (O(words)) |
| `pow<n>()` | exponentiation by squaring on widening types |
| bit/log faces | `bit_width`, `countl/one/zero`, `popcount(offset,count)`, `has_single_bit`, `floor_log2/ceil_log2` as **optionals** (empty for 0) |
| `rotr(intlen_t)/rotl` | negative counts rotate the other way |
| `byteswap()/bitswap()` | full 16-byte byte-mirror / bit-mirror of the value |
| `native/other/little/big_endian_bitcast` | endian-named byte-array views (the wire format) |
| `to_ascii(char*, len)` | decimal ascii, returns length; 0 if cap too small; ≤64-bit goes through `int_to_dec`, wider through the base-10^8 recursion |
| `unchecked_from_ascii(span, radix=10)` | decimal (16-digit chunks) or power-of-two radix parse; NO validation |
| `make_division_magic<v,n>(max_value_, devisor_, reduce_, modulos_percition_, two_shifts_)` | the reciprocal-magic constant bundle; `quotient_of`, `quotient_and_remainder_of` member helpers; `get_devide_inverse_and_shift` / `get_devision_by_mul_rs_shift_and_bit_count` legacy views |
| `uint_dyn_t<v, is_const>` | non-owning span view; const spans are read-only operands |
| `uint_dyn_t::operator_modulo_and_devide(q, m, d)` | static restrict-span division; returns `{success, cut_off}`; `cut_off=true` = quotient buffer too narrow (partial q, exact m) |
| `uint_dyn_t::operator_mul` / `operator_muladd` / `operator_muleq` | scratch-driven schoolbook / Karatsuba multiplies (`*=`,`/=`,`%=` on uintdyn are `=delete` with deprecation reasons) |
| `uint_dyn_t::to_ascii(scratch)` | decimal ascii; the scratch doubles as output + temp; size contract = `stack_shrinked_ceil_size_for_ascii()` = `(bw>>3)+(bw>>4)` words |
| `uint_dyn_t::to_byteswap/to_bitswap/to_rotl/to_rotr` | in-place span mutations |
| `int_to_dec(buf, cap, integral)` | signed/unsigned → decimal; returns chars written, **0 (no write) if cap < needed**; `int_to_dec_unchecked<size_v>` skips the cap check, `size_v` must cover T's max width |
| `exclusive_math_helper_t_::divide_modulo/signed_divide_modulo` | u64 q+r pair; signed version truncates toward zero (rem sign follows dividend) |
| `big_float_t` | exact rational float (int64 coefficient, int64 exponent); `float_from_i`, `to_float<T>()→optional`, exact `+ - * / < ==`, `to_integral_and_fraction` (truncates toward zero; fraction keeps the sign) |
| `log_base_e / pow_base_e / mjz_sqrt / mjz_sin / mjz_cos` | `MJZ_IFN_CONSTEVAL`-split: runtime delegates to `std::log/exp/sqrt/sin/cos`; consteval uses the hand-rolled series — **the two disagree, see §4** |

## 3. the hand-derivation table (fact | expected | got | verdict)

Every expected value was on paper before the first run (the header comment of the usage
file holds the full derivations H1–H13); this session re-derived each row again and
cross-checked with `unsigned __int128` long arithmetic, digit-loop oracles, and a plain
python pass. 57 runtime checks + 18 static_asserts; representative rows:

| fact | expected (paper) | got | verdict |
|---|---|---|---|
| C128 = 2^64 + 13_305_375_000_000_000 uas → decimal | 18_460_049_448_709_551_616 (20 chars) | `18460049448709551616`, == u128 oracle | PASS |
| parse-back "18460049448709551616" → words | {L, 1} | exact round trip | PASS |
| bit facts of C128 | bit_width 65, countl_zero 63, popcount 25 (24 in L + bit 64), countr_zero 9 (L = 13_305_375·10^9, odd × 2^9·5^9) | 65/63/25/9 | PASS |
| log facts | floor_log2 64, ceil_log2 65 (optionals engaged) | 64/65 | PASS |
| add carry-out | (2^128−1)+5 wraps to 4, return true | exactly | PASS |
| minus() wrap 0−1 | value 2^128−1, return **FALSE**; 5−3==2 returns TRUE | exactly (the H5 trap, pinned twice) | PASS |
| negate | −0 == 0; −(5) == 2^128−5 = 340282366920938463463374607431768211451 | exact | PASS |
| C128+C128, C128−2^64 | words {26_610_750_000_000_000, 2}; low word L, high 0 | == u128 oracle | PASS |
| `rotr(C128,1)` | bit 0 of C128 is 0 → plain >>1 = 2^63 + L/2 = 9_230_024_724_354_775_808; `rotl(rotr(x,1),1)==x` | exact | PASS |
| `1297.pow<2>()` | (1300−3)² = 1_690_000−7_800+9 = 1_682_209 | exact | PASS |
| `C128 *= 1297` (scalar face) | 1297·2^64 + 1297·L, vs u128 oracle | every word equal | PASS |
| C128 / 1_296_000_000_000 | 14_243_865 days rem 408_709_551_616 uas (re-mult 14_243_865·1.296e12 + rem reproduces C128) | exact, == oracle | PASS |
| clean epoch L / day | 10_266 days rem 639_000_000_000 uas; /15_000_000 = 42_600 s = 11:50:00 | exact (H9; the story was re-derived to match the pinned low word, honest note in-file) | PASS |
| 2_000_000 / 1297 | 1297·1542 = 1_999_974 → q 1542, r 26 | exact | PASS |
| ceil(1_999_975/1297) | 1542·1297+1 → ceil 1543, floor 1542 | exact | PASS |
| cap 324_000_000_000 / 1297 | 1297·249_807_247 = 323_999_999_359 → q 249_807_247, r 641 | exact | PASS |
| constrained-range magic (max=3.24e11) q+r at 2e6 and at the cap | {1542, 26}, {249_807_247, 641} | exact | PASS |
| `modulos_percition = 2^42` plan (dominant remainder precision) | same exact answers (plan widens, results identical) | exact | PASS |
| 128-bit magic member helper C128/1297 | 14_232_883_152_436_045 rem 1251, vs u128 oracle | exact | PASS |
| Vega/Sirius/Mira RA pack (D:M:S → uas) | 67_016_000_000 / 24_308_000_000 / 8_360_000_000 | exact; `to_ascii` prints the hand strings | PASS |
| |DEC| pack | 139_621_000_000 / 60_178_000_000 / 10_719_000_000; Sirius signed → "-60178" | exact | PASS |
| `int_to_dec` signed | −60178 → "-60178" (6); INT64_MIN → "-9223372036854775808" (20) | exact | PASS |
| `int_to_dec` cap contract | cap 4 for "67016" → 0, no write; cap 5 → 5 chars | exact | PASS |
| uintdyn scratch contract | 2-word span shrunk to 128 bits → (128>>3)+(128>>4) = 24 words; to_ascii prints C128's 20 digits INTO the scratch | 24 words, byte-exact string (also a static_assert) | PASS |
| uintdyn comparisons | dyn(C128) > dyn(2^64), == copy, < reversed | exactly | PASS |
| 36-digit serial parse (uintdyn `unchecked_from_ascii`) | pi·10^35 < 2^128 → exact 128-bit value, words 2–3 stay 0 | == u128 digit-loop oracle | PASS |
| uintdyn `operator_muleq` | 12_345_678_901_234_567_890 × 98_765_432_109_876 = 1_219_326_311_370_211_245_941_227_861_481_640 (110 bits; words low 18_132_799_392_879_122_600, high 66_099_811_787_815) | == u128 oracle every digit | PASS — **my paper bit-width was wrong** (I first wrote "91 bits"; the true width is 110 — comment fixed, honest note added in-file; the words and digits were right all along) |
| `operator_modulo_and_devide` cut_off | 2^100/3 with a 64-bit quotient buffer: cut_off=true, q_low = (2^64−1)/3 = 0x5555555555555555, remainder exactly 1 (2^100 ≡ 1 mod 3) | exact (also a static_assert) | PASS |
| `big_endian_bitcast` | full 16-byte reversal of the native little-endian layout | memcmp vs manual reverse | PASS |
| `byteswap(C128)` | words {bytereverse64(1), bytereverse64(L)} = {72_057_594_037_927_936, 33_348_214_166_204_160} | == loop-mirror oracle | PASS |
| `bitswap(C128)` | words {bitreverse64(1), bitreverse64(L)} = {2^63, 31_066_017_415_492_608} | == loop-mirror oracle | PASS |
| uintdyn `to_byteswap`/`to_bitswap` on {1,2} | {2^57, 2^56} / {2^62, 2^63} | exact | PASS |
| guide clamp +29/4 | 7.25 > 6.25 cap → 6.25 (exact bits) | exact | PASS |
| −13/4 | −3.25 inside ±6.25 band, no clamp | exact bits | PASS |
| `to_integral_and_fraction` | 6.25 → {6, +0.25}; −3.25 → {−3, −0.25} (truncation toward zero, signed fraction) | exact | PASS |
| deadband | |−1/4| == the 1/4 deadband → applied correction exactly 0 | exact | PASS |
| PE table self-pin | 8 hand points == oracle copy | equal | PASS |
| PE interpolation at x=260 s | −800_000 + 1_350_000·35/75 = −800_000+630_000 = **−170_000 uas** (= −0.17″, exact) | exact bits, == double oracle | PASS |
| PE knot hit x=150 | exactly −1_450_000 | exact | PASS |
| `divide_modulo(12345,60)` / `signed_divide_modulo(−12345,60)` | 205 r 45 / **−205 r −45** (truncated toward zero) | exact | PASS |
| runtime `mjz_sin(π/2)`, `mjz_sin(0.5)`, `mjz_sqrt(2)`, `log_base_e(10)` | 1.0 exactly; `std::sin(0.5)`; `std::sqrt(2)`; `std::log(10)` (the delegated runtime path) | exact bits | PASS |
| `big_float_t::float_from(0.1)` round trip | the same double bits | exact | PASS |
| **constexpr `mjz_sin(0.5)`** | paper series 0.25−0.0625/6+0.015625/120−0.00390625/5040+0.0009765625/362880 = 0.2397127… = **0.5·sin(0.5)**, not sin(0.5)=0.4794… | 0.2397127… | **LIB BUG (H13)** — pinned by static_assert, not fixed |
| **constexpr `mjz_cos(0.5)`** | 1−0.0625+0.001302083−0.0000108507+0.0000000484 = 0.9387912… = **1+0.5·(cos 0.5−1)** | 0.9387912… | **LIB BUG (H13)** — pinned by static_assert, not fixed |

Other derivation slips of mine found by the oracles during the first pass (all documented
as honest notes in the file header, all "derivation wrong, library right"): the H1 group
addition (first pass mis-aligned 3-digit groups → 18_459_804_…; correct is
18_460_049_448_709_551_616), the H3 long division (dropped a factor of 1000 twice), the
H4 microstep product (1297·1541 vs 1297·1542), the H5 borrow-flag assumption (x86-style
borrow vs the lib's carry), the H6 rotr word order, and the boot-story H9 mismatch
(10_000 days + 06:23:45 vs the pinned low word's 10_266 days + 11:50:00).

## 4. frictions + bugs (file:line each)

**Lib bugs found (pinned, NOT fixed — neither compile-breaking nor memory-unsafe):**

1. **`maths.hpp:855-879` — `mjz_sin`'s consteval series computes x·sin(x), not sin(x).**
   The loop runs `num *= x` per iteration but only consumes terms at odd i, so the powers
   are one higher than the factorials they divide: Σ x^(i+1)/i! over odd i = x·sin(x).
   Runtime delegates to `std::sin` (`MJZ_IFN_CONSTEVAL`), so `mjz_sin(0.5)` is 0.4794…
   at runtime and 0.2397… at compile time — the two evaluation contexts of the SAME
   function disagree. Pinned: `static_assert(0.2397127 < mjz_sin(0.5) && …)` at
   usage_observatory.hpp:1060.
2. **`maths.hpp:881-905` — `mjz_cos`'s consteval series computes 1 + x·(cos x − 1)** (same
   power/factorial off-by-one: 1 − x³/2! + x⁵/4! − …). Same runtime/consteval split, same
   disagreement. Pinned at usage_observatory.hpp:1065.
3. **`maths.hpp:601-607`** — plain `operator/(big_float_t, big_float_t)` with a zero
   divisor does not signal anything: it sets `m_exponent = int32_t(uint16_t(-1))` = 65535
   and returns the dividend scaled by 2^65535-ish. No inf, no NaN, no assert. The optional
   overload correctly returns `nullopt`. Quirk, pinned by reading, not by a check.
4. **`uintN.hpp:451-456` — `acumilate_halfs()` is marked "buggy rn" by the author
   himself** and is on the >4-word Karatsuba path of `operator_mul_ret` (so any
   uintN_t wider than 256 bits multiplies through a function its own author flags as
   buggy). My walk stays ≤ 256 bits (word_count ≤ 4 → the convolution branch), but a
   first-time user should know. Related: `split()`'s own doc-free asymmetry — the
   `word_count == 1` overload returns `pair<uint32_t,uint32_t>` (uintN.hpp:448-450).
5. **`uintN.hpp:735-736` — the only strict-warning site in the family:** `r %= n_bits;`
   inside `uintN_t::rotr` (signed `intlen_t` %= template `uintlen_t`) trips
   `-Wsign-conversion` on g++ AT THE INCLUDE (template-definition point — GCC applies
   definition-point diagnostic state, so it cannot be silenced from the call site);
   clang does not diagnose it at all. Because a warning is not compile-breaking, the lib
   was NOT edited: the demo wraps exactly this one include in a scoped
   `#pragma GCC diagnostic` (usage_observatory.hpp:170-173) and everything else stays
   fully checked. Every other header is warning-free under the full flag set.
6. **g++ prints an unconditional informational ABI note to stderr** — "the ABI for
   passing parameters with 32-byte alignment has changed in GCC 4.6" at
   `uintN.hpp:944` (the by-value `uintN_t<256>` parameter of `operator+`). Any use of
   `uintN_t<128>::to_ascii` triggers it (the base-10^8 recursion internally instantiates
   the 256-bit `operator+`); verified with a two-line probe. It is a NOTE, not a
   warning: the same build with `-Werror` passes with exit 0, and clang prints nothing.
   Listed because "zero warnings" reports must mention it or look dishonest.

**Lib fixes applied (all by the earlier session of this task; all compile-breaking, all
documented in-code with one-to-three-line comments in the author's voice, all re-verified
by this session against `memories.hpp`):**

7. **`uintN.hpp:784-798` — `uintN_t::byteswap()` was `return byteswap(*this);`**, which
   resolves to the member itself (the free `byteswap` lives in `memories.hpp:684`, not
   included here) — a hard compile error on any use. Rewritten self-contained (SWAR
   byte mirror per word + word swap).
8. **`uintN.hpp:799-812` — `uintN_t::bitswap()` was `return bitswap(*this);`** (same
   self-resolution; free `bitswap` at `memories.hpp:678`). Rewritten as byteswap +
   per-byte bit mirror.
9. **`uintdyn.hpp:950-962` — `to_byteswap()` was the commented-out
   `mem_byteswap(...)` call** (also in `memories.hpp`, also unreachable) — same fix,
   self-contained.
10. **`uintdyn.hpp:963-976` — `to_bitswap()`** — same fix on top of `to_byteswap()`.
11. **`maths.hpp:852-854` — forward declaration of `mjz_cos` added before `mjz_sin`**:
    `mjz_sin`'s body calls `mjz_cos` (maths.hpp:864); with `double` arguments ADL finds
    nothing, so any instantiation was a hard compile error ("no declaration matches").
    A 3-line comment documents it.

**Frictions (usage-level, in the order they bite):**

12. **`minus()`'s return is the ADD-carry, and its carry-in ADDS one** (uintN.hpp:399-419):
    returns "a ≥ b", not a borrow; `minus(b, true)` computes a − b + 1. Multi-word borrow
    chains cannot be threaded through it. My first paper pass assumed x86 borrow
    semantics — the H5 trap, pinned by two checks.
13. **Division naming and operand mutation:** `%=` leaves the REMAINDER in the left
    operand, `/=` replaces it with the quotient (both are `to_modulo_ret_devide`,
    uintN.hpp:863-885); `operator_devide_up` is the ceiling face (886-896). On uintdyn the
    familiar `%= /= *=` are `= delete` with `MJZ_DEPRECATED_R` reasons (uintdyn.hpp:516-527)
    pointing at the restrict-span out-param faces — whose overlap contract
    ("argument must not overlap") is a comment, enforced nowhere.
14. **`unchecked_from_ascii` is truly unchecked** (uintdyn.hpp:1432-1505,
    uintN.hpp:1041): leading zeros are skipped, the radix-10 path assumes '0'..'9' with
    zero validation, non-power-of-two/non-10 radix asserts (which are compiled out at the
    default trust level). Garbage in, garbage out, silently. Likewise `int_to_dec`'s
    and uintdyn `to_ascii`'s "0" return doubles as "zero" and "cap too small" — callers
    must know which they asked for.
15. **The uintdyn ascii faces are scratch-protocol functions, not printers**: the buffer
    is output AND temp (the recursive base-10^8 conversion pushes stack frames into it);
    the documented size contract is `stack_shrinked_ceil_size_for_ascii()` =
    (bw>>3)+(bw>>4) words, and the bytes come back in the first `count` bytes —
    big-endian order handled internally. Getting the span wrong is a silent OOB.
16. **`big_float_t`'s operator parameters are named (rhs, lhs)** (maths.hpp:563-611) —
    `operator/(rhs, lhs)` divides the first by the second, which reads backwards, and
    the plain operators return values while the optional operators return
    `std::optional` — easy to mix. Also `operator_bf` (maths.hpp:733-738) takes
    `long double` but immediately narrows to `double`: long-double precision is silently
    dropped.
17. **The author's own naming is load-bearing**: `to_modulo_ret_devide`,
    `operator_devide_up`, `modulos_percition`, `conert_extended_uint_to_base10p8_u64`,
    `uint_to_dec_forward` is flagged "/* has bug ?*/" by the author
    (mjz_uintconv.hpp:1533) and should not be called at all. Names stand per the task
    rules.

## 5. what div_magic + s13 + s24 ALREADY cover vs what I walked (the ledger)

**Already covered graph-side (deliberately not duplicated):**

- `div_magic_test.hpp`: 64-bit `make_division_magic` STANDARD mode (full-range
  `max_value_ = ~u64`), dense d ∈ [1,4096) × x ∈ [0,512) plus edges (max, max−1, k·d±1,
  ~u64/2+77k) for q AND r via the raw fields; the quotient-only TWO-SHIFTS mode
  (d ∈ [2,8192)); the named-struct / `get<I>` / structured-binding / legacy tuple
  views; member helpers at d=10; the historical two-shifts budget repro (d=12); and
  `uintN_t<64>::to_ascii` (int_to_dec branch: max, 0, 123456789 + one constexpr pin).
- `s13` (`fuzz_wide_division` + `div_magic_fuzzer_t` in fuzz_common.hpp): 128- and
  256-bit QUOTIENT-ONLY magic vs the lib's own long division on random draws (x
  normalized below d); the shared 64-bit q+r / q-only oracles for every fuzz round.
- `s24` (`fixed_dynamic_width`): uintN_t<64> full arithmetic battery vs native u64;
  uintN_t<128> add/sub/mul/div/mod vs a hand-rolled schoolbook ref128; uintN_t<256>
  add / mul-by-u64 / shl vs ref256; uintdyn add / mul-by-scalar / (fitting-buffer)
  division / shl / shr / and / or / xor; and fixed-width ascii ROUND TRIPS for u64 and
  u128 random values.

**Faces my walk covers that none of the three touch (all pinned with hand-derived values
+ oracles):**

1. `operator_devide_up` / `operator_assign_devide_up` — the ceiling-division face (no
   graph-side caller).
2. `add()`/`minus()` flag contracts (carry-out true, minus returns "a ≥ b"), `negate()`,
   unary minus, prefix `++/--` wraparound — s24 uses only the operators that discard
   flags.
3. The bit/log value faces: `bit_width`, `countl_zero/one`, `countr_zero/one`,
   `popcount`, `floor_log2`/`ceil_log2` as optionals.
4. Member `rotr`/`rotl` (uintN.hpp:735-746) and the negative-count paths.
5. `byteswap`/`bitswap` (uintN) and `to_byteswap`/`to_bitswap` (uintdyn) + the
   `big_endian_bitcast` wire format.
6. `split()` and `pow<n>()`.
7. The scalar `operator*=(uint64_t)` face of uintN_t (850-861) — s24's 256-bit multiply
   goes through the big `operator*`.
8. CONSTRAINED-range magic (`max_value_` = the 3.24e11 uas travel cap, not ~u64) and the
   `modulos_percition` remainder-precision parameter (non-zero never passed graph-side).
9. The 128-bit `division_magic_t` MEMBER helpers (`quotient_and_remainder_of`) — s13
   uses raw fields, q-only; div_magic_test's member helpers are 64-bit d=10 only.
10. Hand-derived exact divisions with a story attached (C128/day → days + time of day;
    the D:M:S unpack chain) — fuzz rounds are random draws.
11. `int_to_dec` SIGNED path (negatives, INT64_MIN), the cap-returns-0 contract,
    `int_to_dec_unchecked<size_v>`, and `to_ascii(0)`.
12. uintdyn `to_ascii` — the frame push/pop base-10^8 recursion with the
    `stack_shrinked_ceil_size_for_ascii` scratch contract (never called graph-side).
13. uintdyn `unchecked_from_ascii` beyond one u64's worth of digits — the 36-digit
    serial exercises the 16-digit-chunk loop + ×10^16 carries.
14. uintdyn comparisons (`<=>`, `==`).
15. uintdyn `operator_muleq` (the restrict-span schoolbook multiply).
16. `operator_modulo_and_devide`'s `cut_off` branch — quotient buffer deliberately too
    small (2^100/3), exact truncated q + full remainder pinned (graph-side always passes
    fitting buffers).
17. **All of maths.hpp as VALUES**: `big_float_t` (exact rational arithmetic, clamping
    comparisons, `to_integral_and_fraction` truncation, `float_from`/`to_float` round
    trips), `divide_modulo`/`signed_divide_modulo` (truncated-toward-zero), runtime
    `log_base_e`/`mjz_sqrt`/`mjz_sin`/`mjz_cos` delegation — graph/ only
    compile-instantiates `float_from_big(uintN_t<64>{})` (instantiate_check.hpp:322).
    Includes the two constexpr-series BUG PINS (§4 #1-2), which no graph-side test could
    have caught because nothing there evaluates the consteval paths for values.

## 6. style-alignment verdict

The usage file follows the reference shape exactly (usage_registers.hpp):
`MJZ_USERS_USAGE_OBSERVATORY_FILE_` guard; `namespace observatory_demo`; `using namespace
mjz;`; the `check()` helper with `[PASS]/[FAIL]`, `%2llu` numbering and global
`g_checks`/`g_failed`; hand tables as `inline constexpr` data up top (the star catalogue,
the PE table, the pinned counter words); independent oracles (unsigned __int128 long
arithmetic, digit loops, bit-mirror loops, plain doubles — nothing from the lib enters
them); printf output with a section story; final `RESULT: observatory 57/57 checks
passed, 0 failed` and `return int(g_failed)`; `using observatory_demo::run_observatory;`
at the end; only TRUE relative `../` includes of the four family headers (no graph/, no
allib_import.hpp); 18 static_asserts pinning the constexpr paths (uintN to_ascii,
division, bit pins, swaps, int_to_dec, uintdyn scratch path, big_float exact rationals,
and the two mjz_sin/mjz_cos bug pins). The author's coinages all stand (`to_modulo_ret_devide`,
`operator_devide_up`, `modulos_percition`, `conert_extended_uint_to_base10p8_u64`,
`devide`, `percition`, `ascci`, `awser`, `litteral`). One deviation, documented in-file:
the scoped pragma wrap around the single `-Wsign-conversion` site (§4 #5) — the
include-time diagnostic cannot be silenced any other way, and a warning is not a
compile-breaking lib edit under the task rules. Style verdict: **aligned**.

## 7. complexity notes (per-op, w = word count, b = n_bits = 64·w)

- uintN_t add / minus / negate / ++ / -- / bitwise / `operator<=>`: O(w) word ops.
- shifts (`operator_sr/sl`): O(w) words, one 2·w temp — O(w) time and space.
- `to_modulo_ret_devide` (so `/` and `%`): restoring long division, one
  compare+subtract per bit position → O(b·w) = O(w²) word ops; this is what the
  division-magic constants exist to avoid on hot paths.
- `operator*` / `operator_mul_ret`: schoolbook convolution O(w²) with a 128-bit
  accumulator for w ≤ 4; Karatsuba O(w^1.585) above (which routes through the
  author-flagged-buggy `acumilate_halfs`, §4 #4).
- `operator*=(uint64_t)`: O(w). `pow<n>()`: O(log n) widening multiplies.
- `make_division_magic`: one wide shift + one `to_modulo_ret_devide` + one multiply →
  O(w²), off the hot path. `quotient_of`: one wide multiply + shift (O(w²) worst at
  large n; O(1) at n=64); `quotient_and_remainder_of` adds one more multiply+mask.
- `int_to_dec` (u64): O(1) — `dec_width` via one multiply-shift + the fixed-width digit
  extractors (~5 multiplies total); the semi-parallel variants add SIMD paths.
- uintN `to_ascii` (n > 64): the base-10^8 recursion halves the decimal width each
  level; each level one wide reciprocal multiply + shifts → O(w²) overall, plus the
  SWAR 8-digit chunk conversion (O(w)).
- `unchecked_from_ascii` (radix 10): O(digits) — two SWAR conversions per 16-digit
  chunk plus one O(w) `+=` per chunk.
- uintdyn add / minus / shifts / bitwise: O(w). compare: O(w) (bit_width first).
- `operator_mul` (uintdyn): O(w_lhs · w_rhs) schoolbook; `operator_muladd`: Karatsuba
  O(w^1.585) time with the explicit stack-frame machine living IN the caller's scratch
  (O(w) extra words); `operator_muleq`: `operator_mul` into `*this`'s span.
- `operator_modulo_and_devide`: restoring bit division O(b·w) = O(w²); the `cut_off`
  path still computes the exact remainder.
- uintdyn `to_ascii`: recursion splitting the decimal width in ~half, each level one
  `pow10_dyn_uint_u64` (O(log e) multiplies) + one division + a frame push/pop →
  O(w²)-ish; scratch contract 3·w/2 words (bw>>3 + bw>>4).
- `big_float_t`: add/compare O(1); multiply one 128-bit mul + `float_from_big` O(1);
  divide one 128-bit `to_modulo_ret_devide` → O(1); `to_integral_and_fraction` ≤ 62
  shift steps; `to_float` O(1) bit surgery.
- `mjz_sin`/`mjz_cos` consteval: fixed 9-iteration series, O(1) (and wrong, §4 #1-2);
  `log_base_e` consteval: ~8-deep recursion, O(1)-ish. Runtime: whatever `std::` does.
- Compile time of the 1073-line usage TU at -O1: g++ 14.2 ≈ 3.5 s, clang 19.1.7 ≈
  3.3 s (dominated by the four-header chain: uintN → aggregate_tuple/traits/tuple/
  versions + the std headers; the numerics code itself is light).
- ASan/UBSan (g++ -O1 -g): clean run, 57/57, exit 0, no reports — including the
  uintdyn scratch-protocol to_ascii and the cut_off division.

## 8. the final run verdict

- g++ 14.2.0, `-std=c++2a -O1 -Wall -Wextra -Wshadow -Wsign-conversion -Wfloat-equal
  -Wformat=2`: **zero warnings (the GCC-4.6 ABI *note* at uintN.hpp:944 is
  informational; `-Werror` passes, exit 0), 57/57 PASS, exit 0**.
- clang 19.1.7 (the author's compiler), same flags plus `-Wcast-qual
  -Wrange-loop-construct`: **zero warnings, zero stderr, 57/57 PASS, exit 0**.
- g++ + `-fsanitize=address,undefined -fno-sanitize-recover=all`: clean, 57/57, exit 0.
- My derivation slips were all against myself (the oracles + the library agreed): the
  H1/H3/H4/H6 first passes, the H5 borrow assumption, the H9 story, and this session's
  "91 bits" comment slip. Every pinned CHECKED value held on the first run; the two
  disagreements that were NOT my errors are the mjz_sin/mjz_cos consteval-series bugs.
- Lib state after this round: five documented compile-breaking fixes stand
  (four self-contained byteswap/bitswap rewrites + the mjz_cos forward declaration);
  no other lib edits.

Would I use it again: yes, for the integer family — the fixed-width arithmetic and the
division faces have never given me a wrong answer (57/57 against u128 oracles and hand
long-division, and the graph-side fuzzing corroborates), `int_to_dec`'s cap contract is
crisp, and the uintdyn scratch protocols are sharp but documented at the call site. For
`maths.hpp` I would keep `big_float_t` (exact rationals are exactly what a guide-loop
clamp wants and every bit matched std's doubles) but treat the transcendentals as
runtime-only until the constexpr series are fixed — and never call
`uint_to_dec_forward`, which the author himself flags "has bug ?". The consteval/runtime
split being invisible at the call site (`mjz_sin(0.5)` looks like one function) is the
family's most dangerous idea, and it is exactly where the two real bugs live.
