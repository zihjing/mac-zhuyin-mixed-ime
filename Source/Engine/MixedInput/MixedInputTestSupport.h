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

// Helpers shared by the mixed-input tests and the command line tool. They
// are not part of the input method itself.

#ifndef SRC_ENGINE_MIXEDINPUT_MIXEDINPUTTESTSUPPORT_H_
#define SRC_ENGINE_MIXEDINPUT_MIXEDINPUTTESTSUPPORT_H_

#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "MixedInputBuffer.h"

namespace McBopomofo {
namespace MixedInputTestSupport {

struct ReadingInfo {
  // True if a commonly used (Big5) character has the reading.
  bool common = false;
  // A character that has the reading.
  std::string example;
};

using ReadingTable = std::unordered_map<std::string, ReadingInfo>;

inline std::vector<std::string> SplitTabs(const std::string& line) {
  std::vector<std::string> fields;
  size_t start = 0;
  while (true) {
    size_t tab = line.find('\t', start);
    if (tab == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, tab - start));
    start = tab + 1;
  }
  return fields;
}

// Loads data/valid-readings.txt. Returns false if the file cannot be opened.
inline bool LoadReadingTable(const std::string& path, ReadingTable* table) {
  std::ifstream stream(path);
  if (!stream.is_open()) {
    return false;
  }
  std::string line;
  while (std::getline(stream, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty() || line[0] == '#') {
      continue;
    }
    std::vector<std::string> fields = SplitTabs(line);
    ReadingInfo info;
    if (fields.size() > 1) {
      info.common = fields[1] == "1";
    }
    if (fields.size() > 2) {
      info.example = fields[2];
    }
    (*table)[fields[0]] = info;
  }
  return true;
}

// Renders what the buffer decided as text: readings as [ㄋㄧˇ] and English as
// {hello }, so that spaces are visible.
inline std::string RenderSegments(
    const std::vector<MixedInputBuffer::Segment>& segments) {
  std::string out;
  for (const auto& segment : segments) {
    if (segment.type == MixedInputBuffer::SegmentType::kReading) {
      out += "[" + segment.text + "]";
    } else {
      out += "{" + segment.text + "}";
    }
  }
  return out;
}

// Types a key specification into the buffer and renders the outcome.
//
// In the specification every character is a key, except:
//   _        the space bar
//   <bs>     Backspace
//   <enter>  Enter (ends the composition)
//
// The outcome is the rendered segments, followed by "| " and the pending
// display if keys are still pending. For example:
//   su3cl3    ->  [ㄋㄧˇ][ㄏㄠˇ]
//   hello_    ->  {hello }
//   su3cl     ->  [ㄋㄧˇ] | ㄏㄠ
inline std::string TypeKeys(MixedInputBuffer* buffer, const std::string& spec) {
  std::vector<MixedInputBuffer::Segment> segments;
  auto append = [&segments](const MixedInputBuffer::Result& result) {
    segments.insert(segments.end(), result.segments.begin(),
                    result.segments.end());
  };

  size_t i = 0;
  while (i < spec.size()) {
    if (spec.compare(i, 4, "<bs>") == 0) {
      buffer->backspace();
      i += 4;
      continue;
    }
    if (spec.compare(i, 7, "<enter>") == 0) {
      append(buffer->finish());
      i += 7;
      continue;
    }
    char key = spec[i] == '_' ? ' ' : spec[i];
    MixedInputBuffer::Result result = buffer->handleKey(key);
    if (!result.handled && key == ' ') {
      // A space the buffer does not want is output by the key handler.
      segments.push_back({MixedInputBuffer::SegmentType::kEnglish, " "});
    }
    append(result);
    ++i;
  }

  std::string out = RenderSegments(segments);
  if (!buffer->isEmpty()) {
    if (!out.empty()) {
      out += " ";
    }
    out += "| " + buffer->pendingDisplay();
  }
  return out;
}

}  // namespace MixedInputTestSupport
}  // namespace McBopomofo

#endif  // SRC_ENGINE_MIXEDINPUT_MIXEDINPUTTESTSUPPORT_H_
