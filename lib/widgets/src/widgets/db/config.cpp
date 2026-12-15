#include "widgets/db/config.h"

#include "ui/text.h"

namespace widgets::db {

namespace {

constexpr char kPath[] = "widgets.db";

// "filter": a list of words; empty ones are skipped.
std::vector<std::string> readFilter(JsonObjectConst section, core::ConfigIssues& issues) {
  std::vector<std::string> words;
  JsonVariantConst value = section["filter"];
  if (value.isNull()) return words;
  const std::string path = core::configPath(kPath, "filter");
  if (!value.is<JsonArrayConst>()) {
    issues.push_back({path, "must be a list of words, e.g. [\"S8\", \"ICE\"]"});
    return words;
  }
  for (JsonVariantConst item : value.as<JsonArrayConst>()) {
    if (!item.is<const char*>()) {
      issues.push_back({path, "every entry must be a word in quotes, others ignored"});
      continue;
    }
    const std::string word = ui::trimmed(item.as<const char*>());
    if (word.empty()) continue;
    if (word.size() > Config::kMaxFilterLength) {
      issues.push_back({path, "\"" + word + "\" is longer than " +
                                  std::to_string(Config::kMaxFilterLength) + " bytes, ignored"});
      continue;
    }
    if (words.size() >= Config::kMaxFilterWords) {
      issues.push_back({path, "at most " + std::to_string(Config::kMaxFilterWords) +
                                  " words, the others are ignored"});
      break;
    }
    words.push_back(ui::toUpper(word));
  }
  return words;
}

}  // namespace

Config parseConfig(JsonObjectConst section, core::ConfigIssues& issues) {
  Config c;
  if (section.isNull()) return c;
  core::reportUnknownKeys(section,
                          {"station", "client_id", "long_distance", "regional", "suburban",
                           "filter", "filter_mode", "time_format", "incidents", "split", "band"},
                          kPath, issues);
  c.station = ui::trimmed(core::readString(section, "station", "", 8, kPath, issues));
  c.client_id = ui::trimmed(core::readString(section, "client_id", "", 64, kPath, issues));
  c.long_distance = core::readBool(section, "long_distance", true, kPath, issues);
  c.regional = core::readBool(section, "regional", true, kPath, issues);
  c.suburban = core::readBool(section, "suburban", true, kPath, issues);
  c.filter = readFilter(section, issues);
  c.filter_mode = core::readChoice(section, "filter_mode", {"hide", "only"}, 0, kPath, issues) == 1
                      ? FilterMode::kOnly
                      : FilterMode::kHide;
  c.time_format =
      core::readChoice(section, "time_format", {"delay", "clock"}, 0, kPath, issues) == 1
          ? TimeFormat::kClock
          : TimeFormat::kDelay;
  c.incident_lines =
      core::readInt(section, "incidents", 1, 0, Config::kIncidentMaxLines, kPath, issues);
  c.split = core::readBool(section, "split", false, kPath, issues);
  return c;
}

}  // namespace widgets::db
