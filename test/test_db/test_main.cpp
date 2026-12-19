// Tests of the DB departures widget: request, parser, filter, band sentence
// and the column (reference images test/fixtures/ui/db_*.png). All stations,
// trains and messages are invented.

#include <unity.h>

#include <cstring>
#include <string>
#include <vector>

#include "../support/reference_image.h"
#include "core/config.h"
#include "core/time.h"
#include "hal/png.h"
#include "ui/bitmap.h"
#include "ui/layout.h"
#include "widgets/db/column_view.h"
#include "widgets/db/config.h"
#include "widgets/db/departures.h"
#include "widgets/db/setup.h"
#include "widgets/db/stations.h"
#include "widgets/db/testing.h"
#include "widgets/db/widget.h"

namespace db = widgets::db;

namespace {

struct Dep {
  const char* type;
  const char* category;
  int number;
  const char* line;  // nullptr: none (long-distance)
  const char* destination;
  const char* planned;  // local time "15:15"
  const char* time;     // local time, nullptr: as planned
  const char* platform;
  const char* planned_platform;
  bool cancelled;
  std::vector<int> messages;
  const char* id = nullptr;            // "journeyId"
  std::vector<const char*> with = {};  // "journeyID" of "travelsWith"
};

std::string at(const char* hhmm) { return std::string("2026-12-15T") + hhmm + ":00+01:00"; }

// An invented answer of OpenBoards for the station "Talheim Hbf" (8099001).
std::string board(const std::vector<Dep>& deps) {
  JsonDocument doc;
  int eva = 8099100;
  JsonObject station = doc["stopPlaces"].add<JsonObject>();
  station["evaNumber"] = "8099001";
  station["localizedNames"][0]["name"] = "Talheim Hbf";
  for (const Dep& d : deps) {
    const std::string dest = std::to_string(eva++);
    JsonObject s = doc["stopPlaces"].add<JsonObject>();
    s["evaNumber"] = dest;
    s["localizedNames"][0]["name"] = d.destination;
    JsonObject o = doc["departures"].add<JsonObject>();
    o["timeSchedule"] = at(d.planned);
    o["time"] = at(d.time != nullptr ? d.time : d.planned);
    o["timeType"] = "PREVIEW";
    if (d.cancelled) o["cancelled"] = true;
    o["platform"]["name"] = d.platform;
    o["platformSchedule"]["name"] = d.planned_platform != nullptr ? d.planned_platform : d.platform;
    o["journeyInfo"]["destination"]["evaNumber"] = dest;
    JsonObject t = o["transport"].to<JsonObject>();
    t["type"] = d.type;
    t["category"] = d.category;
    t["journeyNumber"] = d.number;
    if (d.line != nullptr) t["line"]["name"] = d.line;
    for (int m : d.messages) o["messages"].add(m);
    if (d.id != nullptr) o["journeyId"] = d.id;
    for (const char* w : d.with) o["travelsWith"].add<JsonObject>()["journeyID"] = w;
  }
  JsonObject cause = doc["messages"]["risCauseCodes"].add<JsonObject>();
  cause["messageID"] = 4;
  cause["descriptions"][0]["text"] = "Verspätung aus vorheriger Fahrt";
  JsonObject dis = doc["messages"]["disruptions"].add<JsonObject>();
  dis["messageID"] = 2;
  dis["displayPriority"] = 20;
  dis["descriptions"][0]["text"] =
      "Aktuell kommt es auf der Linie S6 zu Einschränkungen.\nWeitere Informationen unter …";
  dis["descriptions"][0]["textShort"] = "S6 - Bauarbeiten  zwischen Talheim und Burgdorf";
  JsonObject weiche = doc["messages"]["disruptions"].add<JsonObject>();
  weiche["messageID"] = 3;
  weiche["displayPriority"] = 50;
  JsonObject wlan = doc["messages"]["disruptions"].add<JsonObject>();
  wlan["messageID"] = 5;
  wlan["displayPriority"] = 60;
  wlan["descriptions"][0]["text"] = "Fahrzeug ohne WLAN und Wagen der 1. Klasse.";
  weiche["descriptions"][0]["text"] =
      "Wegen einer Reparatur an einer Weiche kommt es bei den Zügen der Linie RE 9 zu "
      "Verspätungen.\nWeitere Informationen unter …";
  weiche["descriptions"][0]["textShort"] = "RE 9: Reparatur an einer Weiche";
  JsonObject stellwerk = doc["messages"]["disruptions"].add<JsonObject>();
  stellwerk["messageID"] = 6;
  stellwerk["displayPriority"] = 10;
  stellwerk["descriptions"][0]["text"] = "Störung an einem Stellwerk";
  JsonObject attr = doc["messages"]["attributes"].add<JsonObject>();
  attr["messageID"] = 1;
  attr["descriptions"][0]["text"] = "Fahrradmitnahme begrenzt möglich";
  std::string out;
  serializeJson(doc, out);
  return out;
}

const std::vector<Dep>& sample() {
  static const std::vector<Dep> deps = {
      {"CITY_TRAIN", "S", 6872, "S4", "Waldheim", "15:05", nullptr, "5", nullptr, false, {}},
      {"CITY_TRAIN",
       "S",
       6873,
       "S8",
       "Flughafen Talheim",
       "15:13",
       nullptr,
       "6",
       nullptr,
       false,
       {1, 5}},
      {"REGIONAL_TRAIN",
       "RE",
       4076,
       "RE9",
       "Seestadt Hbf Gl.5-8",
       "15:15",
       "15:24",
       "9",
       nullptr,
       false,
       {3, 4, 1}},
      {"HIGH_SPEED_TRAIN",
       "ICE",
       514,
       nullptr,
       "Nordhafen Hbf",
       "15:25",
       "15:26",
       "10",
       "12",
       false,
       {}},
      {"CITY_TRAIN",
       "S",
       6672,
       "S6",
       "Burgdorf (Hügelland) Hbf",
       "15:16",
       "15:21",
       "7",
       nullptr,
       false,
       {2}},
      {"HIGH_SPEED_TRAIN",
       "ICE",
       118,
       nullptr,
       "Südstadt Hbf",
       "15:28",
       nullptr,
       "10",
       nullptr,
       true,
       {}},
      {"INTER_REGIONAL_TRAIN",
       "FLX",
       1234,
       nullptr,
       "Weststadt",
       "15:30",
       "15:32",
       "11",
       nullptr,
       false,
       {}},
      {"CITY_TRAIN", "S", 6175, "S1", "Ostdorf", "15:31", nullptr, "5", nullptr, false, {}},
      {"CITY_TRAIN", "S", 6176, "S11", "Ostdorf Süd", "15:35", nullptr, "4", nullptr, false, {}},
      {"REGIONAL_TRAIN",
       "BRB",
       77329,
       "RB55",
       "Waldheim",
       "15:40",
       nullptr,
       "2",
       nullptr,
       false,
       {}},
      {"BUS", "Bus", 0, "Bus 42", "Marktplatz", "15:41", nullptr, "", nullptr, false, {}},
      {"REGIONAL_TRAIN",
       "RE",
       4078,
       "RE9",
       "Seestadt Hbf",
       "15:45",
       nullptr,
       "9",
       nullptr,
       false,
       {}},
  };
  return deps;
}

const int64_t kNow = db::parseTime("2026-12-15T15:10:30+01:00");

db::Config config(const char* json = "{}") {
  JsonDocument doc;
  deserializeJson(doc, json);
  core::ConfigIssues issues;
  db::Config c = db::parseConfig(doc.as<JsonObjectConst>(), issues);
  if (c.station.empty()) c.station = "8099001";
  return c;
}

db::Board parse(const std::string& answer, const db::Config& c, size_t max = 12) {
  JsonDocument doc;
  deserializeJson(doc, answer, DeserializationOption::Filter(db::boardFilter()));
  db::Board b;
  TEST_ASSERT_TRUE(db::parseBoard(doc.as<JsonObjectConst>(), c, max, b));
  return b;
}

std::vector<std::string> lines(const db::Board& b) {
  std::vector<std::string> out;
  for (const db::Departure& d : b.departures) out.push_back(d.line);
  return out;
}

std::string joined(const std::vector<std::string>& v) {
  std::string s;
  for (const std::string& x : v) s += (s.empty() ? "" : ",") + x;
  return s;
}

void check(const ui::Bitmap& bitmap, const char* name) {
  test_support::checkPng(
      hal::png::encode(bitmap.data(), bitmap.width(), bitmap.height(), bitmap.stride()), name);
}

// Columns of the given steps side by side (gap 26 px like the screen).
void drawColumns(const db::Board& b, db::ColumnOptions options,
                 const std::vector<ui::SizeStep>& steps, const char* name) {
  int width = 0;
  for (ui::SizeStep s : steps) width += ui::stepWidth(s) + 26;
  ui::Bitmap bitmap(width - 26, 260);
  int x = 0;
  for (ui::SizeStep s : steps) {
    ui::BitmapCanvas canvas(bitmap, x, 0, ui::stepWidth(s), 260);
    options.step = s;
    db::drawBoardColumn(canvas, b, options, kNow);
    x += ui::stepWidth(s) + 26;
  }
  check(bitmap, name);
}

}  // namespace

