#include "widgets/db/departures.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdio>
#include <cstring>
#include <map>

#include "core/time.h"
#include "ui/text.h"

namespace widgets::db {

namespace {

constexpr int64_t kSecondsPerDay = 86400;

// Two digits at text[0..1]; -1 if not.
int twoDigits(const char* text) {
  if (text[0] < '0' || text[0] > '9' || text[1] < '0' || text[1] > '9') return -1;
  return (text[0] - '0') * 10 + (text[1] - '0');
}

bool kindOf(const char* type, Kind& kind) {
  if (type == nullptr) return false;
  if (std::strcmp(type, "CITY_TRAIN") == 0) {
    kind = Kind::kSuburban;
  } else if (std::strcmp(type, "REGIONAL_TRAIN") == 0) {
    kind = Kind::kRegional;
  } else if (std::strcmp(type, "HIGH_SPEED_TRAIN") == 0 ||
             std::strcmp(type, "INTERCITY_TRAIN") == 0 ||
             std::strcmp(type, "INTER_REGIONAL_TRAIN") == 0) {
    kind = Kind::kLongDistance;
  } else {
    return false;  // a kind of transport the widget does not show
  }
  return true;
}

bool chosen(Kind kind, const Config& config) {
  switch (kind) {
    case Kind::kLongDistance:
      return config.long_distance;
    case Kind::kRegional:
      return config.regional;
    case Kind::kSuburban:
      return config.suburban;
  }
  return false;
}

// Upper case without spaces: "Ice 586" -> "ICE586".
std::string compact(std::string_view text) {
  std::string out = ui::toUpper(text);
  out.erase(std::remove(out.begin(), out.end(), ' '), out.end());
  return out;
}

// The letters a line starts with: "RB55" -> "RB", "ICE 586" -> "ICE".
std::string letters(const std::string& line) {
  size_t n = 0;
  while (n < line.size() && std::isalpha(static_cast<unsigned char>(line[n]))) n++;
  return line.substr(0, n);
}

std::string firstName(JsonVariantConst names) {
  const char* name = names[0]["name"];
  return name != nullptr ? name : "";
}

// "München Hbf Gl.27-36" -> "München Hbf".
std::string withoutPlatforms(std::string name) {
  const size_t gl = name.find(" Gl.");
  if (gl != std::string::npos) name.resize(gl);
  return name;
}

// The first line of a text (the rest are dates and links), with runs of
// spaces made one.
std::string firstLine(const char* text) {
  std::string s;
  for (const char* p = text; *p != '\0' && *p != '\n'; p++) {
    if (*p == '\r') continue;
    if (*p == ' ' && (s.empty() || s.back() == ' ')) continue;
    s += *p;
  }
  while (!s.empty() && s.back() == ' ') s.pop_back();
  return s;
}

// A disruption: its short text if that is shorter and says something
// ("S1 und S3 derzeit über Dammtor." rather than three sentences); a very
// short one is often only a heading ("Information.", "Grund: Bauarbeiten"),
// then the first line of the long text.
std::string messageText(JsonVariantConst message) {
  constexpr size_t kMinShort = 20;
  const char* text = message["descriptions"][0]["text"];
  const char* text_short = message["descriptions"][0]["textShort"];
  const std::string full = text != nullptr ? firstLine(text) : "";
  const std::string brief = text_short != nullptr ? firstLine(text_short) : "";
  if (brief.size() >= kMinShort && (full.empty() || brief.size() < full.size())) return brief;
  return full;
}

// A departure as read, with what links it to the other parts of its train.
struct Part {
  Departure departure;
  std::string id;                     // "journeyId"
  std::vector<std::string> partners;  // "journeyID" of "travelsWith"
};

bool sameTrain(const Part& a, const Part& b) {
  const Departure& x = a.departure;
  const Departure& y = b.departure;
  if (x.planned != y.planned || x.cancelled != y.cancelled) return false;
  const auto linked = [](const Part& p, const std::string& id) {
    return !id.empty() && std::find(p.partners.begin(), p.partners.end(), id) != p.partners.end();
  };
  if (linked(a, b.id) || linked(b, a.id)) return true;
  return !x.platform.empty() && x.platform == y.platform && x.line == y.line;
}

// The parts of each train made one departure (see parseBoard), in the order
// of their first part.
std::vector<Departure> joinParts(std::vector<Part>& parts) {
  const size_t n = parts.size();
  std::vector<size_t> train(n);  // index of the first part of its train
  for (size_t i = 0; i < n; i++) {
    train[i] = i;
    for (size_t j = 0; j < i; j++) {
      if (train[j] == train[i] || !sameTrain(parts[i], parts[j])) continue;
      // Joins two trains if a part links both (A, C, B with A-B, B-C).
      const size_t from = std::max(train[i], train[j]);
      const size_t to = std::min(train[i], train[j]);
      for (size_t k = 0; k <= i; k++) {
        if (train[k] == from) train[k] = to;
      }
    }
  }
  std::vector<Departure> out;
  for (size_t first = 0; first < n; first++) {
    if (train[first] != first) continue;
    std::vector<Departure*> members;
    for (size_t i = first; i < n; i++) {
      if (train[i] == first) members.push_back(&parts[i].departure);
    }
    std::stable_sort(members.begin(), members.end(), [](const Departure* a, const Departure* b) {
      return a->line.size() < b->line.size();
    });
    Departure shown = std::move(*members[0]);
    for (size_t m = 1; m < members.size(); m++) {
      Departure& d = *members[m];
      shown.expected = std::max(shown.expected, d.expected);
      shown.platform_changed = shown.platform_changed || d.platform_changed;
      for (Message& message : d.messages) {
        if (std::none_of(shown.messages.begin(), shown.messages.end(),
                         [&](const Message& x) { return x.text == message.text; })) {
          shown.messages.push_back(std::move(message));
        }
      }
      const bool known =
          d.destination == shown.destination ||
          std::any_of(shown.branches.begin(), shown.branches.end(),
                      [&](const Departure::Branch& b) { return b.destination == d.destination; });
      if (!known) shown.branches.push_back({d.line, d.destination});
    }
    out.push_back(std::move(shown));
  }
  return out;
}

}  // namespace

std::string clockText(int64_t utc) {
  core::LocalTime t;
  char buffer[8] = "--:--";
  if (core::toLocalTime(utc, t)) {
    std::snprintf(buffer, sizeof(buffer), "%02d:%02d", t.hour, t.minute);
  }
  return buffer;
}

int Departure::delayMinutes() const {
  return expected > planned ? static_cast<int>((expected - planned) / 60) : 0;
}

int entriesPerType(const Config& config) {
  return config.filter_mode == FilterMode::kOnly && !config.filter.empty() ? kEntriesPerTypeOnly
                                                                           : kEntriesPerType;
}

std::string requestBody(const Config& config, int64_t now_s, int entries) {
  JsonDocument doc;
  doc["stopPlaceOrStation"]["evaNumbers"].add(config.station);
  char start[24];
  char end[24];
  for (int i = 0; i < 2; i++) {
    const int64_t t = now_s / 60 * 60 + (i == 0 ? 0 : kWindowMinutes * 60);
    int year = 0;
    int month = 0;
    int day = 0;
    const int64_t days = core::floorDiv(t, kSecondsPerDay);
    core::civilFromDays(days, year, month, day);
    const int64_t s = t - days * kSecondsPerDay;
    std::snprintf(i == 0 ? start : end, sizeof(start), "%04d-%02d-%02dT%02d:%02d:00Z", year, month,
                  day, static_cast<int>(s / 3600), static_cast<int>(s / 60 % 60));
  }
  doc["timeWindow"]["timeStart"] = start;
  doc["timeWindow"]["timeEnd"] = end;
  JsonArray types = doc["transportTypes"].to<JsonArray>();
  if (config.long_distance) {
    types.add("HIGH_SPEED_TRAIN");
    types.add("INTERCITY_TRAIN");
    types.add("INTER_REGIONAL_TRAIN");
  }
  if (config.regional) types.add("REGIONAL_TRAIN");
  if (config.suburban) types.add("CITY_TRAIN");
  doc["maxEntriesPerTransportType"] = entries;
  doc["languages"].add("deu");
  std::string body;
  serializeJson(doc, body);
  return body;
}

const JsonDocument& boardFilter() {
  static const JsonDocument filter = [] {
    JsonDocument f;
    JsonObject d = f["departures"].add<JsonObject>();
    for (const char* key : {"time", "timeSchedule", "cancelled", "messages", "journeyId"}) {
      d[key] = true;
    }
    d["travelsWith"].add<JsonObject>()["journeyID"] = true;
    d["platform"]["name"] = true;
    d["platformSchedule"]["name"] = true;
    d["journeyInfo"]["destination"]["evaNumber"] = true;
    d["journeyInfo"]["journeyCancelled"] = true;
    JsonObject t = d["transport"].to<JsonObject>();
    for (const char* key : {"category", "journeyNumber", "type"}) t[key] = true;
    t["line"]["name"] = true;
    t["direction"]["stopPlaces"].add<JsonObject>()["evaNumber"] = true;
    f["meta"]["truncatedTransportTypes"] = true;
    JsonObject s = f["stopPlaces"].add<JsonObject>();
    s["evaNumber"] = true;
    s["localizedNames"].add<JsonObject>()["name"] = true;
    JsonObject m = f["messages"]["disruptions"].add<JsonObject>();
    m["messageID"] = true;
    m["displayPriority"] = true;
    JsonObject text = m["descriptions"].add<JsonObject>();
    text["text"] = true;
    text["textShort"] = true;
    return f;
  }();
  return filter;
}

int64_t parseTime(const char* text) {
  if (text == nullptr || std::strlen(text) < 16 || text[4] != '-' || text[7] != '-' ||
      text[10] != 'T' || text[13] != ':') {
    return -1;
  }
  const int y1 = twoDigits(text);
  const int y2 = twoDigits(text + 2);
  const int month = twoDigits(text + 5);
  const int day = twoDigits(text + 8);
  const int hour = twoDigits(text + 11);
  const int minute = twoDigits(text + 14);
  if (y1 < 0 || y2 < 0 || month < 1 || month > 12 || day < 1 || day > 31 || hour < 0 || hour > 23 ||
      minute < 0 || minute > 59) {
    return -1;
  }
  const char* rest = text + 16;
  int second = 0;
  if (*rest == ':') {
    second = twoDigits(rest + 1);
    if (second < 0 || second > 60) return -1;
    rest += 3;
    while (*rest == '.' || (*rest >= '0' && *rest <= '9')) rest++;  // fractions
  }
  int offset_min = 0;
  if (*rest == '+' || *rest == '-') {
    const int oh = twoDigits(rest + 1);
    const int om = rest[3] == ':' ? twoDigits(rest + 4) : twoDigits(rest + 3);
    if (oh < 0 || om < 0) return -1;
    offset_min = (rest[0] == '-' ? -1 : 1) * (oh * 60 + om);
  } else if (*rest != 'Z') {
    return -1;
  }
  const int64_t days = core::daysFromCivil(y1 * 100 + y2, month, day);
  return days * kSecondsPerDay + hour * 3600 + minute * 60 + second - offset_min * 60;
}

bool passesFilter(const Departure& departure, const Config& config) {
  if (config.filter.empty()) return true;
  const std::string line = compact(departure.line);
  const std::string kind = compact(letters(departure.line));
  const std::string category = compact(departure.category);
  const std::string destination = ui::toUpper(departure.destination);
  bool match = false;
  for (const std::string& word : config.filter) {
    const std::string w = compact(word);
    if (w == line || w == kind || w == category || destination.find(word) != std::string::npos) {
      match = true;
      break;
    }
  }
  return config.filter_mode == FilterMode::kOnly ? match : !match;
}

bool parseBoard(JsonObjectConst doc, const Config& config, size_t max_departures, Board& out) {
  JsonArrayConst departures = doc["departures"];
  if (departures.isNull()) return false;
  Board board;
  std::map<std::string, std::string> names;  // EVA number -> name
  for (JsonObjectConst s : doc["stopPlaces"].as<JsonArrayConst>()) {
    const char* eva = s["evaNumber"];
    if (eva == nullptr) continue;
    names[eva] = firstName(s["localizedNames"]);
    if (config.station == eva) board.station = names[eva];
  }
  constexpr int kLowestPriority = 60;
  std::map<int, Message> messages;  // ID -> disruption
  for (JsonObjectConst m : doc["messages"]["disruptions"].as<JsonArrayConst>()) {
    const int priority = m["displayPriority"] | 0;
    if (m["messageID"].is<int>() && priority < kLowestPriority) {
      messages[m["messageID"].as<int>()] = {messageText(m), priority};
    }
  }

  // The end of the complete part: the earliest of the last times of the
  // kinds of trains the API cut off.
  int64_t end = INT64_MAX;
  for (JsonVariantConst cut : doc["meta"]["truncatedTransportTypes"].as<JsonArrayConst>()) {
    const char* cut_type = cut;
    if (cut_type == nullptr) continue;
    int64_t last = -1;
    for (JsonObjectConst d : departures) {
      const char* type = d["transport"]["type"];
      if (type == nullptr || std::strcmp(type, cut_type) != 0) continue;
      const int64_t t = parseTime(d["time"]);
      last = std::max(last, t >= 0 ? t : parseTime(d["timeSchedule"]));
    }
    if (last >= 0) end = std::min(end, last);
  }

  std::vector<Part> result;
  for (JsonObjectConst d : departures) {
    JsonObjectConst t = d["transport"];
    Departure dep;
    if (!kindOf(t["type"], dep.kind) || !chosen(dep.kind, config)) continue;
    dep.planned = parseTime(d["timeSchedule"]);
    dep.expected = parseTime(d["time"]);
    if (dep.planned < 0) dep.planned = dep.expected;
    if (dep.planned < 0) continue;
    if (dep.expected < 0) dep.expected = dep.planned;
    if (dep.expected > end) continue;
    const char* category = t["category"];
    dep.category = category != nullptr ? category : "";
    const char* line = t["line"]["name"];
    if (line != nullptr && std::isdigit(static_cast<unsigned char>(*line))) {
      // "30" of a Flixtrain: "FLX 30"; short categories without the space
      // like the other lines ("S3").
      dep.line = dep.category + (dep.category.size() > 2 ? " " : "") + line;
    } else if (line != nullptr && *line != '\0') {
      dep.line = line;
    } else {
      dep.line = dep.category;
      if (t["journeyNumber"].as<long>() > 0) {
        dep.line += " " + std::to_string(t["journeyNumber"].as<long>());
      }
    }
    if (dep.line.empty()) continue;
    if (dep.category.empty()) dep.category = letters(dep.line);
    const char* dest = d["journeyInfo"]["destination"]["evaNumber"];
    if (dest == nullptr) dest = t["direction"]["stopPlaces"][0]["evaNumber"];
    if (dest != nullptr) {
      const auto found = names.find(dest);
      if (found != names.end()) dep.destination = withoutPlatforms(found->second);
    }
    const char* platform = d["platform"]["name"];
    const char* planned_platform = d["platformSchedule"]["name"];
    if (platform != nullptr) dep.platform = platform;
    dep.platform_changed = platform != nullptr && planned_platform != nullptr &&
                           std::strcmp(platform, planned_platform) != 0;
    dep.cancelled = d["cancelled"].as<bool>() || d["journeyInfo"]["journeyCancelled"].as<bool>();
    for (JsonVariantConst id : d["messages"].as<JsonArrayConst>()) {
      const auto found = messages.find(id.as<int>());
      if (found == messages.end() || found->second.text.empty()) continue;
      const std::string& text = found->second.text;
      if (std::none_of(dep.messages.begin(), dep.messages.end(),
                       [&](const Message& m) { return m.text == text; })) {
        dep.messages.push_back(found->second);
      }
    }
    if (!passesFilter(dep, config)) continue;
    Part part{std::move(dep), d["journeyId"] | "", {}};
    for (JsonVariantConst p : d["travelsWith"].as<JsonArrayConst>()) {
      const char* id = p["journeyID"];
      if (id != nullptr) part.partners.push_back(id);
    }
    result.push_back(std::move(part));
  }
  std::vector<Departure> trains = joinParts(result);
  std::stable_sort(trains.begin(), trains.end(),
                   [](const Departure& a, const Departure& b) { return a.expected < b.expected; });
  // At most max_departures of the long-distance and of the other trains
  // each, so that both sections of the split view have theirs.
  size_t long_distance = 0;
  size_t others = 0;
  for (Departure& d : trains) {
    size_t& count = d.kind == Kind::kLongDistance ? long_distance : others;
    if (count >= max_departures) continue;
    count++;
    board.departures.push_back(std::move(d));
  }
  out = std::move(board);
  return true;
}

}  // namespace widgets::db
