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

#include <fstream>
#include <map>
#include <set>
#include <string>

#include "EnglishLexicon.h"
#include "MixedInputBuffer.h"
#include "MixedInputTestSupport.h"
#include "gtest/gtest.h"

namespace McBopomofo {

using Formosa::Mandarin::BopomofoKeyboardLayout;
using MixedInputTestSupport::LoadReadingTable;
using MixedInputTestSupport::ReadingTable;
using MixedInputTestSupport::TypeKeys;

// Tests the rules against a small, fixed set of readings and words, so that
// each test shows exactly what it depends on.
class MixedInputBufferTest : public ::testing::Test {
 protected:
  MixedInputBuffer makeBuffer(
      MixedInputBuffer::Options options = MixedInputBuffer::Options()) {
    return MixedInputBuffer(
        BopomofoKeyboardLayout::StandardLayout(),
        [this](const std::string& reading) {
          return readings_.count(reading) > 0;
        },
        [this](const std::string& word) {
          auto iter = words_.find(word);
          return iter == words_.end() ? -1 : iter->second;
        },
        options);
  }

  std::string type(const std::string& spec) {
    MixedInputBuffer buffer = makeBuffer();
    return TypeKeys(&buffer, spec);
  }

  // Keys on the Standard layout: s=ㄋ u=ㄧ c=ㄏ l=ㄠ a=ㄇ p=ㄣ y=ㄗ t=ㄔ
  // d=ㄎ 9=ㄞ 1=ㄅ 2=ㄉ 0=ㄢ 8=ㄚ k=ㄜ m=ㄩ x=ㄌ n=ㄙ o=ㄟ v=ㄒ g=ㄕ /=ㄥ
  // and the tones 6=ˊ 3=ˇ 4=ˋ 7=˙.
  std::set<std::string> readings_ = {
      "ㄋㄧˇ", "ㄏㄠˇ", "ㄕㄥ", "ㄉㄜ˙", "ㄒㄧ", "ㄧ",   "ㄧˇ",
      "ㄧㄣ",   "ㄇㄠ",   "ㄩㄣˇ", "ㄗ",     "ㄔˇ", "ㄎㄞ", "ㄅㄢ",
      "ㄅㄢˋ", "ㄉㄚˋ", "ㄋㄚ", "ㄌㄚˊ", "ㄙㄟ", "ㄕㄡ", "ㄉㄧˋ",
      "ㄋㄚˋ", "ㄚˋ",
      // The dictionary has an entry for each Bopomofo symbol.
      "ㄇ", "ㄋ"};