void setUp() { core::setTimeZone(core::kDefaultTimeZone); }
void tearDown() { test_support::ignoreIfReferencesWritten(); }

void test_parse_time() {
  TEST_ASSERT_EQUAL_INT64(1797344400, db::parseTime("2026-12-15T15:20:00+01:00"));
  TEST_ASSERT_EQUAL_INT64(1797344400, db::parseTime("2026-12-15T14:20:00Z"));
  TEST_ASSERT_EQUAL_INT64(1797344400, db::parseTime("2026-12-15T14:20:00.000Z"));
  TEST_ASSERT_EQUAL_INT64(1797344400, db::parseTime("2026-12-15T09:20:00-0500"));
  TEST_ASSERT_EQUAL_INT64(-1, db::parseTime("2026-12-15 14:20"));
  TEST_ASSERT_EQUAL_INT64(-1, db::parseTime("2026-12-15T14:20:00"));
  TEST_ASSERT_EQUAL_INT64(-1, db::parseTime(nullptr));
}

void test_config() {
  db::Config c;
  JsonDocument doc;
  deserializeJson(doc, R"({"station": "8000105", "client_id": " abc ", "regional": false,
    "filter": [" s1 ", "", "Augsburg"], "filter_mode": "only", "time_format": "clock",
    "incidents": 2, "split": true, "colour": 1})");
  core::ConfigIssues issues;
  c = db::parseConfig(doc.as<JsonObjectConst>(), issues);
  TEST_ASSERT_EQUAL_STRING("8000105", c.station.c_str());
  TEST_ASSERT_EQUAL_STRING("abc", c.client_id.c_str());
  TEST_ASSERT_FALSE(c.regional);
  TEST_ASSERT_TRUE(c.suburban);
  TEST_ASSERT_EQUAL_STRING("S1,AUGSBURG", joined(c.filter).c_str());
  TEST_ASSERT_TRUE(c.filter_mode == db::FilterMode::kOnly);
  TEST_ASSERT_TRUE(c.time_format == db::TimeFormat::kClock);
  TEST_ASSERT_EQUAL(2, c.incident_lines);
  TEST_ASSERT_TRUE(c.split);
  TEST_ASSERT_EQUAL(1, issues.size());  // "colour"
}

