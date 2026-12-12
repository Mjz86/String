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

#ifndef MJZ_SRC_OPT_aes_FILE_
#define MJZ_SRC_OPT_aes_FILE_
#include "versions.hpp"
MJZ_EXPORT
//
namespace mjz {
template <version_t version_v> struct aes_state_t {
  MJZ_MCONSTANT(uintlen_t) block_size_bytes_v = 16;
  MJZ_MCONSTANT(uintlen_t) key_size_bytes_v = 32;
  MJZ_MCONSTANT(uintlen_t) round_count_v = 14;
  MJZ_MCONSTANT(uintlen_t) word_size_bytes_v = 4;
  MJZ_MCONSTANT(uintlen_t) key_size_words_v = 8;
  MJZ_MCONSTANT(uintlen_t) block_size_words_v = 4;
  MJZ_MCONSTANT(uintlen_t)
  expanded_key_size_words_v = block_size_words_v * (round_count_v + 1);
  MJZ_MCONSTANT(uintlen_t)
  expanded_key_size_bytes_v = expanded_key_size_words_v * word_size_bytes_v;
  using state_t = std::array<uint8_t, block_size_bytes_v>;
  using key_t = std::array<uint8_t, key_size_bytes_v>;
  using schedule_t = std::array<uint8_t, expanded_key_size_bytes_v>;
  using word_t = std::array<uint8_t, word_size_bytes_v>;
  using matrix_t = std::array<word_t, word_size_bytes_v>;

private:
  MJZ_MCONSTANT(auto)
  byte_indices_in_word_v = std::views::iota(uintlen_t{}, word_size_bytes_v);
  MJZ_MCONSTANT(auto)
  state_row_indices_v = std::views::iota(uintlen_t{}, word_size_bytes_v);
  MJZ_MCONSTANT(auto)
  state_column_indices_v = std::views::iota(uintlen_t{}, block_size_words_v);
  MJZ_MCONSTANT(auto)
  expanded_key_word_indices_v =
      std::views::iota(key_size_words_v, expanded_key_size_words_v);
  state_t state_{};
  schedule_t key_schedule{};
  MJZ_CX_AL_FN static uint8_t multiply_by_x_in_gf256(uint8_t value) noexcept {
    return uint8_t(uint8_t(value << 1) ^ uint8_t((value & 0x80u) ? 0x1bu : 0u));
  }
  MJZ_CX_AL_FN static uint8_t
  multiply_in_galois_field(uint8_t multiplicand, uint8_t multiplier) noexcept {
    uint8_t product{};
    for (MJZ_UNUSED const uintlen_t bit_index :
         std::views::iota(uintlen_t{}, uintlen_t{8})) {
      if (multiplier & 1u) {
        product ^= multiplicand;
      }
      multiplicand = multiply_by_x_in_gf256(multiplicand);
      multiplier >>= 1;
    }
    return product;
  }
  MJZ_CX_AL_FN static uint8_t
  multiplicative_inverse_in_gf256(uint8_t value) noexcept {
    if (value == 0) {
      return 0;
    }
    uint8_t result = 1;
    for (const uintlen_t bit_index :
         std::views::iota(uintlen_t{}, uintlen_t{8})) {
      if ((0xfeu >> bit_index) & 1u) {
        result = multiply_in_galois_field(result, value);
      }
      value = multiply_in_galois_field(value, value);
    }
    return result;
  }
  MJZ_CX_AL_FN static uint8_t
  rotate_byte_left_by_bits(uint8_t value, uintlen_t bit_count) noexcept {
    return uint8_t((value << bit_count) | (value >> (8 - bit_count)));
  }
  MJZ_CX_AL_FN static uint8_t
  substitute_byte_with_s_box(uint8_t value) noexcept {
    const uint8_t inverse = multiplicative_inverse_in_gf256(value);
    return uint8_t(inverse ^ rotate_byte_left_by_bits(inverse, 1) ^
                   rotate_byte_left_by_bits(inverse, 2) ^
                   rotate_byte_left_by_bits(inverse, 3) ^
                   rotate_byte_left_by_bits(inverse, 4) ^ 0x63u);
  }
  MJZ_CX_AL_FN static std::array<uint8_t, 256>
  generate_forward_substitution_table() noexcept {
    std::array<uint8_t, 256> table{};
    std::ranges::transform(std::views::iota(uintlen_t{}, uintlen_t{256}),
                           table.begin(), [](uintlen_t index) noexcept {
                             return substitute_byte_with_s_box(uint8_t(index));
                           });
    return table;
  }
  MJZ_CX_AL_FN static std::array<uint8_t, 256>
  generate_inverse_substitution_table(
      const std::array<uint8_t, 256> &forward_table) noexcept {
    std::array<uint8_t, 256> inverse_table{};
    std::ranges::for_each(std::views::iota(uintlen_t{}, uintlen_t{256}),
                          [&](uintlen_t index) noexcept {
                            inverse_table[forward_table[index]] =
                                uint8_t(index);
                          });
    return inverse_table;
  }
  MJZ_MCONSTANT(auto)
  forward_substitution_table_v = generate_forward_substitution_table();
  MJZ_MCONSTANT(auto)
  inverse_substitution_table_v =
      generate_inverse_substitution_table(forward_substitution_table_v);
  MJZ_MCONSTANT(auto)
  round_constants_v = []() constexpr noexcept {
    std::array<uint8_t, key_size_words_v> constants{};
    constants[1] = 0x01;
    std::ranges::for_each(std::views::iota(uintlen_t{2}, key_size_words_v),
                          [&](uintlen_t index) noexcept {
                            constants[index] =
                                multiply_by_x_in_gf256(constants[index - 1]);
                          });
    return constants;
  }
  ();
  MJZ_MCONSTANT(matrix_t)
  forward_column_mixing_matrix_v{
      {word_t{0x02, 0x03, 0x01, 0x01}, word_t{0x01, 0x02, 0x03, 0x01},
       word_t{0x01, 0x01, 0x02, 0x03}, word_t{0x03, 0x01, 0x01, 0x02}}};
  MJZ_MCONSTANT(matrix_t)
  inverse_column_mixing_matrix_v{
      {word_t{0x0e, 0x0b, 0x0d, 0x09}, word_t{0x09, 0x0e, 0x0b, 0x0d},
       word_t{0x0d, 0x09, 0x0e, 0x0b}, word_t{0x0b, 0x0d, 0x09, 0x0e}}};
  MJZ_CX_AL_FN static word_t
  substitute_word_bytes(const word_t &word) noexcept {
    word_t substituted_word{};
    std::ranges::transform(word, substituted_word.begin(),
                           [](uint8_t value) noexcept {
                             return forward_substitution_table_v[value];
                           });
    return substituted_word;
  }
  MJZ_CX_AL_FN static void rotate_word_left_by_one_byte(word_t &word) noexcept {
    std::ranges::rotate(word, word.begin() + 1);
  }
  MJZ_CX_AL_FN void substitute_state_bytes(
      const std::array<uint8_t, 256> &substitution_table) noexcept {
    std::ranges::transform(state_, state_.begin(),
                           [&substitution_table](uint8_t value) noexcept {
                             return substitution_table[value];
                           });
  }
  MJZ_CX_AL_FN void apply_round_key(uintlen_t round_index) noexcept {
    const uintlen_t round_offset = round_index * block_size_bytes_v;
    std::ranges::transform(
        state_.begin(), state_.end(), key_schedule.begin() + round_offset,
        key_schedule.begin() + round_offset + block_size_bytes_v,
        state_.begin(), [](uint8_t state_byte, uint8_t key_byte) noexcept {
          return uint8_t(state_byte ^ key_byte);
        });
  }
  MJZ_CX_AL_FN void apply_row_shifts(bool inverse_direction = false) noexcept {
    std::ranges::for_each(
        state_row_indices_v | std::views::drop(1),
        [&](uintlen_t row_index) noexcept {
          word_t row{};
          std::ranges::transform(
              state_column_indices_v, row.begin(),
              [&](uintlen_t column_index) noexcept {
                return state_[row_index + word_size_bytes_v * column_index];
              });
          const uintlen_t shift_count =
              inverse_direction ? word_size_bytes_v - row_index : row_index;
          std::ranges::rotate(row,
                              row.begin() + (shift_count % word_size_bytes_v));
          std::ranges::for_each(
              state_column_indices_v, [&](uintlen_t column_index) noexcept {
                state_[row_index + word_size_bytes_v * column_index] =
                    row[column_index];
              });
        });
  }
  MJZ_CX_AL_FN void apply_column_mixing(const matrix_t &coefficients) noexcept {
    state_t mixed_state{};
    std::ranges::for_each(
        state_column_indices_v, [&](uintlen_t column_index) noexcept {
          std::ranges::for_each(
              state_row_indices_v, [&](uintlen_t row_index) noexcept {
                uint8_t mixed_byte{};
                std::ranges::for_each(
                    byte_indices_in_word_v, [&](uintlen_t term_index) noexcept {
                      mixed_byte ^= multiply_in_galois_field(
                          coefficients[row_index][term_index],
                          state_[term_index +
                                 word_size_bytes_v * column_index]);
                    });
                mixed_state[row_index + word_size_bytes_v * column_index] =
                    mixed_byte;
              });
        });
    state_ = mixed_state;
  }
  MJZ_CX_AL_FN void expand_key_schedule(const key_t &cipher_key) noexcept {
    std::ranges::copy(cipher_key, key_schedule.begin());
    std::ranges::for_each(
        expanded_key_word_indices_v, [&](uintlen_t word_index) noexcept {
          word_t temporary_word{};
          const uintlen_t previous_word_offset =
              (word_index - 1) * word_size_bytes_v;
          std::ranges::copy_n(key_schedule.begin() + previous_word_offset,
                              word_size_bytes_v, temporary_word.begin());
          if (word_index % key_size_words_v == 0) {
            rotate_word_left_by_one_byte(temporary_word);
            temporary_word = substitute_word_bytes(temporary_word);
            temporary_word[0] ^=
                round_constants_v[word_index / key_size_words_v];
          } else if (word_index % key_size_words_v == key_size_words_v / 2) {
            temporary_word = substitute_word_bytes(temporary_word);
          }
          const uintlen_t current_word_offset = word_index * word_size_bytes_v;
          const uintlen_t older_word_offset =
              (word_index - key_size_words_v) * word_size_bytes_v;
          std::ranges::transform(
              temporary_word.begin(), temporary_word.end(),
              key_schedule.begin() + older_word_offset,
              key_schedule.begin() + current_word_offset,
              key_schedule.begin() + current_word_offset,
              [](uint8_t generated_byte, uint8_t older_key_byte) noexcept {
                return uint8_t(generated_byte ^ older_key_byte);
              });
        });
  }
  MJZ_CX_AL_FN state_t encrypt_block_impl(state_t plaintext) noexcept {
    state_ = plaintext;
    apply_round_key(0);
    std::ranges::for_each(std::views::iota(uintlen_t{1}, round_count_v),
                          [&](uintlen_t round_index) noexcept {
                            substitute_state_bytes(
                                forward_substitution_table_v);
                            apply_row_shifts();
                            apply_column_mixing(forward_column_mixing_matrix_v);
                            apply_round_key(round_index);
                          });
    substitute_state_bytes(forward_substitution_table_v);
    apply_row_shifts();
    apply_round_key(round_count_v);
    return std::exchange(state_, {});
  }

  MJZ_CX_AL_FN state_t decrypt_block_impl(state_t ciphertext) noexcept {
    state_ = ciphertext;
    apply_round_key(round_count_v);
    std::ranges::for_each(
        std::views::iota(uintlen_t{1}, round_count_v) | std::views::reverse,
        [&](uintlen_t round_index) noexcept {
          apply_row_shifts(true);
          substitute_state_bytes(inverse_substitution_table_v);
          apply_round_key(round_index);
          apply_column_mixing(inverse_column_mixing_matrix_v);
        });
    apply_row_shifts(true);
    substitute_state_bytes(inverse_substitution_table_v);
    apply_round_key(0);
    return std::exchange(state_, {});
  }

public:
  MJZ_CX_AL_FN explicit aes_state_t(key_t cipher_key) noexcept {
    expand_key_schedule(cipher_key);
  }
  MJZ_CX_AL_FN state_t encrypt_block(state_t plaintext) const noexcept {
    return aes_state_t(*this).encrypt_block_impl(plaintext);
  }
  MJZ_CX_AL_FN state_t decrypt_block(state_t ciphertext) const noexcept {
    return aes_state_t(*this).decrypt_block_impl(ciphertext);
  }
};
};     // namespace mjz
#endif // MJZ_SRC_OPT_aes_FILE_
