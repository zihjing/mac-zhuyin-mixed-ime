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

#include <sstream>
#include <string>

#include "EnglishLexicon.h"
#include "gtest/gtest.h"

namespace McBopomofo {

TEST(EnglishLexiconTest, EmptyLexicon) {
  EnglishLexicon lexicon;
  EXPECT_EQ(lexicon.size(), 0u);
  EXPECT_FALSE(lexicon.contains("hello"));
  EXPECT_EQ(lexicon.tier("hello"), -1);
}

TEST(EnglishLexiconTest, AddAndLookUp) {
  EnglishLexicon lexicon;
  lexicon.add("hello", 10);
  lexicon.add("gp", 50);
  lexicon.add("app");
  lexicon.add("");

  EXPECT_EQ(lexicon.size(), 3u);
  EXPECT_TRUE(lexicon.contains("hello"));
  EXPECT_EQ(lexicon.tier("hello"), 10);
  EXPECT_EQ(lexicon.tier("app"), EnglishLexicon::kDefaultTier);

  EXPECT_TRUE(lexicon.contains("gp"));
  EXPECT_TRUE(lexicon.contains("gp", 50));
  EXPECT_FALSE(lexicon.contains("gp", 35));

  // Lookups are exact: callers pass lowercase words.
  EXPECT_FALSE(lexicon.contains("Hello"));
}

TEST(EnglishLexiconTest, LowestTierIsKept) {
  EnglishLexicon lexicon;
  lexicon.add("no", 10);
  lexicon.add("no", 1);
  EXPECT_EQ(lexicon.tier("no"), 1);
  lexicon.add("no", 35);
  EXPECT_EQ(lexicon.tier("no"), 1);
  EXPECT_EQ(lexicon.size(), 1u);
}

TEST(EnglishLexiconTest, LoadFromStream) {
  std::istringstream stream(
      "# a comment\n"
      "hello\t10\n"
      "\n"
      "app\n"
      "don't\t20\r\n"
      "odd\tnot-a-number\n");

  EnglishLexicon lexicon;
  lexicon.load(stream);
  EXPECT_EQ(lexicon.size(), 4u);
  EXPECT_EQ(lexicon.tier("hello"), 10);
  EXPECT_EQ(lexicon.tier("app"), EnglishLexicon::kDefaultTier);
  // Windows line endings are tolerated.
  EXPECT_EQ(lexicon.tier("don't"), 20);
  EXPECT_EQ(lexicon.tier("odd"), EnglishLexicon::kDefaultTier);
  EXPECT_FALSE(lexicon.contains("# a comment"));
}

TEST(EnglishLexiconTest, LoadMissingFile) {
  EnglishLexicon lexicon;
  EXPECT_FALSE(lexicon.load("no-such-directory/no-such-file.txt"));
  EXPECT_EQ(lexicon.size(), 0u);
}

TEST(EnglishLexiconTest, LoadShippedLexicon) {
  EnglishLexicon lexicon;
  ASSERT_TRUE(lexicon.load(std::string(MIXED_INPUT_DATA_DIR) +
                           "/english-words.txt"));
  EXPECT_GT(lexicon.size(), 50000u);

  // Common words have a low tier.
  EXPECT_EQ(lexicon.tier("hello"), 10);
  EXPECT_TRUE(lexicon.contains("don't"));
  // From english-extra.txt.
  EXPECT_TRUE(lexicon.contains("iphone", 20));
  EXPECT_EQ(lexicon.tier("no"), 1);
  // Possessives are left out.
  EXPECT_FALSE(lexicon.contains("dog's"));
}

}  // namespace McBopomofo
