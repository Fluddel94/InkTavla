#include "widgets/db/stations.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cstring>

namespace widgets::db {
namespace {

// The form both a name and the query are compared in: lower case letters and
// digits, single spaces between words. Umlauts and their spellings with "e"
// become the plain vowel on both sides ("München", "Muenchen" and "Munchen"
// all give "munchen"; "Soest" gives "sost" on both sides as well), and the
// word "Hauptbahnhof" becomes "hbf".
std::string fold(std::string_view text) {
  std::string out;
  auto letter = [&](char c) {
    const char last = out.empty() ? ' ' : out.back();
    if (c == 'e' && (last == 'a' || last == 'o' || last == 'u')) return;
    out += c;
  };
  for (size_t i = 0; i < text.size(); ++i) {
    const auto c = static_cast<unsigned char>(text[i]);
    if (c >= 'A' && c <= 'Z') {
      letter(static_cast<char>(c - 'A' + 'a'));
    } else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
      letter(static_cast<char>(c));
    } else if (c == 0xC3 && i + 1 < text.size()) {
      // Latin-1 letters in UTF-8 (U+00C0..U+00FF): their base letter.
      static const char kBase[] = "aaaaaaaceeeeiiiidnooooo/ouuuuyps";
      const auto d = static_cast<unsigned char>(text[++i]);
      const char base = d == 0xBF ? 'y' : kBase[d & 0x1F];  // upper and lower case alike
      if (d >= 0x80 && d <= 0xBF && base != '/' && base != 'p') {
        if (d == 0x9F) {  // "ß"
          out += "ss";
        } else {
          letter(base);
        }
      } else if (!out.empty() && out.back() != ' ') {
        out += ' ';
      }
    } else if (!out.empty() && out.back() != ' ') {
      out += ' ';  // space, "-", "(", "/", "." and anything else
    }
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  // "Hauptbahnhof" is "Hbf" (most names say "Hbf", some "Hauptbahnhof").
  static const std::string kLong = "hauptbahnhof";
  for (size_t at = out.find(kLong); at != std::string::npos; at = out.find(kLong, at + 3)) {
    const size_t end = at + kLong.size();
    if ((at == 0 || out[at - 1] == ' ') && (end == out.size() || out[end] == ' '))
      out.replace(at, kLong.size(), "hbf");
  }
  return out;
}

bool wordStart(const std::string& text, size_t at) { return at == 0 || text[at - 1] == ' '; }

// 0 the name itself, 1 begins with the query, 2 every word begins a word of
// the name, 3 every word is part of it; -1 no hit.
int matchLevel(const std::string& name, const std::string& query,
               const std::vector<std::string>& words) {
  if (name == query) return 0;
  if (name.compare(0, query.size(), query) == 0) return 1;
  int level = 2;
  for (const auto& word : words) {
    bool any = false;
    bool start = false;
    for (size_t at = name.find(word); at != std::string::npos; at = name.find(word, at + 1)) {
      any = true;
      if (wordStart(name, at)) {
        start = true;
        break;
      }
    }
    if (!any) return -1;
    if (!start) level = 3;
  }
  return level;
}

struct Line {
  std::string_view eva;
  char category;
  std::string_view name;
};

// The next line of list from pos; false at the end.
bool nextLine(const char* list, size_t& pos, Line& line) {
  const char* start = list + pos;
  if (*start == '\0') return false;
  const char* end = std::strchr(start, '\n');
  if (end == nullptr) end = start + std::strlen(start);
  pos = static_cast<size_t>(end - list) + (*end == '\n' ? 1 : 0);
  const std::string_view text(start, static_cast<size_t>(end - start));
  const size_t first = text.find(';');
  const size_t second = first == std::string_view::npos ? first : text.find(';', first + 1);
  if (second != first + 2) return nextLine(list, pos, line);  // not "EVA;c;name": skipped
  line = {text.substr(0, first), text[first + 1], text.substr(second + 1)};
  return true;
}

}  // namespace

std::vector<StationHit> searchStations(std::string_view query, size_t max_hits, const char* list) {
  std::vector<StationHit> hits;
  std::string q = fold(query);
  Line line;
  size_t pos = 0;
  if (q.size() == 7 &&
      std::all_of(q.begin(), q.end(), [](char c) { return c >= '0' && c <= '9'; })) {
    while (nextLine(list, pos, line)) {
      if (line.eva == q) return {{std::string(line.eva), std::string(line.name)}};
    }
    return hits;
  }
  std::vector<std::string> words;
  for (size_t start = 0; start < q.size();) {
    size_t end = q.find(' ', start);
    if (end == std::string::npos) end = q.size();
    words.push_back(q.substr(start, end - start));
    start = end + 1;
  }
  if (q.size() < 2) return hits;

  struct Candidate {
    int rank;  // level, then category
    size_t length;
    size_t at;
  };
  std::vector<Candidate> found;
  for (size_t at = pos; nextLine(list, pos, line); at = pos) {
    const int level = matchLevel(fold(line.name), q, words);
    if (level < 0) continue;
    const int category = line.category >= '1' && line.category <= '7' ? line.category - '0' : 8;
    found.push_back({level * 10 + category, line.name.size(), at});
  }
  const size_t n = std::min(max_hits, found.size());
  std::partial_sort(found.begin(), found.begin() + static_cast<std::ptrdiff_t>(n), found.end(),
                    [](const Candidate& a, const Candidate& b) {
                      return a.rank != b.rank       ? a.rank < b.rank
                             : a.length != b.length ? a.length < b.length
                                                    : a.at < b.at;
                    });
  for (size_t i = 0; i < n; ++i) {
    pos = found[i].at;
    nextLine(list, pos, line);
    hits.push_back({std::string(line.eva), std::string(line.name)});
  }
  return hits;
}

std::string stationsJson(const std::vector<StationHit>& hits) {
  JsonDocument out;
  JsonArray array = out.to<JsonArray>();
  for (const auto& hit : hits) {
    JsonObject o = array.add<JsonObject>();
    o["eva"] = hit.eva;
    o["name"] = hit.name;
  }
  std::string text;
  serializeJson(out, text);
  return text;
}

}  // namespace widgets::db
