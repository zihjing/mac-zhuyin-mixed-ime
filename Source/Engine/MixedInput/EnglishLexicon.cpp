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

#include "EnglishLexicon.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>

namespace McBopomofo {

bool EnglishLexicon::load(const std::string& path) {
  std::ifstream stream(path);
  if (!stream.is_open()) {
    return false;
  }
  load(stream);
  return true;
}

void EnglishLexicon::load(std::istream& stream) {
  std::string line;
  while (std::getline(stream, line)) {
    // Tolerate Windows line endings.
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty() || line[0] == '#') {
      continue;
    }

    size_t tab = line.find('\t');
    if (tab == std::string::npos) {
      add(line);
      continue;
    }

    int tier = std::atoi(line.c_str() + tab + 1);
    add(line.substr(0, tab), tier > 0 ? tier : kDefaultTier);
  }
}

void EnglishLexicon::add(const std::string& word, int tier) {
  if (word.empty()) {
    return;
  }
  auto clamped = static_cast<unsigned char>(std::clamp(tier, 1, kAnyTier));
  auto [iter, inserted] = words_.try_emplace(word, clamped);
  if (!inserted && clamped < iter->second) {
    iter->second = clamped;
  }
}

bool EnglishLexicon::contains(const std::string& word, int maxTier) const {
  auto iter = words_.find(word);
  return iter != words_.end() && iter->second <= maxTier;
}

int EnglishLexicon::tier(const std::string& word) const {
  auto iter = words_.find(word);
  return iter == words_.end() ? -1 : iter->second;
}

}  // namespace McBopomofo