void test_request_body() {
  db::Config c = config(R"({"long_distance": false})");
  JsonDocument body;
  deserializeJson(body, db::requestBody(c, kNow, db::entriesPerType(c)));
  TEST_ASSERT_EQUAL_STRING("8099001", body["stopPlaceOrStation"]["evaNumbers"][0]);
  TEST_ASSERT_EQUAL_STRING("2026-12-15T14:10:00Z", body["timeWindow"]["timeStart"]);
  TEST_ASSERT_EQUAL_STRING("2026-12-15T22:10:00Z", body["timeWindow"]["timeEnd"]);
  TEST_ASSERT_EQUAL(2, body["transportTypes"].size());
  TEST_ASSERT_EQUAL_STRING("REGIONAL_TRAIN", body["transportTypes"][0]);
  TEST_ASSERT_EQUAL_STRING("CITY_TRAIN", body["transportTypes"][1]);
  TEST_ASSERT_EQUAL(db::kEntriesPerType, body["maxEntriesPerTransportType"].as<int>());
  TEST_ASSERT_EQUAL_STRING("deu", body["languages"][0]);
  deserializeJson(body, db::requestBody(config(), kNow, 1));
  TEST_ASSERT_EQUAL(1, body["maxEntriesPerTransportType"].as<int>());
  TEST_ASSERT_EQUAL(5, body["transportTypes"].size());
}

void test_entries_per_type() {
  TEST_ASSERT_EQUAL(db::kEntriesPerType, db::entriesPerType(config()));
  TEST_ASSERT_EQUAL(db::kEntriesPerType,
                    db::entriesPerType(config(R"({"filter": ["S8"], "filter_mode": "hide"})")));
  // "Hide all except …" without words hides nothing.
  TEST_ASSERT_EQUAL(db::kEntriesPerType, db::entriesPerType(config(R"({"filter_mode": "only"})")));
  TEST_ASSERT_EQUAL(db::kEntriesPerTypeOnly,
                    db::entriesPerType(config(R"({"filter": ["S8"], "filter_mode": "only"})")));
}

// The API cut the S-Bahn after 15:21: later trains of the other kinds would
// leave a gap (the S1 at 15:31 is missing from the answer), so they go too.
void test_truncated_types() {
  JsonDocument doc;
  deserializeJson(doc, board(sample()));
  doc["meta"]["truncatedTransportTypes"].add("CITY_TRAIN");
  JsonArray deps = doc["departures"];
  for (size_t i = deps.size(); i-- > 0;) {
    const std::string planned = deps[i]["timeSchedule"].as<std::string>();
    if (deps[i]["transport"]["type"] == "CITY_TRAIN" && planned > at("15:21")) deps.remove(i);
  }
  std::string answer;
  serializeJson(doc, answer);
  TEST_ASSERT_EQUAL_STRING("S4,S8,S6", joined(lines(parse(answer, config()))).c_str());
  // The RE9 at 15:24 (15:15 +9) is after the last S-Bahn at 15:21.
  TEST_ASSERT_EQUAL_STRING("S4,S8,S6",
                           joined(lines(parse(answer, config(R"({"filter": ["RB55"]})")))).c_str());
  // A cut kind without departures in the answer cuts nothing.
  doc["meta"]["truncatedTransportTypes"][0] = "FERRY";
  answer.clear();
  serializeJson(doc, answer);
  TEST_ASSERT_EQUAL(9, parse(answer, config()).departures.size());
}

void test_parse_board() {
  const db::Board b = parse(board(sample()), config());
  TEST_ASSERT_EQUAL_STRING("Talheim Hbf", b.station.c_str());
  // By best known time; the bus is left out.
  TEST_ASSERT_EQUAL_STRING("S4,S8,S6,RE9,ICE 514,ICE 118,S1,FLX 1234,S11,RB55,RE9",
                           joined(lines(b)).c_str());
  const db::Departure& re9 = b.departures[3];
  TEST_ASSERT_EQUAL_STRING("Seestadt Hbf", re9.destination.c_str());
  TEST_ASSERT_EQUAL(9, re9.delayMinutes());
  TEST_ASSERT_EQUAL_STRING("RE", re9.category.c_str());
  // The cause of the delay and the attribute are no messages; the short
  // text is taken.
  TEST_ASSERT_EQUAL(1, re9.messages.size());
  TEST_ASSERT_EQUAL_STRING("RE 9: Reparatur an einer Weiche", re9.messages[0].text.c_str());
  TEST_ASSERT_EQUAL(50, re9.messages[0].priority);
  // The lowest rank (a note on the equipment) is no message either.
  TEST_ASSERT_TRUE(b.departures[1].messages.empty());
  // Always the short text, also when the long one is shorter; one space
  // between the words.
  TEST_ASSERT_EQUAL_STRING("S6 - Bauarbeiten zwischen Talheim und Burgdorf",
                           b.departures[2].messages[0].text.c_str());
  const db::Departure& ice = b.departures[4];
  TEST_ASSERT_TRUE(ice.kind == db::Kind::kLongDistance);
  TEST_ASSERT_TRUE(ice.platform_changed);
  TEST_ASSERT_EQUAL_STRING("10", ice.platform.c_str());
  TEST_ASSERT_TRUE(b.departures[5].cancelled);
  TEST_ASSERT_FALSE(b.departures[3].platform_changed);
  TEST_ASSERT_TRUE(b.departures[1].kind == db::Kind::kSuburban);
  TEST_ASSERT_EQUAL_STRING("BRB", b.departures[9].category.c_str());
}

