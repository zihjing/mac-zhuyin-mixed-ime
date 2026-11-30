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

// A command line tool for trying out the mixed-input rules without the input
// method. Output is UTF-8.
//
//   MixedInputTool type <data dir> <output file> <keys> [<keys> ...]
//     Types each key specification into a fresh buffer and writes the
//     outcome. See MixedInputTestSupport.h for the notation.
//
//   MixedInputTool collisions <data dir> <output file>
//     Lists every English word in the lexicon that, typed on its own and
//     followed by a space, comes out as Chinese.
//
//   MixedInputTool probe <data dir> <output file> <word list file>
//     The same for the words in a file, one per line. Use it with words that
//     are not in the lexicon to see how unknown words fare.

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "EnglishLexicon.h"
#include "MixedInputBuffer.h"
#include "MixedInputTestSupport.h"

namespace {

using McBopomofo::EnglishLexicon;
using McBopomofo::MixedInputBuffer;
using McBopomofo::MixedInputTestSupport::LoadReadingTable;
using McBopomofo::MixedInputTestSupport::ReadingTable;
using McBopomofo::MixedInputTestSupport::TypeKeys;

struct Data {
  ReadingTable readings;
  EnglishLexicon lexicon;
  std::vector<std::string> words;

  bool load(const std::string& dir) {
    if (!LoadReadingTable(dir + "/valid-readings.txt", &readings)) {
      std::cerr << "Cannot open " << dir << "/valid-readings.txt\n";
      return false;
    }
    std::string lexiconPath = dir + "/english-words.txt";
    if (!lexicon.load(lexiconPath)) {
      std::cerr << "Cannot open " << lexiconPath << "\n";
      return false;
    }

    std::ifstream stream(lexiconPath);
    std::string line;
    while (std::getline(stream, line)) {
      if (line.empty() || line[0] == '#') {
        continue;
      }
      words.push_back(line.substr(0, line.find('\t')));
    }
    return true;
  }

  MixedInputBuffer makeBuffer() const {
    // For experiments: MIXED_INPUT_MAX_PREFIX_TIER overrides the option.
    MixedInputBuffer::Options options;
    if (const char* tier = std::getenv("MIXED_INPUT_MAX_PREFIX_TIER")) {
      options.maxEnglishPrefixTier = std::atoi(tier);
    }
    return MixedInputBuffer(
        Formosa::Mandarin::BopomofoKeyboardLayout::StandardLayout(),
        [this](const std::string& reading) {
          return readings.count(reading) > 0;
        },
        [this](const std::string& word) { return lexicon.tier(word); },
        options);
  }
};

std::vector<std::string> ReadLines(const std::string& path) {
  std::vector<std::string> lines;
  std::ifstream stream(path);
  std::string line;
  while (std::getline(stream, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (!line.empty() && line[0] != '#') {
      lines.push_back(line);
    }
  }
  return lines;
}

int RunType(const Data& data, std::ostream& out,
            const std::vector<std::string>& specs) {
  for (const std::string& spec : specs) {
    MixedInputBuffer buffer = data.makeBuffer();
    out << spec << " => " << TypeKeys(&buffer, spec) << "\n";
  }
  return 0;
}

// Types each word, followed by a space, into a fresh buffer and lists the
// words that do not come out as plain English.
int RunWords(const Data& data, std::ostream& out,
             const std::vector<std::string>& words) {
  out << "word\ttier\toutcome\tcommon\texample\n";
  size_t count = 0;
  for (const std::string& word : words) {
    // The underscore stands for the space bar in a key specification, so a
    // word that contains one cannot be typed this way. None do.
    if (word.find('_') != std::string::npos ||
        word.find('<') != std::string::npos) {
      continue;
    }

    MixedInputBuffer buffer = data.makeBuffer();
    std::string outcome = TypeKeys(&buffer, word + "_");
    size_t open = outcome.find('[');
    if (open == std::string::npos) {
      continue;
    }

    size_t close = outcome.find(']', open);
    std::string reading = outcome.substr(open + 1, close - open - 1);
    auto iter = data.readings.find(reading);
    bool common = iter != data.readings.end() && iter->second.common;
    std::string example = iter != data.readings.end() ? iter->second.example : "";
    out << word << "\t" << data.lexicon.tier(word) << "\t" << outcome << "\t"
        << (common ? 1 : 0) << "\t" << example << "\n";
    ++count;
  }
  std::cerr << count << " of " << words.size()
            << " words come out with Chinese in them\n";
  return 0;
}

int Usage() {
  std::cerr
      << "Usage:\n"
      << "  MixedInputTool type <data dir> <output file> <keys> [<keys> ...]\n"
      << "  MixedInputTool collisions <data dir> <output file>\n"
      << "  MixedInputTool probe <data dir> <output file> <word list file>\n";
  return 2;
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc < 4) {
    return Usage();
  }

  std::string command = argv[1];
  Data data;
  if (!data.load(argv[2])) {
    return 1;
  }

  std::ofstream out(argv[3], std::ios::binary);
  if (!out.is_open()) {
    std::cerr << "Cannot write " << argv[3] << "\n";
    return 1;
  }

  if (command == "type" && argc >= 5) {
    return RunType(data, out, std::vector<std::string>(argv + 4, argv + argc));
  }
  if (command == "collisions") {
    return RunWords(data, out, data.words);
  }
  if (command == "probe" && argc >= 5) {
    return RunWords(data, out, ReadLines(argv[4]));
  }
  return Usage();
}
