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

#ifndef SRC_ENGINE_MIXEDINPUT_ENGLISHLEXICON_H_
#define SRC_ENGINE_MIXEDINPUT_ENGLISHLEXICON_H_

#include <cstddef>
#include <istream>
#include <string>
#include <unordered_map>

namespace McBopomofo {

// A set of known English words, each with a tier that tells how common the
// word is. Lower tiers are more common. The tiers follow the SCOWL sizes:
// 10 holds the most common words, 50 is the largest size we ship.
//
// The file format is one word per line, lowercase, optionally followed by a
// tab and the tier. Lines that start with # are comments.
class EnglishLexicon {
 public:
  static constexpr int kDefaultTier = 20;
  static constexpr int kAnyTier = 255;

  // Returns false if the file cannot be opened. Words are added to whatever
  // the lexicon already holds.
  bool load(const std::string& path);

  void load(std::istream& stream);

  // Adds a word. If the word is already present, the lower tier is kept.
  void add(const std::string& word, int tier = kDefaultTier);

  // True if the lowercase word is present with a tier no higher than maxTier.
  bool contains(const std::string& word, int maxTier = kAnyTier) const;

  // The tier of the word, or -1 if the word is absent.
  int tier(const std::string& word) const;

  size_t size() const { return words_.size(); }

 private:
  std::unordered_map<std::string, unsigned char> words_;
};

}  // namespace McBopomofo

#endif  // SRC_ENGINE_MIXEDINPUT_ENGLISHLEXICON_H_
