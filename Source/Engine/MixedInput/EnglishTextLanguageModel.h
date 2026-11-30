// Copyright (c) 2026 and onwards The McBopomofo Authors.
//
// Permission is hereby granted, free of charge, to any person
// obtaining a copy of this software and associated documentation
// files (the "Software"), to deal in the Software without
// restriction, including without limitation the rights to use,
// copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following
// conditions:
//
// The above copyright notice and this permission notice shall be
// included in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
// EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
// OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
// NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
// HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
// WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
// OTHER DEALINGS IN THE SOFTWARE.

#ifndef SRC_ENGINE_MIXEDINPUT_ENGLISHTEXTLANGUAGEMODEL_H_
#define SRC_ENGINE_MIXEDINPUT_ENGLISHTEXTLANGUAGEMODEL_H_

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "language_model.h"

namespace McBopomofo {

// Lets English text sit in the reading grid next to Chinese.
//
// The grid only holds readings that the language model knows. This wrapper
// adds one synthetic reading per printable ASCII character: the reading for
// 'h' is "_mixed_english_68", and its only unigram has the value "h". Every
// other reading is passed on to the wrapped language model unchanged.
//
// English is inserted one character per reading so that the cursor and the
// Backspace key move through it character by character, the same way they
// move through Chinese.
//
// The character is hex-encoded because readings are joined with a separator
// ("-" by default) when the grid looks for multi-syllable phrases, and '-' is
// itself a character we need to represent.
class EnglishTextLanguageModel : public Formosa::Gramambular2::LanguageModel {
 public:
  static constexpr const char* kReadingPrefix = "_mixed_english_";
  static constexpr size_t kReadingPrefixLength =
      std::char_traits<char>::length("_mixed_english_");

  // The wrapped language model is not owned and must outlive this object.
  explicit EnglishTextLanguageModel(
      Formosa::Gramambular2::LanguageModel* wrapped)
      : wrapped_(wrapped) {}

  // The reading that stands for a printable ASCII character (0x20 to 0x7e),
  // or an empty string if the character is not one.
  static std::string ReadingForCharacter(char c) {
    if (c < 0x20 || c > 0x7e) {
      return "";
    }
    static constexpr char kHex[] = "0123456789abcdef";
    auto value = static_cast<unsigned char>(c);
    std::string reading(kReadingPrefix);
    reading += kHex[value >> 4];
    reading += kHex[value & 0x0f];
    return reading;
  }

  // The character a reading stands for, if it is one of ours.
  static std::optional<char> CharacterForReading(const std::string& reading) {
    if (reading.size() != kReadingPrefixLength + 2 ||
        reading.compare(0, kReadingPrefixLength, kReadingPrefix) != 0) {
      return std::nullopt;
    }
    int high = HexValue(reading[kReadingPrefixLength]);
    int low = HexValue(reading[kReadingPrefixLength + 1]);
    if (high < 0 || low < 0) {
      return std::nullopt;
    }
    int value = high * 16 + low;
    if (value < 0x20 || value > 0x7e) {
      return std::nullopt;
    }
    return static_cast<char>(value);
  }

  static bool IsEnglishReading(const std::string& reading) {
    return CharacterForReading(reading).has_value();
  }

  std::vector<Unigram> getUnigrams(const std::string& reading) override {
    if (auto c = CharacterForReading(reading)) {
      std::vector<Unigram> unigrams;
      unigrams.emplace_back(std::string(1, *c), 0);
      return unigrams;
    }
    if (wrapped_ == nullptr) {
      return {};
    }
    return wrapped_->getUnigrams(reading);
  }

  bool hasUnigrams(const std::string& reading) override {
    if (IsEnglishReading(reading)) {
      return true;
    }
    return wrapped_ != nullptr && wrapped_->hasUnigrams(reading);
  }

 private:
  static int HexValue(char c) {
    if (c >= '0' && c <= '9') {
      return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
      return c - 'a' + 10;
    }
    return -1;
  }

  Formosa::Gramambular2::LanguageModel* wrapped_;
};

}  // namespace McBopomofo

#endif  // SRC_ENGINE_MIXEDINPUT_ENGLISHTEXTLANGUAGEMODEL_H_
