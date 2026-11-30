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

#include "MixedInputBuffer.h"

#include <algorithm>
#include <utility>

namespace McBopomofo {

namespace {

using Formosa::Mandarin::BopomofoKeyboardLayout;
using Formosa::Mandarin::BPMF;

constexpr char kFirstPrintable = 0x20;
constexpr char kLastPrintable = 0x7e;

// The position of a component in a canonically typed syllable, or -1 if the
// component is empty.
int ComponentOrder(BPMF::Component component) {
  if (component & BPMF::ConsonantMask) {
    return 0;
  }
  if (component & BPMF::MiddleVowelMask) {
    return 1;
  }
  if (component & BPMF::VowelMask) {
    return 2;
  }
  if (component & BPMF::ToneMarkerMask) {
    return 3;
  }
  return -1;
}

bool IsAsciiAlnum(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9');
}

bool IsAsciiDigit(char c) { return c >= '0' && c <= '9'; }

char AsciiLower(char c) {
  return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

}  // namespace

MixedInputBuffer::Options::Options()
    : splitEnglishPrefix(true),
      splitUnknownPrefixBeforeToneKey(true),
      minEnglishPrefixLength(2),
      maxEnglishPrefixTier(35),
      minFirstToneSuffixLength(1),
      alwaysEnglishTier(1) {}

bool MixedInputBuffer::SupportsLayout(const BopomofoKeyboardLayout* layout) {
  if (layout == nullptr ||
      layout == BopomofoKeyboardLayout::HanyuPinyinLayout()) {
    return false;
  }

  bool hasComponentKeys = false;
  for (char key = kFirstPrintable; key <= kLastPrintable; ++key) {
    size_t count = layout->keyToComponents(key).size();
    if (count > 1) {
      return false;
    }
    hasComponentKeys |= (count == 1);
  }

  return hasComponentKeys && layout->componentToKey(BPMF::Tone2) != 0 &&
         layout->componentToKey(BPMF::Tone3) != 0 &&
         layout->componentToKey(BPMF::Tone4) != 0;
}

MixedInputBuffer::MixedInputBuffer(const BopomofoKeyboardLayout* layout,
                                   ReadingValidator readingValidator,
                                   EnglishWordTier englishWordTier)
    : MixedInputBuffer(layout, std::move(readingValidator),
                       std::move(englishWordTier), Options()) {}

MixedInputBuffer::MixedInputBuffer(const BopomofoKeyboardLayout* layout,
                                   ReadingValidator readingValidator,
                                   EnglishWordTier englishWordTier,
                                   Options options)
    : layout_(layout),
      readingValidator_(std::move(readingValidator)),
      englishWordTier_(std::move(englishWordTier)),
      options_(options) {}

MixedInputBuffer::Result MixedInputBuffer::handleKey(char key) {
  Result result;
  if (key < kFirstPrintable || key > kLastPrintable) {
    return result;
  }

  if (key == ' ') {
    // A space with nothing pending is not ours: the key handler uses it to
    // choose candidates or to output a space.
    if (pending_.empty()) {
      return result;
    }
    result.handled = true;
    resolve(pending_, /*isFinal=*/true, " ", &result.segments);
    pending_.clear();
    return result;
  }

  result.handled = true;
  std::string candidate = pending_ + key;
  if (isToneKey(key) &&
      resolve(candidate, /*isFinal=*/false, "", &result.segments)) {
    pending_.clear();
    return result;
  }

  pending_ = std::move(candidate);
  return result;
}

MixedInputBuffer::Result MixedInputBuffer::finish() {
  Result result;
  if (pending_.empty()) {
    return result;
  }
  // Enter means "take what I typed as it is": the keys are not read as a
  // first-tone syllable.
  result.handled = true;
  result.segments.push_back({SegmentType::kEnglish, pending_});
  lastLanguage_ = Language::kEnglish;
  pending_.clear();
  return result;
}

bool MixedInputBuffer::backspace() {
  if (pending_.empty()) {
    return false;
  }
  pending_.pop_back();
  return true;
}

void MixedInputBuffer::clear() {
  pending_.clear();
  lastLanguage_ = Language::kNone;
}

void MixedInputBuffer::resetContext() { lastLanguage_ = Language::kNone; }

bool MixedInputBuffer::pendingIsPossibleSyllable() const {
  auto syllable = parseStrictSyllable(pending_);
  // Once a tone has been typed and the keys are still pending, they have
  // already been judged not to be Chinese.
  return syllable.has_value() && !syllable->hasToneMarker();
}

std::string MixedInputBuffer::pendingDisplay() const {
  auto syllable = parseStrictSyllable(pending_);
  if (syllable.has_value() && !syllable->hasToneMarker()) {
    return syllable->composedString();
  }
  return pending_;
}

bool MixedInputBuffer::isToneKey(char key) const {
  if (layout_ == nullptr) {
    return false;
  }
  std::vector<BPMF::Component> components = layout_->keyToComponents(key);
  return components.size() == 1 && (components[0] & BPMF::ToneMarkerMask) != 0;
}

std::optional<BPMF> MixedInputBuffer::parseStrictSyllable(
    std::string_view keys) const {
  if (layout_ == nullptr || keys.empty()) {
    return std::nullopt;
  }

  BPMF syllable;
  int lastOrder = -1;
  for (char key : keys) {
    std::vector<BPMF::Component> components = layout_->keyToComponents(key);
    if (components.size() != 1) {
      return std::nullopt;
    }
    // Each kind of component may appear once, and only in canonical order.
    // This is what keeps English words from being read as Bopomofo: "wall"
    // would otherwise collapse into ㄇㄠ.
    int order = ComponentOrder(components[0]);
    if (order <= lastOrder) {
      return std::nullopt;
    }
    lastOrder = order;
    syllable += BPMF(components[0]);
  }

  if (!syllable.hasConsonant() && !syllable.hasMiddleVowel() &&
      !syllable.hasVowel()) {
    return std::nullopt;
  }
  return syllable;
}

std::optional<std::string> MixedInputBuffer::validReading(
    std::string_view keys) const {
  auto syllable = parseStrictSyllable(keys);
  if (!syllable.has_value()) {
    return std::nullopt;
  }

  // The dictionary has an entry for every Bopomofo symbol, so that the symbol
  // itself can be typed. In mixed input a lone consonant that is not a
  // syllable of its own is far more likely to be a letter.
  if (!syllable->hasMiddleVowel() && !syllable->hasVowel() &&
      !syllable->belongsToZCSRClass()) {
    return std::nullopt;
  }

  std::string reading = syllable->composedString();
  if (!readingValidator_ || !readingValidator_(reading)) {
    return std::nullopt;
  }
  return reading;
}

int MixedInputBuffer::englishTier(std::string_view text,
                                  size_t* wordLength) const {
  if (wordLength != nullptr) {
    *wordLength = 0;
  }
  if (!englishWordTier_) {
    return -1;
  }

  // Ignore punctuation around the word, so that "(hello" and "hello!" count.
  size_t begin = 0;
  size_t end = text.size();
  while (begin < end && !IsAsciiAlnum(text[begin])) {
    ++begin;
  }
  while (end > begin && !IsAsciiAlnum(text[end - 1])) {
    --end;
  }
  if (begin == end) {
    return -1;
  }
  if (wordLength != nullptr) {
    *wordLength = end - begin;
  }

  std::string word(text.substr(begin, end - begin));
  std::transform(word.begin(), word.end(), word.begin(), AsciiLower);
  int tier = englishWordTier_(word);
  if (tier < 0 && end < text.size() && text[end] == '.') {
    // Abbreviations such as "e.g." are listed with their final period.
    tier = englishWordTier_(word + ".");
  }
  return tier;
}

bool MixedInputBuffer::resolve(const std::string& text, bool isFinal,
                               const std::string& trailing,
                               std::vector<Segment>* segments) {
  int wholeTier = englishTier(text);
  bool wholeIsEnglish = wholeTier >= 0;

  // 1. The whole text is a syllable.
  if (auto reading = validReading(text)) {
    // If it is an English word too, follow the previous token, unless the
    // lexicon says the word is always English.
    bool preferEnglish =
        wholeIsEnglish && (wholeTier <= options_.alwaysEnglishTier ||
                           lastLanguage_ == Language::kEnglish);
    if (!preferEnglish) {
      segments->push_back({SegmentType::kReading, *reading});
      lastLanguage_ = Language::kChinese;
      return true;
    }
  } else if (options_.splitEnglishPrefix && !wholeIsEnglish) {
    // 2. English directly followed by a syllable. Earlier split points give
    // longer syllables, so the first one that qualifies wins.

    // A word followed by a number ("part3", "windows8") stays in one piece:
    // the syllable may not take letters away from the word. Without this,
    // "part3" would be "par" and ㄔˇ.
    size_t numberStart = text.size();
    while (numberStart > 0 && IsAsciiDigit(text[numberStart - 1])) {
      --numberStart;
    }
    bool isWordAndNumber =
        numberStart > 0 && numberStart < text.size() &&
        englishTier(std::string_view(text).substr(0, numberStart)) >= 0;

    // A split whose prefix is not a known word. It is only used if no split
    // with a known word in front is found.
    size_t fallbackSplit = 0;
    std::string fallbackReading;

    for (size_t i = 1; i < text.size(); ++i) {
      if (isWordAndNumber && i < numberStart) {
        continue;
      }

      std::string_view suffix = std::string_view(text).substr(i);

      // Digits after English are a number, not a syllable: "top10" is not
      // "top" and ㄅㄢ, and "app284" is not "app" and ㄉㄚˋ.
      if (std::all_of(suffix.begin(), suffix.end(), IsAsciiDigit)) {
        continue;
      }

      bool hasToneKey = isToneKey(suffix.back());
      if (!hasToneKey && suffix.size() < options_.minFirstToneSuffixLength) {
        continue;
      }

      auto suffixReading = validReading(suffix);
      if (!suffixReading.has_value()) {
        continue;
      }

      size_t prefixLength = 0;
      int prefixTier =
          englishTier(std::string_view(text).substr(0, i), &prefixLength);
      bool prefixIsKnown = prefixTier >= 0 &&
                           prefixTier <= options_.maxEnglishPrefixTier &&
                           prefixLength >= options_.minEnglishPrefixLength;
      if (prefixIsKnown) {
        segments->push_back({SegmentType::kEnglish, text.substr(0, i)});
        segments->push_back({SegmentType::kReading, *suffixReading});
        lastLanguage_ = Language::kChinese;
        return true;
      }

      // A tone key is a strong sign of Bopomofo, strong enough to split off
      // a prefix we do not know ("abc2k7" is "abc" and ㄉㄜ˙). The space bar
      // is not: every English word ends with it.
      if (hasToneKey && options_.splitUnknownPrefixBeforeToneKey &&
          fallbackSplit == 0) {
        fallbackSplit = i;
        fallbackReading = *suffixReading;
      }
    }

    if (fallbackSplit > 0) {
      segments->push_back(
          {SegmentType::kEnglish, text.substr(0, fallbackSplit)});
      segments->push_back({SegmentType::kReading, fallbackReading});
      lastLanguage_ = Language::kChinese;
      return true;
    }
  }

  // 3. English. Unless this is final, keep collecting keys.
  if (!isFinal) {
    return false;
  }
  segments->push_back({SegmentType::kEnglish, text + trailing});
  lastLanguage_ = Language::kEnglish;
  return true;
}

}  // namespace McBopomofo
