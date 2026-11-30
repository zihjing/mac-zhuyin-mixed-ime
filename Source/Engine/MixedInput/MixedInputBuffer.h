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

#ifndef SRC_ENGINE_MIXEDINPUT_MIXEDINPUTBUFFER_H_
#define SRC_ENGINE_MIXEDINPUT_MIXEDINPUTBUFFER_H_

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Mandarin.h"

namespace McBopomofo {

// Decides, key by key, whether what the user is typing is Bopomofo or English,
// so that Chinese and English can be mixed without switching input modes.
//
// The buffer collects the raw keys typed since the last decision. A decision
// is made when a tone key (or the space bar, which doubles as the first tone)
// is pressed:
//
//   1. If the collected keys form a Bopomofo syllable, typed in the canonical
//      consonant-medial-vowel-tone order, and the dictionary knows that
//      syllable, the keys are Chinese.
//   2. Otherwise, if the keys are English immediately followed by such a
//      syllable ("hellosu3"), they are split into the two. Before the space
//      bar the English has to be a common word. Before a tone key, which is
//      a much stronger sign of Bopomofo, it may be anything ("abc2k7").
//   3. Otherwise the keys are English. English text is released when the
//      space bar is pressed or when finish() is called.
//
// Numbers are protected in step 2: a syllable made of digit keys only is not
// split off ("top10", "app284"), and a word followed by a number does not
// give up its letters ("part3" is not "par" and ㄔˇ).
//
// A consonant that cannot stand alone as a syllable (ㄅ, ㄇ, ㄋ and so on) is
// never taken as Chinese: otherwise the article "a" would come out as ㄇ, and
// every unknown plural would lose its "s" to ㄋ.
//
// Some key sequences are both a valid syllable and an English word ("up" is
// also ㄧㄣ). Those follow the language of the previous token, and are Chinese
// when there is no previous token. The lexicon can mark a word as always
// English by giving it a tier at or below Options::alwaysEnglishTier.
//
// This class is deliberately independent of the language model and of any UI:
// it only produces readings and English text for the key handler to act on.
class MixedInputBuffer {
 public:
  enum class SegmentType {
    // Literal text to be output as-is, e.g. "hello ".
    kEnglish,
    // A composed Bopomofo reading, e.g. "ㄋㄧˇ", to be inserted into the
    // reading grid.
    kReading,
  };

  struct Segment {
    SegmentType type;
    std::string text;

    bool operator==(const Segment& another) const {
      return type == another.type && text == another.text;
    }
  };

  struct Result {
    // False if the buffer did not consume the key. The caller should then
    // handle the key the usual way.
    bool handled = false;
    // What has been decided upon this key, in typing order. Empty if the key
    // was merely collected.
    std::vector<Segment> segments;
  };

  struct Options {
    Options();
    // Whether English directly followed by a syllable gets split.
    bool splitEnglishPrefix;
    // Whether a prefix that is not a known English word may be split off
    // when the syllable ends with a tone key. Before the space bar the
    // prefix always has to be a known word.
    bool splitUnknownPrefixBeforeToneKey;
    // The shortest word that counts as a known English prefix.
    size_t minEnglishPrefixLength;
    // The rarest word that counts as a known English prefix. Rare words and
    // abbreviations are kept out.
    int maxEnglishPrefixTier;
    // The fewest keys a first-tone syllable needs for it to be split from
    // the English in front of it.
    size_t minFirstToneSuffixLength;
    // Words at or below this tier are English even when they are also a valid
    // syllable, whatever the previous token was.
    int alwaysEnglishTier;
  };

  // Returns true if the reading (a composed Bopomofo string such as "ㄋㄧˇ")
  // exists in the dictionary.
  using ReadingValidator = std::function<bool(const std::string& reading)>;

  // Returns how common the lowercase ASCII token is as an English word: the
  // lower the tier the more common (see EnglishLexicon). Returns a negative
  // number if the token is not a known word.
  using EnglishWordTier = std::function<int(const std::string& word)>;

  // Mixed input needs every key to stand for exactly one Bopomofo component,
  // and the tones to be typed with dedicated keys. That holds for the
  // Standard, ETen and IBM layouts, and not for Hsu, ETen26 or Hanyu Pinyin.
  static bool SupportsLayout(
      const Formosa::Mandarin::BopomofoKeyboardLayout* layout);

  MixedInputBuffer(const Formosa::Mandarin::BopomofoKeyboardLayout* layout,
                   ReadingValidator readingValidator,
                   EnglishWordTier englishWordTier);

  MixedInputBuffer(const Formosa::Mandarin::BopomofoKeyboardLayout* layout,
                   ReadingValidator readingValidator,
                   EnglishWordTier englishWordTier, Options options);

  // Feeds a printable ASCII key (0x20 to 0x7e), with the letter case as typed.
  // A space is only consumed when there are pending keys.
  Result handleKey(char key);

  // Releases the pending keys exactly as they were typed, as English, for
  // when the user presses Enter or the composition is otherwise forced to
  // end. Not handled if there are no pending keys.
  Result finish();

  // Removes the last pending key. Returns false if there was none.
  bool backspace();

  // Drops the pending keys and forgets the language of the previous token.
  void clear();

  // Forgets the language of the previous token but keeps the pending keys.
  void resetContext();

  bool isEmpty() const { return pending_.empty(); }

  // The raw keys typed since the last decision.
  const std::string& pendingKeys() const { return pending_; }

  // True if the pending keys can still become a Bopomofo syllable.
  bool pendingIsPossibleSyllable() const;

  // What to show for the pending keys: Bopomofo symbols while they can still
  // become a syllable, and the raw keys once they cannot.
  std::string pendingDisplay() const;

 private:
  enum class Language { kNone, kChinese, kEnglish };

  bool isToneKey(char key) const;

  // Parses keys as a syllable typed in canonical order. A syllable needs at
  // least one non-tone component.
  std::optional<Formosa::Mandarin::BopomofoSyllable> parseStrictSyllable(
      std::string_view keys) const;

  // Returns the reading if keys form a syllable that is known to the
  // dictionary and that can stand alone.
  std::optional<std::string> validReading(std::string_view keys) const;

  // The tier of text as an English word, ignoring surrounding punctuation, or
  // a negative number if it is not a known word. If wordLength is given, it
  // receives the length of the word without the surrounding punctuation.
  int englishTier(std::string_view text, size_t* wordLength = nullptr) const;

  // Tries to decide what text is. If isFinal is false and text is not (yet)
  // Chinese, nothing is decided and false is returned. If isFinal is true a
  // decision is always made, and trailing is appended to English output.
  bool resolve(const std::string& text, bool isFinal,
               const std::string& trailing, std::vector<Segment>* segments);

  const Formosa::Mandarin::BopomofoKeyboardLayout* layout_;
  ReadingValidator readingValidator_;
  EnglishWordTier englishWordTier_;
  Options options_;

  std::string pending_;
  Language lastLanguage_ = Language::kNone;
};

}  // namespace McBopomofo

#endif  // SRC_ENGINE_MIXEDINPUT_MIXEDINPUTBUFFER_H_
