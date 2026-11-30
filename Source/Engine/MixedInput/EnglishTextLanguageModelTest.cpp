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

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "EnglishTextLanguageModel.h"
#include "gtest/gtest.h"
#include "reading_grid.h"

namespace McBopomofo {

namespace {

using Formosa::Gramambular2::LanguageModel;
using Formosa::Gramambular2::ReadingGrid;

// A tiny dictionary: two characters and the phrase they form.
class FakeLanguageModel : public LanguageModel {
 public:
  FakeLanguageModel() {
    data_["ㄋㄧˇ"] = {{"你", -3.0}, {"擬", -6.0}};
    data_["ㄏㄠˇ"] = {{"好", -3.0}};
    data_["ㄋㄧˇ-ㄏㄠˇ"] = {{"你好", -4.0}};
  }

  std::vector<Unigram> getUnigrams(const std::string& reading) override {
    std::vector<Unigram> unigrams;
    auto it = data_.find(reading);
    if (it != data_.end()) {
      for (const auto& [value, score] : it->second) {
        unigrams.emplace_back(value, score);
      }
    }
    return unigrams;
  }

  bool hasUnigrams(const std::string& reading) override {
    return data_.count(reading) > 0;
  }

 private:
  std::map<std::string, std::vector<std::pair<std::string, double>>> data_;
};

std::string Join(const std::vector<std::string>& parts) {
  std::string joined;
  for (const auto& part : parts) {
    joined += part;
  }
  return joined;
}

void InsertEnglish(ReadingGrid* grid, const std::string& text) {
  for (char c : text) {
    ASSERT_TRUE(
        grid->insertReading(EnglishTextLanguageModel::ReadingForCharacter(c)))
        << "character: " << c;
  }
}

}  // namespace

TEST(EnglishTextLanguageModelTest, ReadingsRoundTrip) {
  for (int c = 0x20; c <= 0x7e; ++c) {
    std::string reading =
        EnglishTextLanguageModel::ReadingForCharacter(static_cast<char>(c));
    ASSERT_FALSE(reading.empty());
    // The separator the key handler uses must never appear in a reading.
    EXPECT_EQ(reading.find('-'), std::string::npos) << reading;
    auto decoded = EnglishTextLanguageModel::CharacterForReading(reading);
    ASSERT_TRUE(decoded.has_value()) << reading;
    EXPECT_EQ(*decoded, static_cast<char>(c));
  }
}

TEST(EnglishTextLanguageModelTest, RejectsWhatIsNotOurs) {
  EXPECT_EQ(EnglishTextLanguageModel::ReadingForCharacter('\n'), "");
  EXPECT_EQ(EnglishTextLanguageModel::ReadingForCharacter('\x7f'), "");

  EXPECT_FALSE(EnglishTextLanguageModel::IsEnglishReading(""));
  EXPECT_FALSE(EnglishTextLanguageModel::IsEnglishReading("ㄋㄧˇ"));
  EXPECT_FALSE(EnglishTextLanguageModel::IsEnglishReading("_mixed_english_"));
  EXPECT_FALSE(EnglishTextLanguageModel::IsEnglishReading("_mixed_english_6"));
  EXPECT_FALSE(
      EnglishTextLanguageModel::IsEnglishReading("_mixed_english_zz"));
  // Control characters are not representable.
  EXPECT_FALSE(
      EnglishTextLanguageModel::IsEnglishReading("_mixed_english_0a"));
  // Two readings joined by the grid when it looks for phrases.
  EXPECT_FALSE(EnglishTextLanguageModel::IsEnglishReading(
      "_mixed_english_68-_mixed_english_69"));
  EXPECT_FALSE(
      EnglishTextLanguageModel::IsEnglishReading("_mixed_english_68-ㄋㄧˇ"));
}

TEST(EnglishTextLanguageModelTest, PassesOtherReadingsThrough) {
  FakeLanguageModel fake;
  EnglishTextLanguageModel lm(&fake);

  EXPECT_TRUE(lm.hasUnigrams("ㄋㄧˇ"));
  ASSERT_EQ(lm.getUnigrams("ㄋㄧˇ").size(), 2u);
  EXPECT_EQ(lm.getUnigrams("ㄋㄧˇ")[0].value(), "你");
  EXPECT_FALSE(lm.hasUnigrams("ㄅㄚ"));
  EXPECT_TRUE(lm.getUnigrams("ㄅㄚ").empty());

  std::string h = EnglishTextLanguageModel::ReadingForCharacter('h');
  EXPECT_TRUE(lm.hasUnigrams(h));
  ASSERT_EQ(lm.getUnigrams(h).size(), 1u);
  EXPECT_EQ(lm.getUnigrams(h)[0].value(), "h");

  std::string joined = h + "-" + h;
  EXPECT_FALSE(lm.hasUnigrams(joined));
  EXPECT_TRUE(lm.getUnigrams(joined).empty());
}

TEST(EnglishTextLanguageModelTest, WorksWithoutAWrappedModel) {
  EnglishTextLanguageModel lm(nullptr);
  EXPECT_FALSE(lm.hasUnigrams("ㄋㄧˇ"));
  EXPECT_TRUE(lm.getUnigrams("ㄋㄧˇ").empty());
  EXPECT_TRUE(
      lm.hasUnigrams(EnglishTextLanguageModel::ReadingForCharacter(' ')));
}

TEST(EnglishTextLanguageModelTest, EnglishAndChineseShareTheGrid) {
  FakeLanguageModel fake;
  ReadingGrid grid(std::make_shared<EnglishTextLanguageModel>(&fake));
  grid.setReadingSeparator("-");

  ASSERT_TRUE(grid.insertReading("ㄋㄧˇ"));
  ASSERT_TRUE(grid.insertReading("ㄏㄠˇ"));
  InsertEnglish(&grid, "hello ");
  ASSERT_TRUE(grid.insertReading("ㄋㄧˇ"));

  EXPECT_EQ(grid.length(), 9u);
  EXPECT_EQ(grid.cursor(), 9u);
  // The phrase is still found, and the English is kept as typed.
  EXPECT_EQ(Join(grid.walk().valuesAsStrings()), "你好hello 你");
}

TEST(EnglishTextLanguageModelTest, EnglishIsEditedCharacterByCharacter) {
  FakeLanguageModel fake;
  ReadingGrid grid(std::make_shared<EnglishTextLanguageModel>(&fake));
  grid.setReadingSeparator("-");

  ASSERT_TRUE(grid.insertReading("ㄋㄧˇ"));
  InsertEnglish(&grid, "e-mail");
  EXPECT_EQ(Join(grid.walk().valuesAsStrings()), "你e-mail");

  ASSERT_TRUE(grid.deleteReadingBeforeCursor());
  EXPECT_EQ(Join(grid.walk().valuesAsStrings()), "你e-mai");

  // Insert in the middle of the English.
  grid.setCursor(2);
  InsertEnglish(&grid, "X");
  EXPECT_EQ(Join(grid.walk().valuesAsStrings()), "你eX-mai");

  // An English character offers itself as its only candidate.
  auto candidates = grid.candidatesAt(1);
  ASSERT_EQ(candidates.size(), 1u);
  EXPECT_EQ(candidates[0].value, "e");
}

TEST(EnglishTextLanguageModelTest, ALongRunOfEnglishStaysIntact) {
  FakeLanguageModel fake;
  ReadingGrid grid(std::make_shared<EnglishTextLanguageModel>(&fake));
  grid.setReadingSeparator("-");

  std::string text;
  for (int i = 0; i < 40; ++i) {
    text += "The quick brown fox. ";
  }
  InsertEnglish(&grid, text);
  EXPECT_EQ(Join(grid.walk().valuesAsStrings()), text);
}

}  // namespace McBopomofo