void test_parse_rejects_other_answers() {
  db::Board b;
  JsonDocument doc;
  deserializeJson(doc, R"({"error": "x"})");
  TEST_ASSERT_FALSE(db::parseBoard(doc.as<JsonObjectConst>(), config(), 12, b));
  deserializeJson(doc, R"({"departures": []})");
  TEST_ASSERT_TRUE(db::parseBoard(doc.as<JsonObjectConst>(), config(), 12, b));
  TEST_ASSERT_TRUE(b.departures.empty());
}

void test_kinds_and_limit() {
  TEST_ASSERT_EQUAL_STRING("ICE 514,ICE 118,FLX 1234",
                           joined(lines(parse(board(sample()), config(R"({"regional": false,
                             "suburban": false})"))))
                               .c_str());
  TEST_ASSERT_EQUAL_STRING("RE9,RB55,RE9",
                           joined(lines(parse(board(sample()), config(R"({"long_distance": false,
                             "suburban": false})"))))
                               .c_str());
  // At most n of the long-distance and n of the other trains.
  TEST_ASSERT_EQUAL_STRING("S4,S8,ICE 514,ICE 118",
                           joined(lines(parse(board(sample()), config(), 2))).c_str());
}

void test_filter() {
  const std::string answer = board(sample());
  // "S1" is not "S11"; spaces and case do not matter.
  TEST_ASSERT_EQUAL_STRING("S1", joined(lines(parse(answer, config(R"({"filter": ["s 1"],
    "filter_mode": "only"})"))))
                                     .c_str());
  TEST_ASSERT_EQUAL_STRING("S4,S8,S6,RE9,ICE 514,ICE 118,FLX 1234,S11,RB55,RE9",
                           joined(lines(parse(answer, config(R"({"filter": ["S1"]})")))).c_str());
  // Letters of the line, category, category with number, part of the destination.
  TEST_ASSERT_EQUAL_STRING("ICE 514,ICE 118", joined(lines(parse(answer, config(R"({
    "filter": ["ICE"], "filter_mode": "only"})"))))
                                                  .c_str());
  TEST_ASSERT_EQUAL_STRING("RB55", joined(lines(parse(answer, config(R"({"filter": ["RB"],
    "filter_mode": "only"})"))))
                                       .c_str());
  TEST_ASSERT_EQUAL_STRING("RB55", joined(lines(parse(answer, config(R"({"filter": ["brb"],
    "filter_mode": "only"})"))))
                                       .c_str());
  TEST_ASSERT_EQUAL_STRING("ICE 118", joined(lines(parse(answer, config(R"({
    "filter": ["ICE118"], "filter_mode": "only"})"))))
                                          .c_str());
  TEST_ASSERT_EQUAL_STRING("S8,RE9,RE9", joined(lines(parse(answer, config(R"({
    "filter": ["flughafen", "Seestadt"], "filter_mode": "only"})"))))
                                             .c_str());
  // Without words no filter, also with "only".
  TEST_ASSERT_EQUAL(11, parse(answer, config(R"({"filter_mode": "only"})")).departures.size());
}

void test_symbol_label() {
  db::Departure d;
  d.kind = db::Kind::kLongDistance;
  d.category = "FLX";
  d.line = "FLX 1234";
  TEST_ASSERT_EQUAL_STRING("FLX 1234", db::symbolLabel(d, ui::SizeStep::kM).c_str());
  TEST_ASSERT_EQUAL_STRING("FLX", db::symbolLabel(d, ui::SizeStep::kS).c_str());
  // Step L allows night trains and TGVs with their numbers.
  d.category = "NJ";
  d.line = "NJ 40420";
  TEST_ASSERT_EQUAL_STRING("NJ", db::symbolLabel(d, ui::SizeStep::kM).c_str());
  TEST_ASSERT_EQUAL_STRING("NJ 40420", db::symbolLabel(d, ui::SizeStep::kL).c_str());
  d.category = "TGV";
  d.line = "TGV 9577";
  TEST_ASSERT_EQUAL_STRING("TGV", db::symbolLabel(d, ui::SizeStep::kM).c_str());
  TEST_ASSERT_EQUAL_STRING("TGV 9577", db::symbolLabel(d, ui::SizeStep::kL).c_str());
  d.line = "TGV 957701";
  TEST_ASSERT_EQUAL_STRING("TGV", db::symbolLabel(d, ui::SizeStep::kL).c_str());
  d.kind = db::Kind::kSuburban;
  d.category = "S";
  d.line = "S8";
  TEST_ASSERT_EQUAL_STRING("S8", db::symbolLabel(d, ui::SizeStep::kS).c_str());
  TEST_ASSERT_EQUAL(36, db::symbolWidth("S8"));
}

void test_band_part() {
  std::vector<Dep> deps = sample();
  deps[2].cancelled = true;  // RE9 at 15:15
  db::Board b = parse(board(deps), config());
  widgets::BandContext context;
  context.now_s = kNow;
  context.language = ui::Language::kGerman;
  widgets::Part p = db::bandPart(b, context);
  TEST_ASSERT_EQUAL(20, p.rank);
  TEST_ASSERT_EQUAL_STRING("Der RE9 um 15:15 nach Seestadt Hbf fällt aus.", p.text.c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Der RE9 um 15:15 nach Seestadt Hbf fällt aus, der nächste fährt um 15:45.",
      p.longer.c_str());
  TEST_ASSERT_EQUAL_STRING("RE9 um 15:15 fällt aus.", p.shorter.c_str());
  context.language = ui::Language::kEnglish;
  TEST_ASSERT_EQUAL_STRING("The RE9 at 15:15 to Seestadt Hbf is cancelled.",
                           db::bandPart(b, context).text.c_str());
  // S-Bahn: "Die S8"; the ICE 118 is not among the next two departures.
  deps = sample();
  deps[1].cancelled = true;
  context.language = ui::Language::kGerman;
  TEST_ASSERT_EQUAL_STRING("Die S8 um 15:13 nach Flughafen Talheim fällt aus.",
                           db::bandPart(parse(board(deps), config()), context).text.c_str());
  TEST_ASSERT_TRUE(db::bandPart(parse(board(sample()), config()), context).text.empty());
}

void test_column_messages() {
  const db::Board b = parse(board(sample()), config());
  db::ColumnOptions options;
  options.station = b.station;
  options.incident_lines = 1;
  ui::Bitmap bitmap(ui::stepWidth(ui::SizeStep::kL), 260);
  ui::BitmapCanvas canvas(bitmap);
  std::vector<std::string> text;
  options.step = ui::SizeStep::kL;
  // S4 has left; the first message is the one of the S6 (it starts with its
  // line, so no "S6:" in front), the RE9 has another.
  TEST_ASSERT_EQUAL(7, db::drawBoardColumn(canvas, b, options, kNow, &text));
  TEST_ASSERT_EQUAL(1, text.size());
  TEST_ASSERT_EQUAL_STRING("S6 - Bauarbeiten zwischen Talheim und Burgd\u2026 +1", text[0].c_str());
  options.incident_lines = 2;
  db::drawBoardColumn(canvas, b, options, kNow, &text);
  TEST_ASSERT_EQUAL(2, text.size());
  TEST_ASSERT_EQUAL_STRING("S6 - Bauarbeiten zwischen Talheim und Burgdorf", text[0].c_str());
  TEST_ASSERT_EQUAL_STRING("+1", text[1].c_str());
  options.incident_lines = 0;
  TEST_ASSERT_EQUAL(8, db::drawBoardColumn(canvas, b, options, kNow, &text));
  TEST_ASSERT_TRUE(text.empty());

  // The more important message first, though the S8 with the other comes
  // earlier.
  std::vector<Dep> deps = sample();
  deps[1].messages = {3};
  options.incident_lines = 2;
  db::drawBoardColumn(canvas, parse(board(deps), config()), options, kNow, &text);
  TEST_ASSERT_EQUAL_STRING("S6 - Bauarbeiten zwischen Talheim und Burgdorf", text[0].c_str());
  TEST_ASSERT_EQUAL_STRING("+1", text[1].c_str());
  // A message that names its line ("RE 9") gets no "RE9:" in front, also
  // when several lines are shown.
  deps[4].messages.clear();
  db::drawBoardColumn(canvas, parse(board(deps), config()), options, kNow, &text);
  TEST_ASSERT_EQUAL(1, text.size());
  TEST_ASSERT_EQUAL_STRING("RE 9: Reparatur an einer Weiche", text[0].c_str());
  // A message for many trains: only the first lines stand in front, so that
  // the one line still shows the message (it has no short text, so the long
  // one).
  for (Dep& d : deps) d.messages = {6};
  options.incident_lines = 1;
  db::drawBoardColumn(canvas, parse(board(deps), config()), options, kNow, &text);
  TEST_ASSERT_EQUAL(1, text.size());
  TEST_ASSERT_EQUAL_STRING("S8, S6, RE9 \u2026: Störung an einem Stellwerk", text[0].c_str());
}

// The messages under the title are those of the trains shown, and on step L
// these trains carry the warning sign (S and M have no room for it); a
// message of no train shown is left out.
void test_column_message_marks_its_train() {
  const auto differs = [](const ui::Bitmap& a, const ui::Bitmap& b) {
    for (int y = 0; y < a.height(); y++) {
      for (int x = 0; x < a.width(); x++) {
        if (a.get(x, y) != b.get(x, y)) return true;
      }
    }
    return false;
  };
  db::ColumnOptions options;
  options.incident_lines = 0;
  // Only the sign tells the two S6 apart, on step L.
  for (ui::SizeStep step : {ui::SizeStep::kS, ui::SizeStep::kM, ui::SizeStep::kL}) {
    options.step = step;
    const int w = ui::stepWidth(step);
    std::vector<Dep> deps = {sample()[4]};
    ui::Bitmap marked(w, 120);
    ui::BitmapCanvas marked_canvas(marked);
    db::drawBoardColumn(marked_canvas, parse(board(deps), config()), options, kNow);
    deps[0].messages.clear();
    ui::Bitmap plain(w, 120);
    ui::BitmapCanvas plain_canvas(plain);
    db::drawBoardColumn(plain_canvas, parse(board(deps), config()), options, kNow);
    TEST_ASSERT_EQUAL(step == ui::SizeStep::kL, differs(marked, plain));
  }
  options.step = ui::SizeStep::kM;
  const int width = ui::stepWidth(ui::SizeStep::kM);
  std::vector<Dep> deps;

  // The answer has its messages, but no train shown is reported for them:
  // no text. Here only the last train, which does not fit, has one.
  options.incident_lines = 2;
  std::vector<std::string> text;
  deps = sample();
  for (Dep& d : deps) d.messages.clear();
  ui::Bitmap bitmap(width, 260);
  ui::BitmapCanvas canvas(bitmap);
  TEST_ASSERT_EQUAL(
      8, db::drawBoardColumn(canvas, parse(board(deps), config()), options, kNow, &text));
  TEST_ASSERT_TRUE(text.empty());
  ui::Bitmap small(width, 120);
  ui::BitmapCanvas small_canvas(small);
  deps.back().messages = {2};
  const db::Board b = parse(board(deps), config());
  TEST_ASSERT_EQUAL(1, b.departures.back().messages.size());
  TEST_ASSERT_LESS_THAN(8, db::drawBoardColumn(small_canvas, b, options, kNow, &text));
  TEST_ASSERT_TRUE(text.empty());
}

void test_column_images() {
  const db::Board b = parse(board(sample()), config());
  db::ColumnOptions options;
  options.station = b.station;
  options.incident_lines = 1;
  drawColumns(b, options, {ui::SizeStep::kS, ui::SizeStep::kM, ui::SizeStep::kL}, "db_columns");
  options.time_format = db::TimeFormat::kClock;
  options.incident_lines = 2;
  options.split = true;
  options.language = ui::Language::kEnglish;
  options.note = "Stand 15:08";
  options.note_alert = true;
  drawColumns(b, options, {ui::SizeStep::kM, ui::SizeStep::kL}, "db_columns_split_clock");
}

// Parts of one train at Talheim Hbf: RB55, RB56 and RB57 split on the way
// (linked only in a chain), a train with a through coach, a flügel train
// without the link, and what stays apart.
std::vector<Dep> parts() {
  return {
      {"REGIONAL_TRAIN",
       "BRB",
       79556,
       "RB55",
       "Waldheim",
       "15:20",
       "15:23",
       "3",
       nullptr,
       false,
       {},
       "rb55",
       {"rb56"}},
      {"REGIONAL_TRAIN",
       "BRB",
       79856,
       "RB57",
       "Seedorf",
       "15:20",
       "15:23",
       "3",
       nullptr,
       false,
       {3},
       "rb57",
       {"rb56"}},
      {"REGIONAL_TRAIN",
       "BRB",
       79656,
       "RB56",
       "Bergdorf (Hügelland)",
       "15:20",
       "15:25",
       "3",
       nullptr,
       false,
       {2},
       "rb56",
       {"rb55", "rb57"}},
      {"INTERCITY_TRAIN",
       "EN",
       40416,
       nullptr,
       "Nordstadt",
       "15:30",
       nullptr,
       "12",
       nullptr,
       false,
       {},
       "en16",
       {"ic16", "en06"}},
      {"INTERCITY_TRAIN",
       "IC",
       416,
       nullptr,
       "Nordstadt",
       "15:30",
       nullptr,
       "12",
       nullptr,
       false,
       {},
       "ic16",
       {"en16", "en06"}},
      {"INTERCITY_TRAIN",
       "EN",
       40406,
       nullptr,
       "Ostburg Wschodnia",
       "15:30",
       nullptr,
       "12",
       nullptr,
       false,
       {},
       "en06",
       {"en16", "ic16"}},
      {"REGIONAL_TRAIN",
       "RE",
       57931,
       "RE22",
       "Flughafen Talheim",
       "15:40",
       nullptr,
       "8",
       nullptr,
       false,
       {}},
      {"REGIONAL_TRAIN",
       "RE",
       57991,
       "RE22",
       "Burgdorf",
       "15:40",
       nullptr,
       "8",
       nullptr,
       false,
       {}},
      // Cancelled, and its replacement under the line "3": two rows.
      {"CITY_TRAIN", "S", 3120, "S3", "Ostdorf", "15:45", nullptr, "5", nullptr, true, {}},
      {"CITY_TRAIN", "S", 30120, "3", "Ostdorf", "15:45", nullptr, "5", nullptr, false, {}},
      // Same line and minute, other platform: two trains.
      {"REGIONAL_TRAIN", "RB", 4801, "RB7", "Waldheim", "15:50", nullptr, "1", nullptr, false, {}},
      {"REGIONAL_TRAIN", "RB", 4802, "RB7", "Seestadt", "15:50", nullptr, "2", nullptr, false, {}},
      // Linked, but at another minute (the link alone is not enough).
      {"INTER_REGIONAL_TRAIN",
       "FLX",
       1328,
       "30",
       "Weststadt",
       "15:55",
       nullptr,
       "11",
       nullptr,
       false,
       {},
       "flx",
       {"ice"}},
      {"HIGH_SPEED_TRAIN",
       "ICE",
       943,
       nullptr,
       "Weststadt",
       "15:56",
       nullptr,
       "11",
       nullptr,
       false,
       {},
       "ice",
       {"flx"}},
  };
}

void test_parts_of_a_train() {
  const db::Board b = parse(board(parts()), config());
  TEST_ASSERT_EQUAL_STRING("RB55,IC 416,RE22,S3,S3,RB7,RB7,FLX 30,ICE 943",
                           joined(lines(b)).c_str());
  // The split train: one row with the latest time, the messages of all
  // parts and the other destinations.
  const db::Departure& rb = b.departures[0];
  TEST_ASSERT_EQUAL_STRING("Waldheim", rb.destination.c_str());
  TEST_ASSERT_EQUAL(5, rb.delayMinutes());
  TEST_ASSERT_EQUAL(2, rb.messages.size());
  TEST_ASSERT_EQUAL(2, rb.branches.size());
  TEST_ASSERT_EQUAL_STRING("RB57", rb.branches[0].line.c_str());
  TEST_ASSERT_EQUAL_STRING("Seedorf", rb.branches[0].destination.c_str());
  TEST_ASSERT_EQUAL_STRING("Bergdorf (Hügelland)", rb.branches[1].destination.c_str());
  // The train, not its through coach; the coach to the same destination is
  // no branch.
  const db::Departure& ic = b.departures[1];
  TEST_ASSERT_EQUAL_STRING("IC", ic.category.c_str());
  TEST_ASSERT_EQUAL(1, ic.branches.size());
  TEST_ASSERT_EQUAL_STRING("EN 40406", ic.branches[0].line.c_str());
  // Without the link: same line, platform and minute.
  TEST_ASSERT_EQUAL_STRING("Burgdorf", b.departures[2].branches[0].destination.c_str());
  TEST_ASSERT_TRUE(b.departures[3].cancelled);
  TEST_ASSERT_FALSE(b.departures[4].cancelled);
  TEST_ASSERT_TRUE(b.departures[5].branches.empty());
  // A line of digits only gets the category: "FLX 30", "S3".
  TEST_ASSERT_TRUE(b.departures[4].kind == db::Kind::kSuburban);
  TEST_ASSERT_EQUAL_STRING("FLX", b.departures[7].category.c_str());
  TEST_ASSERT_EQUAL_STRING("FLX 30", joined(lines(parse(board(parts()), config(R"({
    "filter": ["flx30"], "filter_mode": "only"})"))))
                                         .c_str());
  // The filter sees each part: without the RB57 the others are still one.
  const db::Board hidden = parse(board(parts()), config(R"({"filter": ["Seedorf"]})"));
  TEST_ASSERT_EQUAL(1, hidden.departures[0].branches.size());
  TEST_ASSERT_EQUAL_STRING("Bergdorf (Hügelland)",
                           hidden.departures[0].branches[0].destination.c_str());

  db::ColumnOptions options;
  options.station = b.station;
  options.incident_lines = 1;
  drawColumns(b, options, {ui::SizeStep::kS, ui::SizeStep::kM, ui::SizeStep::kL},
              "db_columns_parts");
}

void test_replay_and_source() {
  const std::string answer = board(sample());
  db::testing::Replay replay;
  replay.body = &answer;
  db::DbSource source(config(R"({"client_id": "x"})"), replay);
  TEST_ASSERT_TRUE(source.isSetUp());
  // Without the time (just after a start) nothing is asked: no "check the
  // station" from a window in 1970.
  TEST_ASSERT_FALSE(source.fetch(0));
  TEST_ASSERT_FALSE(source.problem(ui::Language::kGerman).settings);
  TEST_ASSERT_TRUE(source.board().departures.empty());
  TEST_ASSERT_TRUE(source.fetch(kNow));
  TEST_ASSERT_EQUAL(11, source.board().departures.size());
  db::DbSource no_access(config(), replay);
  TEST_ASSERT_FALSE(no_access.isSetUp());
  TEST_ASSERT_EQUAL_STRING("Zugang fehlt",
                           no_access.setupMessage(ui::Language::kGerman).message.c_str());
  TEST_ASSERT_TRUE(db::errorForStatus(401) == db::FetchError::kAccess);
  TEST_ASSERT_TRUE(db::errorForStatus(400) == db::FetchError::kStation);
  TEST_ASSERT_TRUE(db::errorForStatus(503) == db::FetchError::kNetwork);
}

void test_setup_answers() {
  TEST_ASSERT_EQUAL_STRING(R"({"ok":true,"station":"Talheim Hbf"})",
                           db::testJson(nullptr, "Talheim Hbf").c_str());
  TEST_ASSERT_EQUAL_STRING(R"({"ok":false,"error":"no_key"})", db::testJson("no_key", "").c_str());
  TEST_ASSERT_EQUAL_STRING("access", db::fetchErrorName(db::FetchError::kAccess));
  TEST_ASSERT_EQUAL_STRING("station", db::fetchErrorName(db::FetchError::kStation));
  TEST_ASSERT_EQUAL_STRING("quota", db::fetchErrorName(db::FetchError::kQuota));
  TEST_ASSERT_EQUAL_STRING("network", db::fetchErrorName(db::FetchError::kNetwork));
}

// An invented list in the format of the built-in one.
const char kTestStations[] =
    "8000001;2;Talheim Hbf\n"
    "8000002;5;Talheim Süd\n"
    "8000003;6;Neu-Talheim\n"
    "8000004;-;Bergtalheimer Weg\n"
    "8000005;4;Großenstraße (Alb)\n"
    "8000006;7;Talheim\n"
    "8000007;3;Mühlbach (Oberbay)\n"
    "8000008;1;Mühlberg Hbf\n"
    "broken line\n"
    "8000009;6;Ästhal";

std::vector<std::string> names(const std::vector<db::StationHit>& hits) {
  std::vector<std::string> out;
  for (const auto& hit : hits) out.push_back(hit.name);
  return out;
}

void assertNames(std::vector<std::string> expected, const char* query, size_t max = 10) {
  const auto got = names(db::searchStations(query, max, kTestStations));
  std::string a, b;
  for (const auto& n : expected) a += n + " | ";
  for (const auto& n : got) b += n + " | ";
  TEST_ASSERT_EQUAL_STRING_MESSAGE(a.c_str(), b.c_str(), query);
}

void test_station_search() {
  // The name itself, then names beginning with it (larger first), then a
  // word beginning with it, then part of a word.
  assertNames({"Talheim", "Talheim Hbf", "Talheim Süd", "Neu-Talheim", "Bergtalheimer Weg"},
              "talheim");
  assertNames({"Talheim"}, "talheim", 1);
  // Every word counts, in any order; "Hauptbahnhof" is "Hbf".
  assertNames({"Talheim Hbf"}, "Hbf Talheim");
  assertNames({"Talheim Hbf"}, "Talheim Hauptbahnhof");
  assertNames({}, "Talheim Nord");
  // Umlauts with and without "e", "ß", brackets and dashes.
  assertNames({"Mühlberg Hbf", "Mühlbach (Oberbay)"}, "Muehl");
  assertNames({"Mühlberg Hbf", "Mühlbach (Oberbay)"}, "MUHL");
  assertNames({"Mühlbach (Oberbay)"}, "muhlbach oberbay");
  assertNames({"Großenstraße (Alb)"}, "grossenstrasse");
  assertNames({"Ästhal"}, "aesthal");
  assertNames({"Neu-Talheim"}, "neu talheim");
  // Seven digits: the EVA number; too short a query finds nothing.
  assertNames({"Mühlbach (Oberbay)"}, "8000007");
  assertNames({}, "8000010");
  assertNames({}, "t");
  assertNames({}, " - ");
  const auto hit = db::searchStations("8000007", 10, kTestStations);
  TEST_ASSERT_EQUAL_STRING("8000007", hit.at(0).eva.c_str());
  TEST_ASSERT_EQUAL_STRING(R"x([{"eva":"8000007","name":"Mühlbach (Oberbay)"}])x",
                           db::stationsJson(hit).c_str());
  TEST_ASSERT_EQUAL_STRING("[]", db::stationsJson({}).c_str());
}

// The built-in list: complete lines and the large stations first.
void test_built_in_station_list() {
  TEST_ASSERT_EQUAL(10, std::strlen(db::kStationListDate));
  size_t lines = 0;
  for (const char* p = db::kStationList; *p != '\0'; ++p) lines += *p == '\n';
  TEST_ASSERT_GREATER_THAN(5000, lines);
  TEST_ASSERT_EQUAL(0, db::searchStations("a", 10).size());  // too short
  const auto munich = db::searchStations("Muenchen Hauptbahnhof", 3);
  TEST_ASSERT_EQUAL_STRING("München Hbf", munich.at(0).name.c_str());
  TEST_ASSERT_EQUAL_STRING("8000261", munich.at(0).eva.c_str());
  TEST_ASSERT_EQUAL_STRING("München Hbf", db::searchStations("münchen", 1).at(0).name.c_str());
  TEST_ASSERT_EQUAL_STRING("Frankfurt (Main) Hbf",
                           db::searchStations("Frankfurt Main", 1).at(0).name.c_str());
  // A name with "Hauptbahnhof" in full.
  TEST_ASSERT_EQUAL_STRING("Berlin Hauptbahnhof",
                           db::searchStations("Berlin Hbf", 1).at(0).name.c_str());
  TEST_ASSERT_EQUAL_STRING("Frankfurt (Main) Hbf",
                           db::searchStations("8000105", 1).at(0).name.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parse_time);
  RUN_TEST(test_config);
  RUN_TEST(test_request_body);
  RUN_TEST(test_entries_per_type);
  RUN_TEST(test_truncated_types);
  RUN_TEST(test_parse_board);
  RUN_TEST(test_parse_rejects_other_answers);
  RUN_TEST(test_kinds_and_limit);
  RUN_TEST(test_filter);
  RUN_TEST(test_symbol_label);
  RUN_TEST(test_band_part);
  RUN_TEST(test_column_messages);
  RUN_TEST(test_column_message_marks_its_train);
  RUN_TEST(test_column_images);
  RUN_TEST(test_parts_of_a_train);
  RUN_TEST(test_replay_and_source);
  RUN_TEST(test_setup_answers);
  RUN_TEST(test_station_search);
  RUN_TEST(test_built_in_station_list);
  return UNITY_END();
}