  std::map<std::string, int> words_ = {
      {"a", 10},      {"e", 35},       {"cat", 10},    {"check", 10},
      {"hand", 10},   {"hello", 10},   {"part", 10},   {"test", 10},
      {"tests", 10},  {"to", 10},      {"top", 10},    {"up", 10},
      {"wall", 10},   {"window", 10},  {"windows", 10}, {"app", 20},
      {"gpt", 20},    {"iphone", 20},  {"mp3", 20},    {"setup", 20},
      {"par", 35},    {"e.g.", 35},    {"gp", 50},     {"no", 1},
      {"x86", 1}};
};

TEST_F(MixedInputBufferTest, ChineseSyllables) {
  EXPECT_EQ(type("su3"), "[ㄋㄧˇ]");
  EXPECT_EQ(type("su3cl3"), "[ㄋㄧˇ][ㄏㄠˇ]");
  // The space bar is the first tone.
  EXPECT_EQ(type("g/_"), "[ㄕㄥ]");
  EXPECT_EQ(type("2k7"), "[ㄉㄜ˙]");
}

TEST_F(MixedInputBufferTest, EnglishWords) {
  EXPECT_EQ(type("hello_"), "{hello }");
  EXPECT_EQ(type("hello_check_"), "{hello }{check }");
  // Words that are not in the lexicon are still English.
  EXPECT_EQ(type("zzzz_"), "{zzzz }");
}

TEST_F(MixedInputBufferTest, MixedTyping) {
  EXPECT_EQ(type("su3cl3hello_"), "[ㄋㄧˇ][ㄏㄠˇ]{hello }");
  EXPECT_EQ(type("hello_su3"), "{hello }[ㄋㄧˇ]");
}

TEST_F(MixedInputBufferTest, SyllableMustBeTypedInCanonicalOrder) {
  // w=ㄊ a=ㄇ l=ㄠ l=ㄠ. A lenient reading buffer would collapse this into
  // ㄇㄠ, which is a valid reading.
  ASSERT_TRUE(readings_.count("ㄇㄠ"));
  EXPECT_EQ(type("wall_"), "{wall }");
  // Even when the word is unknown.
  EXPECT_EQ(type("zall_"), "{zall }");
  // Vowel before consonant.
  EXPECT_EQ(type("us3"), "| us3");
}

TEST_F(MixedInputBufferTest, UnknownSyllableIsNotChinese) {
  // ㄋㄧ in the fourth tone is not in the fixture.
  EXPECT_EQ(type("su4"), "| su4");
  EXPECT_EQ(type("su4_"), "{su4 }");
}

TEST_F(MixedInputBufferTest, LoneConsonantIsNotChinese) {
  ASSERT_TRUE(readings_.count("ㄇ"));
  EXPECT_EQ(type("a_"), "{a }");
  EXPECT_EQ(type("s<enter>"), "{s}");
  // Not even when it is not an English word: 1 is ㄅ.
  EXPECT_EQ(type("1_"), "{1 }");
  // ㄗ can stand alone as a syllable.
  EXPECT_EQ(type("y_"), "[ㄗ]");
}

TEST_F(MixedInputBufferTest, AmbiguousTokenFollowsPreviousLanguage) {
  // "up" is also ㄧㄣ.
  EXPECT_EQ(type("up_"), "[ㄧㄣ]");
  EXPECT_EQ(type("su3up_"), "[ㄋㄧˇ][ㄧㄣ]");
  EXPECT_EQ(type("check_up_"), "{check }{up }");
  EXPECT_EQ(type("check_up_up_"), "{check }{up }{up }");
  EXPECT_EQ(type("check_su3up_"), "{check }[ㄋㄧˇ][ㄧㄣ]");
  // With a tone key the token stays pending until the space.
  EXPECT_EQ(type("mp3"), "[ㄩㄣˇ]");
  EXPECT_EQ(type("check_mp3"), "{check } | mp3");
  EXPECT_EQ(type("check_mp3_"), "{check }{mp3 }");
}

TEST_F(MixedInputBufferTest, AlwaysEnglishTier) {
  ASSERT_TRUE(readings_.count("ㄙㄟ"));
  EXPECT_EQ(type("no_"), "{no }");
  EXPECT_EQ(type("su3no_"), "[ㄋㄧˇ]{no }");
  ASSERT_TRUE(readings_.count("ㄌㄚˊ"));
  EXPECT_EQ(type("x86_"), "{x86 }");

  MixedInputBuffer::Options options;
  options.alwaysEnglishTier = 0;
  MixedInputBuffer buffer = makeBuffer(options);
  EXPECT_EQ(TypeKeys(&buffer, "no_"), "[ㄙㄟ]");
}

TEST_F(MixedInputBufferTest, UppercaseIsEnglish) {
  EXPECT_EQ(type("UP_"), "{UP }");
  EXPECT_EQ(type("Up_"), "{Up }");
  EXPECT_EQ(type("su3UP_"), "[ㄋㄧˇ]{UP }");
}

TEST_F(MixedInputBufferTest, SplitsEnglishWordFollowedBySyllable) {
  EXPECT_EQ(type("hellosu3"), "{hello}[ㄋㄧˇ]");
  EXPECT_EQ(type("iPhonesu3"), "{iPhone}[ㄋㄧˇ]");
  EXPECT_EQ(type("hello!su3"), "{hello!}[ㄋㄧˇ]");
  // The longest syllable wins: "test" and ㄋㄧˇ, not "tests" and ㄧˇ.
  EXPECT_EQ(type("testsu3"), "{test}[ㄋㄧˇ]");
}

TEST_F(MixedInputBufferTest, SplitCanBeTurnedOff) {
  MixedInputBuffer::Options options;
  options.splitEnglishPrefix = false;
  MixedInputBuffer buffer = makeBuffer(options);
  EXPECT_EQ(TypeKeys(&buffer, "hellosu3"), "| hellosu3");
}

TEST_F(MixedInputBufferTest, ToneKeySplitsOffUnknownPrefix) {
  // A tone key is a strong enough sign of Bopomofo.
  EXPECT_EQ(type("zzzzsu3"), "{zzzz}[ㄋㄧˇ]");
  EXPECT_EQ(type("zzz2k7"), "{zzz}[ㄉㄜ˙]");
  // The space bar is not: d9 is ㄎㄞ.
  EXPECT_EQ(type("zzzzd9_"), "{zzzzd9 }");

  // A split that leaves a known word in front is preferred, even though the
  // syllable is shorter: without "test", it is "tests" and ㄧˇ.
  words_.erase("test");
  EXPECT_EQ(type("testsu3"), "{tests}[ㄧˇ]");

  MixedInputBuffer::Options options;
  options.splitUnknownPrefixBeforeToneKey = false;
  MixedInputBuffer buffer = makeBuffer(options);
  EXPECT_EQ(TypeKeys(&buffer, "zzzzsu3"), "| zzzzsu3");
}

TEST_F(MixedInputBufferTest, SpaceSplitsOffKnownWordsOnly) {
  // "gp" is in the lexicon, but too rare to count as a known word.
  EXPECT_EQ(type("gpd9_"), "{gpd9 }");

  MixedInputBuffer::Options options;
  options.maxEnglishPrefixTier = 50;
  MixedInputBuffer buffer = makeBuffer(options);
  EXPECT_EQ(TypeKeys(&buffer, "gpd9_"), "{gp}[ㄎㄞ]");

  // "e.g." is listed with its period. Without the entry, "e" is still too
  // short to be split off in front of g.=ㄕㄡ.
  ASSERT_TRUE(readings_.count("ㄕㄡ"));
  EXPECT_EQ(type("e.g._"), "{e.g. }");
  words_.erase("e.g.");
  EXPECT_EQ(type("e.g._"), "{e.g. }");

  options = MixedInputBuffer::Options();
  options.minEnglishPrefixLength = 1;
  MixedInputBuffer lenient = makeBuffer(options);
  EXPECT_EQ(TypeKeys(&lenient, "e.g._"), "{e.}[ㄕㄡ]");
}

TEST_F(MixedInputBufferTest, FirstToneSplit) {
  // d9 is ㄎㄞ.
  EXPECT_EQ(type("appd9_"), "{app}[ㄎㄞ]");
  // One key is enough: u is ㄧ.
  EXPECT_EQ(type("appu_"), "{app}[ㄧ]");
  EXPECT_EQ(type("appu3"), "{app}[ㄧˇ]");
  // But not a consonant that cannot stand alone: s is ㄋ.
  EXPECT_EQ(type("hellos_"), "{hellos }");

  // The price: an unknown word that is a known word plus one letter gets
  // split. y is ㄗ.
  EXPECT_EQ(type("handy_"), "{hand}[ㄗ]");
  // Known words are safe.
  words_["handy"] = 35;
  EXPECT_EQ(type("handy_"), "{handy }");

  MixedInputBuffer::Options options;
  options.minFirstToneSuffixLength = 2;
  MixedInputBuffer buffer = makeBuffer(options);
  EXPECT_EQ(TypeKeys(&buffer, "appu_"), "{appu }");
  EXPECT_EQ(TypeKeys(&buffer, "appd9_"), "{app}[ㄎㄞ]");
}

TEST_F(MixedInputBufferTest, DigitOnlySyllableIsNotSplitOff) {
  // 10 is ㄅㄢ, 104 is ㄅㄢˋ, 284 is ㄉㄚˋ.
  ASSERT_TRUE(readings_.count("ㄅㄢ"));
  EXPECT_EQ(type("top10_"), "{top10 }");
  EXPECT_EQ(type("top104"), "| top104");
  EXPECT_EQ(type("app284"), "| app284");
  EXPECT_EQ(type("app284_"), "{app284 }");
  EXPECT_EQ(type("zzz284"), "| zzz284");

  // On their own the same keys are Chinese.
  EXPECT_EQ(type("104"), "[ㄅㄢˋ]");
  // So is a syllable that mixes digit and letter keys: 2u4 is ㄉㄧˋ.
  EXPECT_EQ(type("app2u4"), "{app}[ㄉㄧˋ]");
}

TEST_F(MixedInputBufferTest, WordFollowedByNumberStaysWhole) {
  // Without the rule: "par" and t3=ㄔˇ.
  ASSERT_TRUE(readings_.count("ㄔˇ"));
  EXPECT_EQ(type("part3"), "| part3");
  EXPECT_EQ(type("part3_"), "{part3 }");
  // Without the rule: "window" and s8=ㄋㄚ.
  ASSERT_TRUE(readings_.count("ㄋㄚ"));
  EXPECT_EQ(type("windows8_"), "{windows8 }");
  // Without the rule: "app" and s84=ㄋㄚˋ.
  ASSERT_TRUE(readings_.count("ㄋㄚˋ"));
  EXPECT_EQ(type("apps84"), "{app}[ㄋㄚˋ]");
  words_["apps"] = 20;
  EXPECT_EQ(type("apps84"), "| apps84");

  // A token whose letters are not a known word has no such protection.
  EXPECT_EQ(type("zzzt3"), "{zzz}[ㄔˇ]");
}

TEST_F(MixedInputBufferTest, NumbersThatAreNotSyllablesAreEnglish) {
  EXPECT_EQ(type("2024_"), "{2024 }");
  EXPECT_EQ(type("37_"), "{37 }");
  EXPECT_EQ(type("3"), "| 3");
}

TEST_F(MixedInputBufferTest, PendingDisplay) {
  MixedInputBuffer buffer = makeBuffer();
  EXPECT_TRUE(buffer.isEmpty());
  EXPECT_EQ(buffer.pendingDisplay(), "");
  EXPECT_FALSE(buffer.pendingIsPossibleSyllable());

  buffer.handleKey('s');
  EXPECT_FALSE(buffer.isEmpty());
  EXPECT_EQ(buffer.pendingKeys(), "s");
  EXPECT_EQ(buffer.pendingDisplay(), "ㄋ");
  EXPECT_TRUE(buffer.pendingIsPossibleSyllable());

  buffer.handleKey('u');
  EXPECT_EQ(buffer.pendingDisplay(), "ㄋㄧ");

  // A second medial: no longer a syllable.
  buffer.handleKey('u');
  EXPECT_EQ(buffer.pendingDisplay(), "suu");
  EXPECT_FALSE(buffer.pendingIsPossibleSyllable());

  // Keys with a tone that are still pending were judged not to be Chinese.
  buffer.clear();
  buffer.handleKey('s');
  buffer.handleKey('u');
  buffer.handleKey('4');
  EXPECT_EQ(buffer.pendingKeys(), "su4");
  EXPECT_EQ(buffer.pendingDisplay(), "su4");
  EXPECT_FALSE(buffer.pendingIsPossibleSyllable());

  // Uppercase letters are never Bopomofo.
  buffer.clear();
  buffer.handleKey('S');
  EXPECT_EQ(buffer.pendingDisplay(), "S");
}

TEST_F(MixedInputBufferTest, Backspace) {
  MixedInputBuffer buffer = makeBuffer();
  EXPECT_FALSE(buffer.backspace());

  buffer.handleKey('s');
  buffer.handleKey('u');
  buffer.handleKey('u');
  EXPECT_TRUE(buffer.backspace());
  EXPECT_EQ(buffer.pendingKeys(), "su");

  MixedInputBuffer::Result result = buffer.handleKey('3');
  ASSERT_EQ(result.segments.size(), 1u);
  EXPECT_EQ(result.segments[0].text, "ㄋㄧˇ");
  EXPECT_TRUE(buffer.isEmpty());
  EXPECT_FALSE(buffer.backspace());
}

TEST_F(MixedInputBufferTest, Finish) {
  MixedInputBuffer buffer = makeBuffer();
  EXPECT_FALSE(buffer.finish().handled);

  // No space is added.
  EXPECT_EQ(type("hello<enter>"), "{hello}");
  // The keys come out as typed, even if they could be a syllable: vu is ㄒㄧ,
  // which the space bar would take as Chinese.
  ASSERT_TRUE(readings_.count("ㄒㄧ"));
  EXPECT_EQ(type("vu_"), "[ㄒㄧ]");
  EXPECT_EQ(type("vu<enter>"), "{vu}");
  EXPECT_EQ(type("hellosu3cl<enter>"), "{hello}[ㄋㄧˇ]{cl}");
  // Nor are they split.
  EXPECT_EQ(type("appd9<enter>"), "{appd9}");
}

TEST_F(MixedInputBufferTest, KeysThatAreNotHandled) {
  MixedInputBuffer buffer = makeBuffer();

  // A space with nothing pending belongs to the key handler.
  EXPECT_FALSE(buffer.handleKey(' ').handled);
  // So do keys that are not printable ASCII.
  EXPECT_FALSE(buffer.handleKey('\r').handled);
  EXPECT_FALSE(buffer.handleKey('\x1b').handled);
  EXPECT_FALSE(buffer.handleKey('\x7f').handled);
  EXPECT_FALSE(buffer.handleKey(static_cast<char>(0xe4)).handled);
  EXPECT_TRUE(buffer.isEmpty());

  EXPECT_TRUE(buffer.handleKey('s').handled);
  EXPECT_TRUE(buffer.handleKey(' ').handled);
}

TEST_F(MixedInputBufferTest, ClearAndResetContext) {
  MixedInputBuffer buffer = makeBuffer();
  EXPECT_EQ(TypeKeys(&buffer, "check_"), "{check }");
  // The previous token is English.
  EXPECT_EQ(TypeKeys(&buffer, "up_"), "{up }");

  buffer.resetContext();
  EXPECT_EQ(TypeKeys(&buffer, "up_"), "[ㄧㄣ]");

  EXPECT_EQ(TypeKeys(&buffer, "check_he"), "{check } | he");
  buffer.clear();
  EXPECT_TRUE(buffer.isEmpty());
  EXPECT_EQ(TypeKeys(&buffer, "up_"), "[ㄧㄣ]");
}

TEST_F(MixedInputBufferTest, WorksWithoutCallbacks) {
  MixedInputBuffer buffer(BopomofoKeyboardLayout::StandardLayout(), nullptr,
                          nullptr);
  EXPECT_EQ(TypeKeys(&buffer, "su3"), "| su3");
  EXPECT_EQ(TypeKeys(&buffer, "_"), "{su3 }");
}

TEST(MixedInputLayoutTest, SupportsLayout) {
  EXPECT_TRUE(
      MixedInputBuffer::SupportsLayout(BopomofoKeyboardLayout::StandardLayout()));
  EXPECT_TRUE(
      MixedInputBuffer::SupportsLayout(BopomofoKeyboardLayout::ETenLayout()));
  EXPECT_TRUE(
      MixedInputBuffer::SupportsLayout(BopomofoKeyboardLayout::IBMLayout()));

  // In these layouts a key can stand for several components.
  EXPECT_FALSE(
      MixedInputBuffer::SupportsLayout(BopomofoKeyboardLayout::HsuLayout()));
  EXPECT_FALSE(
      MixedInputBuffer::SupportsLayout(BopomofoKeyboardLayout::ETen26Layout()));
  EXPECT_FALSE(MixedInputBuffer::SupportsLayout(
      BopomofoKeyboardLayout::HanyuPinyinLayout()));
  EXPECT_FALSE(MixedInputBuffer::SupportsLayout(nullptr));
}

// Runs data/test-cases.txt against the real reading table and lexicon.
TEST(MixedInputDataTest, TestCases) {
  const std::string dir = MIXED_INPUT_DATA_DIR;

  ReadingTable readings;
  ASSERT_TRUE(LoadReadingTable(dir + "/valid-readings.txt", &readings));
  ASSERT_GT(readings.size(), 1000u);

  EnglishLexicon lexicon;
  ASSERT_TRUE(lexicon.load(dir + "/english-words.txt"));
  ASSERT_GT(lexicon.size(), 50000u);

  std::ifstream stream(dir + "/test-cases.txt");
  ASSERT_TRUE(stream.is_open());

  const std::string separator = " => ";
  std::string line;
  int lineNumber = 0;
  int caseCount = 0;
  while (std::getline(stream, line)) {
    ++lineNumber;
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty() || line[0] == '#') {
      continue;
    }

    size_t pos = line.find(separator);
    ASSERT_NE(pos, std::string::npos)
        << "test-cases.txt line " << lineNumber << " has no \" => \"";
    std::string keys = line.substr(0, pos);
    std::string expected = line.substr(pos + separator.size());

    MixedInputBuffer buffer(
        BopomofoKeyboardLayout::StandardLayout(),
        [&readings](const std::string& reading) {
          return readings.count(reading) > 0;
        },
        [&lexicon](const std::string& word) { return lexicon.tier(word); });
    EXPECT_EQ(TypeKeys(&buffer, keys), expected)
        << "test-cases.txt line " << lineNumber << ": " << keys;
    ++caseCount;
  }
  EXPECT_GT(caseCount, 50);
}

}  // namespace McBopomofo
