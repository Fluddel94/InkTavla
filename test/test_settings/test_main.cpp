// Settings page: access (one-time code, session, time limit), saving the
// configuration and secrets, and the setup help of the widgets (station
// search, lines with example destinations, place search) with saved
// responses of the MVG API and Open-Meteo (2026-10-25).

#include <unity.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "core/firmware_check.h"
#include "core/secrets.h"
#include "core/settings_api.h"
#include "core/settings_session.h"
#include "widgets/app.h"
#include "widgets/mvg/setup.h"
#include "widgets/registry.h"
#include "widgets/weather/setup.h"

using core::SettingsSession;

namespace {

constexpr int64_t kMinute = 60 * 1000;

// Predictable "random" numbers.
struct Counter {
  uint32_t next = 482913;
  uint32_t operator()() { return next++; }
};

class MemoryStore : public core::ConfigStore {
 public:
  bool write(const char* path, const std::string& data) override {
    if (fail_write) return false;
    files[path] = data;
    return true;
  }
  bool rename(const char* from, const char* to) override {
    if (files.count(from) == 0) return false;
    files[to] = files[from];
    files.erase(from);
    return true;
  }
  bool read(const char* path, std::string& data) override {
    if (files.count(path) == 0) return false;
    data = files[path];
    return true;
  }
  std::map<std::string, std::string> files;
  bool fail_write = false;
};

class MemorySecrets : public core::SecretStore {
 public:
  bool write(const char* name, const std::string& value) override {
    if (fail_write) return false;
    values[name] = value;
    return true;
  }
  bool erase(const char* name) override {
    values.erase(name);
    return true;
  }
  bool read(const char* name, std::string& value) override {
    if (values.count(name) == 0) return false;
    value = values[name];
    return true;
  }
  std::map<std::string, std::string> values;
  bool fail_write = false;
};

JsonDocument fixture(const char* name, const JsonDocument* filter = nullptr) {
  std::ifstream file(std::string("test/fixtures/settings/") + name, std::ios::binary);
  std::stringstream buffer;
  buffer << file.rdbuf();
  JsonDocument doc;
  if (filter != nullptr) {
    deserializeJson(doc, buffer.str(), DeserializationOption::Filter(*filter));
  } else {
    deserializeJson(doc, buffer.str());
  }
  return doc;
}

JsonDocument parse(const std::string& json) {
  JsonDocument doc;
  deserializeJson(doc, json);
  return doc;
}

}  // namespace

void setUp() {}
void tearDown() {}

// --- Access ------------------------------------------------------------------

void test_open_shows_a_six_digit_code() {
  Counter random;
  SettingsSession s(std::ref(random));
  TEST_ASSERT_FALSE(s.isOpen(0));
  s.open(1000);
  TEST_ASSERT_TRUE(s.isOpen(1000));
  TEST_ASSERT_EQUAL_STRING("482913", s.code().c_str());
  random.next = 7;
  s.open(2000);  // a new code each time
  TEST_ASSERT_EQUAL_STRING("000007", s.code().c_str());
}

void test_login_with_the_code() {
  Counter random;
  SettingsSession s(std::ref(random));
  s.open(0);
  std::string token;
  TEST_ASSERT_TRUE(s.login("111111", 1000, token) == SettingsSession::Login::kWrongCode);
  TEST_ASSERT_TRUE(token.empty());
  TEST_ASSERT_TRUE(s.login("482 913", 2000, token) == SettingsSession::Login::kOk);
  TEST_ASSERT_EQUAL_size_t(32, token.size());
  TEST_ASSERT_TRUE(s.authorized(token, 3000));
  TEST_ASSERT_FALSE(s.authorized("", 3000));
  TEST_ASSERT_FALSE(s.authorized(token.substr(0, 31) + "x", 3000));
  // A second login (other browser) replaces the first session.
  std::string second;
  TEST_ASSERT_TRUE(s.login("482913", 4000, second) == SettingsSession::Login::kOk);
  TEST_ASSERT_FALSE(s.authorized(token, 5000));
  TEST_ASSERT_TRUE(s.authorized(second, 5000));
  // The first browser is told why, and the code stays valid.
  TEST_ASSERT_TRUE(s.replaced(token, 5000));
  TEST_ASSERT_FALSE(s.replaced(second, 5000));
  TEST_ASSERT_FALSE(s.replaced("", 5000));
  std::string third;
  TEST_ASSERT_TRUE(s.login("482913", 6000, third) == SettingsSession::Login::kOk);
  TEST_ASSERT_TRUE(s.replaced(second, 7000));
  // Opening the page again (or closing it) forgets the replaced session.
  s.open(8000);
  TEST_ASSERT_FALSE(s.replaced(second, 9000));
  TEST_ASSERT_FALSE(s.replaced(third, 9000));
}

void test_five_wrong_codes_close_the_page() {
  Counter random;
  SettingsSession s(std::ref(random));
  s.open(0);
  std::string token;
  for (int i = 0; i < 4; i++) {
    TEST_ASSERT_TRUE(s.login("000000", 1000, token) == SettingsSession::Login::kWrongCode);
  }
  TEST_ASSERT_TRUE(s.login("000000", 1000, token) == SettingsSession::Login::kClosed);
  TEST_ASSERT_FALSE(s.isOpen(1000));
  TEST_ASSERT_TRUE(s.login("482913", 1000, token) == SettingsSession::Login::kClosed);
}

void test_closes_30_minutes_after_the_last_action() {
  Counter random;
  SettingsSession s(std::ref(random));
  s.open(0);
  std::string token;
  s.login("482913", kMinute, token);  // a login counts as an action
  s.touch(20 * kMinute);
  TEST_ASSERT_TRUE(s.authorized(token, 49 * kMinute));
  TEST_ASSERT_EQUAL_INT64(50 * kMinute, s.closesAtMs());
  TEST_ASSERT_FALSE(s.isOpen(50 * kMinute));
  TEST_ASSERT_FALSE(s.authorized(token, 50 * kMinute));
  s.touch(51 * kMinute);  // does not open it again
  TEST_ASSERT_FALSE(s.isOpen(51 * kMinute));
}

void test_open_again_after_a_restart() {
  Counter random;
  SettingsSession s(std::ref(random));
  s.open(0);
  std::string token;
  s.login("482913", 0, token);
  const SettingsSession::Snapshot snap = s.snapshot(10 * kMinute);
  TEST_ASSERT_EQUAL_INT64(20 * kMinute, snap.remaining_ms);

  // New start: the clock begins at 0 again.
  SettingsSession after(std::ref(random));
  after.restore(snap, 0);
  TEST_ASSERT_TRUE(after.isOpen(0));
  TEST_ASSERT_EQUAL_STRING("482913", after.code().c_str());
  TEST_ASSERT_TRUE(after.authorized(token, 1000));
  TEST_ASSERT_FALSE(after.isOpen(20 * kMinute));

  // Invalid or used up: stays closed.
  SettingsSession other(std::ref(random));
  other.restore(SettingsSession::Snapshot{}, 0);
  TEST_ASSERT_FALSE(other.isOpen(0));
  TEST_ASSERT_EQUAL_UINT32(0, s.snapshot(31 * kMinute).magic);
}

void test_closing_time_on_the_display() {
  // Moves on the display only in steps of 5 minutes (each refresh flashes).
  TEST_ASSERT_EQUAL_INT64(30 * kMinute, SettingsSession::shownClose(0, 30 * kMinute));
  TEST_ASSERT_EQUAL_INT64(30 * kMinute, SettingsSession::shownClose(30 * kMinute, 34 * kMinute));
  TEST_ASSERT_EQUAL_INT64(35 * kMinute, SettingsSession::shownClose(30 * kMinute, 35 * kMinute));
  TEST_ASSERT_EQUAL_INT64(20 * kMinute, SettingsSession::shownClose(30 * kMinute, 20 * kMinute));
}

void test_token_from_the_cookie_header() {
  TEST_ASSERT_EQUAL_STRING("abc", SettingsSession::tokenFromCookie("inktavla_session=abc").c_str());
  TEST_ASSERT_EQUAL_STRING(
      "abc", SettingsSession::tokenFromCookie("x=1; inktavla_session=abc; y=2").c_str());
  TEST_ASSERT_EQUAL_STRING("", SettingsSession::tokenFromCookie("my_inktavla_session=abc").c_str());
  TEST_ASSERT_EQUAL_STRING("", SettingsSession::tokenFromCookie("").c_str());
}

void test_no_access_before_the_login() {
  Counter random;
  SettingsSession s(std::ref(random));
  std::string token;
  TEST_ASSERT_TRUE(s.login("482913", 0, token) == SettingsSession::Login::kClosed);
  s.open(0);
  // Nobody is logged in yet: an empty cookie must not match.
  TEST_ASSERT_FALSE(s.authorized("", 1000));
  TEST_ASSERT_FALSE(s.replaced("", 1000));
  TEST_ASSERT_TRUE(s.login("482913", 1000, token) == SettingsSession::Login::kOk);
  s.close();
  TEST_ASSERT_FALSE(s.authorized(token, 2000));
  TEST_ASSERT_EQUAL_UINT32(0, s.snapshot(2000).magic);
}

void test_wrong_codes_are_counted_from_the_last_login() {
  Counter random;
  SettingsSession s(std::ref(random));
  s.open(0);
  std::string token;
  for (int i = 0; i < 4; i++) s.login("000000", 1000, token);
  TEST_ASSERT_TRUE(s.login("482913", 1000, token) == SettingsSession::Login::kOk);
  for (int i = 0; i < 4; i++) {
    TEST_ASSERT_TRUE(s.login("000000", 1000, token) == SettingsSession::Login::kWrongCode);
  }
  TEST_ASSERT_TRUE(s.isOpen(1000));
}

void test_a_damaged_snapshot_is_not_trusted() {
  Counter random;
  SettingsSession s(std::ref(random));
  s.open(0);
  std::string token;
  s.login("482913", 0, token);
  const SettingsSession::Snapshot good = s.snapshot(kMinute);
  const auto opens = [&](const SettingsSession::Snapshot& snap) {
    SettingsSession other(std::ref(random));
    other.restore(snap, 0);
    return other.isOpen(0);
  };
  TEST_ASSERT_TRUE(opens(good));
  SettingsSession::Snapshot bad = good;
  bad.magic++;
  TEST_ASSERT_FALSE(opens(bad));
  bad = good;
  bad.remaining_ms = 0;
  TEST_ASSERT_FALSE(opens(bad));
  bad.remaining_ms = SettingsSession::kTimeoutMs + 1;
  TEST_ASSERT_FALSE(opens(bad));
  bad = good;
  bad.code[5] = '\0';  // too short
  TEST_ASSERT_FALSE(opens(bad));
  bad = good;
  bad.code[0] = 'x';
  TEST_ASSERT_FALSE(opens(bad));
  // A cut token: the page opens, but nobody is logged in.
  bad = good;
  bad.token[31] = '\0';
  SettingsSession other(std::ref(random));
  other.restore(bad, 0);
  TEST_ASSERT_TRUE(other.isOpen(0));
  TEST_ASSERT_FALSE(other.authorized("", 0));
  TEST_ASSERT_FALSE(other.authorized(token.substr(0, 31), 0));
}

// --- Routes ------------------------------------------------------------------
// The web server (core/settings_server.cpp) is only built for the device, so
// these tests read its source: every route has to be listed here with the
// login check it makes.

enum class Access {
  kOpen,     // without login
  kAction,   // login; starts the 30 minutes again
  kPassive,  // login; only looks (or closes the page)
  kUpload,   // login checked while the file arrives
};

struct Route {
  const char* path;
  const char* handler;
  Access access;
};

constexpr Route kRoutes[] = {
    {"/", "handlePage", Access::kOpen},
    {"/api/login", "handleLogin", Access::kOpen},
    {"/api/state", "handleState", Access::kAction},
    {"/api/ping", "handlePing", Access::kPassive},
    {"/api/close", "handleClose", Access::kPassive},
    {"/api/config", "handleSave", Access::kAction},
    {"/api/reset", "handleReset", Access::kAction},
    {"/api/restart", "handleRestart", Access::kAction},
    {"/api/config/download", "handleDownload", Access::kAction},
    {"/api/wifi/scan", "handleScan", Access::kAction},
    {"/api/wifi", "handleWifi", Access::kAction},
    {"/api/wifi/status", "handleWifiStatus", Access::kPassive},
    {"/api/firmware", "handleFirmwareDone", Access::kUpload},
    {"/api/update/check", "handleUpdateCheck", Access::kAction},
    {"/api/update/install", "handleUpdateInstall", Access::kAction},
    {"/api/update/status", "handleUpdateStatus", Access::kPassive},
    {"/api/system", "handleSystem", Access::kPassive},
    {"/api/log", "handleLog", Access::kPassive},
};

std::string serverSource() {
  std::ifstream file("lib/core/src/core/settings_server.cpp", std::ios::binary);
  std::stringstream buffer;
  buffer << file.rdbuf();
  std::string text = buffer.str();
  text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
  return text;
}

// The lines between "void name(...) {" and its closing brace, "" if missing.
std::string functionBody(const std::string& source, const std::string& name) {
  size_t pos = source.find("\nvoid " + name + "(");
  if (pos == std::string::npos) return "";
  pos = source.find("{\n", pos);
  const size_t end = source.find("\n}\n", pos);
  if (pos == std::string::npos || end == std::string::npos) return "";
  return source.substr(pos + 2, end - pos - 1);
}

bool startsWith(const std::string& text, const std::string& start) {
  return text.rfind(start, 0) == 0;
}

size_t countOf(const std::string& text, const std::string& part) {
  size_t count = 0;
  for (size_t pos = text.find(part); pos != std::string::npos; pos = text.find(part, pos + 1)) {
    count++;
  }
  return count;
}

void test_every_route_is_listed() {
  const std::string source = serverSource();
  const std::string registered = functionBody(source, "registerRoutes");
  TEST_ASSERT_FALSE(registered.empty());
  for (const Route& r : kRoutes) {
    const std::string start = std::string("server.on(\"") + r.path + "\", ";
    const size_t pos = registered.find(start);
    TEST_ASSERT_TRUE_MESSAGE(pos != std::string::npos, r.path);
    const std::string line = registered.substr(pos, registered.find('\n', pos) - pos);
    TEST_ASSERT_TRUE_MESSAGE(line.find(std::string(", ") + r.handler) != std::string::npos, r.path);
  }
  // Besides them only the loop over the routes of the widgets. A new route
  // belongs into kRoutes above.
  TEST_ASSERT_EQUAL_size_t(std::size(kRoutes) + 1, countOf(source, "server.on("));
  TEST_ASSERT_TRUE(registered.find("[&r] { handleRoute(r); }") != std::string::npos);
  TEST_ASSERT_EQUAL_size_t(0, countOf(source, "server.addHandler("));
  TEST_ASSERT_EQUAL_size_t(0, countOf(source, "server.serveStatic("));
}

void test_routes_ask_for_the_login_first() {
  const std::string source = serverSource();
  for (const Route& r : kRoutes) {
    const std::string body = functionBody(source, r.handler);
    TEST_ASSERT_FALSE_MESSAGE(body.empty(), r.handler);
    switch (r.access) {
      case Access::kOpen:
        TEST_ASSERT_TRUE_MESSAGE(body.find("authorized(") == std::string::npos, r.handler);
        break;
      case Access::kAction:
        TEST_ASSERT_TRUE_MESSAGE(startsWith(body, "  if (!authorized()) return;"), r.handler);
        break;
      case Access::kPassive:
        TEST_ASSERT_TRUE_MESSAGE(startsWith(body, "  if (!authorized(true)) return;"), r.handler);
        break;
      case Access::kUpload:
        TEST_ASSERT_TRUE_MESSAGE(startsWith(body, "  if (upload == nullptr || !upload->allowed) {"),
                                 r.handler);
        break;
    }
  }
  TEST_ASSERT_TRUE(startsWith(functionBody(source, "handleRoute"), "  if (!authorized()) return;"));
  // The uploaded file: refused before anything is written.
  const std::string part = functionBody(source, "handleFirmwarePart");
  const size_t check = part.find("upload->allowed = session.authorized(cookieToken(), now);");
  const size_t refuse = part.find("if (!upload->allowed) {");
  const size_t write = part.find("upload->writer.begin();");
  TEST_ASSERT_TRUE(check != std::string::npos);
  TEST_ASSERT_TRUE(refuse != std::string::npos);
  TEST_ASSERT_TRUE(write != std::string::npos);
  TEST_ASSERT_TRUE(check < refuse && refuse < write);
}

// --- Saving ------------------------------------------------------------------

void test_save_a_valid_configuration_and_a_secret() {
  MemoryStore store;
  MemorySecrets secrets;
  const core::SettingsSaveResult r = core::saveSettings(
      R"({"config": {"language": "en", "widgets": {"weather": {"latitude": 47.8766,
        "longitude": 11.7018, "name": "Holzkirchen"}}},
        "secrets": {"calendar_url": "webcal://example.com/basic.ics"}})",
      store, widgets::widgetSecrets(), widgets::validateConfig, &secrets);
  TEST_ASSERT_EQUAL_INT(200, r.status);
  TEST_ASSERT_TRUE(r.restart);
  TEST_ASSERT_TRUE(parse(r.json)["saved"].as<bool>());
  const JsonDocument saved = parse(store.files["/config.json"]);
  TEST_ASSERT_EQUAL_STRING("en", saved["language"]);
  TEST_ASSERT_EQUAL_STRING("Holzkirchen", saved["widgets"]["weather"]["name"]);
  TEST_ASSERT_EQUAL_size_t(0, store.files.count("/config.json.tmp"));
  TEST_ASSERT_EQUAL_STRING("webcal://example.com/basic.ics",
                           secrets.values["calendar_url"].c_str());
  // The secret is never part of the file.
  TEST_ASSERT_EQUAL_size_t(std::string::npos, store.files["/config.json"].find("example.com"));
}

void test_problems_are_returned_and_nothing_is_saved() {
  MemoryStore store;
  store.files["/config.json"] = "{\"language\": \"de\"}";
  MemorySecrets secrets;
  const std::string body =
      R"({"config": {"display": {"full_refresh_minutes": 0}, "langauge": "en"}})";
  core::SettingsSaveResult r =
      core::saveSettings(body, store, widgets::widgetSecrets(), widgets::validateConfig, &secrets);
  TEST_ASSERT_EQUAL_INT(422, r.status);
  TEST_ASSERT_FALSE(r.restart);
  const JsonDocument reply = parse(r.json);
  TEST_ASSERT_FALSE(reply["saved"].as<bool>());
  TEST_ASSERT_EQUAL_size_t(2, reply["issues"].size());  // the value and the typing error
  bool refresh = false;
  for (JsonObjectConst i : reply["issues"].as<JsonArrayConst>()) {
    refresh = refresh || i["path"] == "display.full_refresh_minutes";
    TEST_ASSERT_FALSE(i["blocking"].as<bool>());
  }
  TEST_ASSERT_TRUE(refresh);
  TEST_ASSERT_EQUAL_STRING("{\"language\": \"de\"}", store.files["/config.json"].c_str());

  // "Save anyway": invalid values fall back to their defaults, like over USB.
  r = core::saveSettings(R"({"force": true, "config": {"display": {"full_refresh_minutes": 0}}})",
                         store, widgets::widgetSecrets(), widgets::validateConfig, &secrets);
  TEST_ASSERT_EQUAL_INT(200, r.status);
  TEST_ASSERT_TRUE(r.restart);
}

void test_a_bad_secret_is_never_saved() {
  MemoryStore store;
  MemorySecrets secrets;
  secrets.values["calendar_url"] = "https://example.com/old.ics";
  core::SettingsSaveResult r = core::saveSettings(
      R"({"force": true, "config": {}, "secrets": {"calendar_url": "http://example.com/a.ics"}})",
      store, widgets::widgetSecrets(), widgets::validateConfig, &secrets);
  TEST_ASSERT_EQUAL_INT(422, r.status);
  const JsonDocument reply = parse(r.json);
  TEST_ASSERT_EQUAL_STRING("secrets.calendar_url", reply["issues"][0]["path"]);
  TEST_ASSERT_TRUE(reply["issues"][0]["blocking"].as<bool>());
  TEST_ASSERT_EQUAL_size_t(0, store.files.count("/config.json"));
  // The message never repeats the value.
  TEST_ASSERT_EQUAL_size_t(std::string::npos, r.json.find("example.com"));
  TEST_ASSERT_EQUAL_STRING("https://example.com/old.ics", secrets.values["calendar_url"].c_str());

  // null removes it.
  r = core::saveSettings(R"({"config": {}, "secrets": {"calendar_url": null}})", store,
                         widgets::widgetSecrets(), widgets::validateConfig, &secrets);
  TEST_ASSERT_EQUAL_INT(200, r.status);
  TEST_ASSERT_EQUAL_size_t(0, secrets.values.count("calendar_url"));
}

void test_a_calendar_address_in_the_file_is_never_stored() {
  MemoryStore store;
  MemorySecrets secrets;
  const std::string body = R"({"config": {"widgets": {"calendar": {"days": 7,
      "url": "https://calendar.example.org/private.ics", "ical": "https://a.example.org/x.ics",
      "ical_url": "https://b.example.org/y.ics", "address": "https://c.example.org/z.ics"}}}})";
  // The check reports it (not blocking), so nothing is saved without force.
  core::SettingsSaveResult r =
      core::saveSettings(body, store, widgets::widgetSecrets(), widgets::validateConfig, &secrets);
  TEST_ASSERT_EQUAL_INT(422, r.status);
  const JsonDocument reply = parse(r.json);
  TEST_ASSERT_EQUAL_STRING("widgets.calendar.url", reply["issues"][0]["path"]);
  TEST_ASSERT_FALSE(reply["issues"][0]["blocking"].as<bool>());
  TEST_ASSERT_EQUAL_size_t(0, store.files.count("/config.json"));
  // "Save anyway": saved, but without the four keys.
  r = core::saveSettings(body.substr(0, body.size() - 1) + R"(, "force": true})", store,
                         widgets::widgetSecrets(), widgets::validateConfig, &secrets);
  TEST_ASSERT_EQUAL_INT(200, r.status);
  const std::string& file = store.files["/config.json"];
  TEST_ASSERT_EQUAL_size_t(std::string::npos, file.find("example.org"));
  const JsonDocument saved = parse(file);
  TEST_ASSERT_EQUAL_INT(7, saved["widgets"]["calendar"]["days"]);
  for (const char* key : widgets::calendar::kSecret.config_keys) {
    TEST_ASSERT_TRUE_MESSAGE(saved["widgets"]["calendar"][key].isUnbound(), key);
  }
  TEST_ASSERT_TRUE(secrets.values.empty());  // not moved into the secrets either
  // A file written by an older firmware: the page and the backup never see it.
  store.files["/config.json"] =
      R"({"widgets": {"calendar": {"days": 3, "url": "https://calendar.example.org/p.ics"}}})";
  const std::string shown = core::storedConfig(store, widgets::widgetSecrets());
  TEST_ASSERT_EQUAL_size_t(std::string::npos, shown.find("example.org"));
  TEST_ASSERT_EQUAL_INT(3, parse(shown)["widgets"]["calendar"]["days"]);
}

void test_secrets_are_saved_before_the_file() {
  MemoryStore store;
  store.files["/config.json"] = "{\"language\": \"de\"}";
  MemorySecrets secrets;
  secrets.fail_write = true;
  const core::SettingsSaveResult r = core::saveSettings(
      R"({"config": {"language": "en"},
        "secrets": {"calendar_url": "https://calendar.example.org/private.ics"}})",
      store, widgets::widgetSecrets(), widgets::validateConfig, &secrets);
  TEST_ASSERT_EQUAL_INT(500, r.status);
  TEST_ASSERT_FALSE(r.restart);
  // The old file stays, so settings and secret still belong together.
  TEST_ASSERT_EQUAL_STRING("{\"language\": \"de\"}", store.files["/config.json"].c_str());
}

void test_bad_requests_and_write_errors() {
  MemoryStore store;
  MemorySecrets secrets;
  TEST_ASSERT_EQUAL_INT(
      400, core::saveSettings("[1]", store, widgets::widgetSecrets(), nullptr, &secrets).status);
  TEST_ASSERT_EQUAL_INT(
      400, core::saveSettings("{", store, widgets::widgetSecrets(), nullptr, &secrets).status);
  TEST_ASSERT_EQUAL_INT(
      400,
      core::saveSettings("{\"x\": 1}", store, widgets::widgetSecrets(), nullptr, &secrets).status);
  store.fail_write = true;
  TEST_ASSERT_EQUAL_INT(500, core::saveSettings("{\"config\": {}}", store, widgets::widgetSecrets(),
                                                nullptr, &secrets)
                                 .status);
}

void test_reset_and_stored_configuration() {
  MemoryStore store;
  std::string problem;
  TEST_ASSERT_EQUAL_STRING("{}",
                           core::storedConfig(store, widgets::widgetSecrets(), &problem).c_str());
  TEST_ASSERT_EQUAL_STRING("no configuration file", problem.c_str());
  store.files["/config.json"] = "{\"language\": \"en\"}";
  TEST_ASSERT_EQUAL_STRING("{\"language\": \"en\"}",
                           core::storedConfig(store, widgets::widgetSecrets()).c_str());
  store.files["/config.json"] = "{broken";
  TEST_ASSERT_EQUAL_STRING("{}", core::storedConfig(store, widgets::widgetSecrets()).c_str());
  // Resetting also clears the secrets of all widgets (calendar address,
  // TomTom key, ...).
  MemorySecrets secrets;
  for (const core::SecretSpec& s : widgets::widgetSecrets()) secrets.values[s.name] = "abc123";
  const core::SettingsSaveResult r = core::resetSettings(store, widgets::widgetSecrets(), secrets);
  TEST_ASSERT_TRUE(r.restart);
  TEST_ASSERT_EQUAL_STRING("{}\n", store.files["/config.json"].c_str());
  TEST_ASSERT_EQUAL_size_t(0, secrets.values.size());
}

// What the device reports about the secrets ("INKTAVLA INFO", /api/state), byte
// for byte; never a value.
void test_secrets_of_the_widgets_are_reported_as_set_or_unset() {
  const core::SecretList& list = widgets::widgetSecrets();
  // Devices keep these names in their NVS: never rename them. Further
  // widgets add their own; the checks below go over the whole list.
  TEST_ASSERT_TRUE(core::isKnownSecret(list, "calendar_url"));
  TEST_ASSERT_TRUE(core::isKnownSecret(list, "tomtom_key"));
  for (const core::SecretSpec& s : list) TEST_ASSERT_TRUE(std::string(s.name).size() <= 15);
  // A wrong section name would leave the secret in the file.
  for (const widgets::WidgetType& type : widgets::widgetTypes()) {
    if (type.secret != nullptr) TEST_ASSERT_EQUAL_STRING(type.id, type.secret->widget);
  }
  MemorySecrets secrets;
  secrets.values["tomtom_key"] = "abc123";
  std::string states;
  JsonDocument expected;
  for (const core::SecretSpec& s : list) {
    const bool set = std::string(s.name) == "tomtom_key";
    states += std::string(" ") + s.name + (set ? "=set" : "=unset");
    expected["secrets"][s.name] = set;
  }
  TEST_ASSERT_EQUAL_STRING(states.c_str(), core::secretStates(list, secrets).c_str());
  JsonDocument state;
  core::addSecretStates(state["secrets"].to<JsonObject>(), list, secrets);
  std::string json;
  std::string expected_json;
  serializeJson(state, json);
  serializeJson(expected, expected_json);
  TEST_ASSERT_EQUAL_STRING(expected_json.c_str(), json.c_str());
  // Every key that could hold a secret leaves the file.
  JsonDocument doc;
  for (const core::SecretSpec& s : list) {
    for (const char* key : s.config_keys) {
      if (key != nullptr) doc["widgets"][s.widget][key] = "value";
    }
  }
  TEST_ASSERT_TRUE(core::stripSecrets(doc.as<JsonObject>(), list));
  for (const core::SecretSpec& s : list) {
    TEST_ASSERT_EQUAL_size_t_MESSAGE(0, doc["widgets"][s.widget].size(), s.name);
  }
}

// --- Setup help of the widgets ----------------------------------------------------

void test_mvg_station_search() {
  const JsonDocument filter = widgets::mvg::locationsFilter();
  const JsonDocument doc = fixture("mvg_locations_pasing_20261025.json", &filter);
  const JsonDocument out = parse(widgets::mvg::stationsJson(doc.as<JsonArrayConst>()));
  TEST_ASSERT_EQUAL_size_t(7, out.size());  // points of interest are left out
  TEST_ASSERT_EQUAL_STRING("de:09162:10", out[0]["id"]);
  TEST_ASSERT_EQUAL_STRING("Pasing", out[0]["name"]);
  TEST_ASSERT_EQUAL_STRING("München", out[0]["place"]);
  TEST_ASSERT_EQUAL_STRING("STBZ", out[0]["types"]);
  TEST_ASSERT_EQUAL_STRING("Gräfelfing", out[6]["place"]);

  // Outside Munich the place tells the stations apart.
  const JsonDocument holz = fixture("mvg_locations_holzkirchen_20261025.json", &filter);
  const JsonDocument h = parse(widgets::mvg::stationsJson(holz.as<JsonArrayConst>(), 3));
  TEST_ASSERT_EQUAL_size_t(3, h.size());
  TEST_ASSERT_EQUAL_STRING("Holzkirchen (Kr Miesbach)", h[0]["place"]);
  TEST_ASSERT_EQUAL_STRING("Alling (Obb.)", h[1]["place"]);
}

void test_mvg_lines_with_example_destinations() {
  widgets::mvg::LineCatalog catalog;
  const JsonDocument lines = fixture("mvg_lines_pasing_20261025.json");
  catalog.addLines(lines.as<JsonArrayConst>());
  // 43 entries without the two replacement services, "RE 96" and "RE96" are
  // one line.
  TEST_ASSERT_EQUAL_size_t(40, catalog.size());

  std::ifstream file("test/fixtures/mvg/pasing_20261019.json", std::ios::binary);
  JsonDocument deps;
  const JsonDocument filter = widgets::mvg::sampleDeparturesFilter();
  deserializeJson(deps, file, DeserializationOption::Filter(filter));
  catalog.addDepartures(deps.as<JsonArrayConst>());

  const JsonDocument out = parse(catalog.toJson());
  // S-Bahn first, by number: S2, S3, S4, ...
  TEST_ASSERT_GREATER_THAN_size_t(1, out.size());
  TEST_ASSERT_EQUAL_STRING("S2", out[0]["key"]);
  TEST_ASSERT_EQUAL_STRING("S", out[0]["type"]);
  TEST_ASSERT_EQUAL_STRING("S3", out[1]["key"]);
  JsonObjectConst s4;
  JsonObjectConst re80;
  JsonObjectConst n19;
  JsonObjectConst tram14;
  for (JsonObjectConst l : out.as<JsonArrayConst>()) {
    const std::string key = l["key"];
    if (key == "S4") s4 = l;
    if (key == "RE80") re80 = l;
    if (key == "N19") n19 = l;
    if (key == "14") tram14 = l;
  }
  TEST_ASSERT_FALSE(s4.isNull());
  TEST_ASSERT_EQUAL_STRING("Trudering", s4["H"][0]);
  TEST_ASSERT_TRUE(s4["H"].size() <= widgets::mvg::LineCatalog::kDestinations);
  TEST_ASSERT_EQUAL_STRING("RE 80", re80["label"]);
  TEST_ASSERT_EQUAL_STRING("Z", re80["type"]);
  TEST_ASSERT_EQUAL_STRING("T", n19["type"]);
  // Night tram after the day trams.
  size_t i14 = 0;
  size_t iN19 = 0;
  for (size_t i = 0; i < out.size(); i++) {
    if (out[i]["key"] == "14") i14 = i;
    if (out[i]["key"] == "N19") iN19 = i;
  }
  TEST_ASSERT_TRUE(i14 < iN19);
  TEST_ASSERT_FALSE(tram14.isNull());
  // No replacement services, no collective labels.
  TEST_ASSERT_EQUAL_size_t(std::string::npos, catalog.toJson().find("SEV"));
  TEST_ASSERT_EQUAL_size_t(std::string::npos, catalog.toJson().find('/'));
}

void test_mvg_setup_urls() {
  TEST_ASSERT_EQUAL_STRING("https://www.mvg.de/api/bgw-pt/v3/locations?query=M%C3%BCnchen%20Hbf",
                           widgets::mvg::locationsUrl("München Hbf").c_str());
  TEST_ASSERT_EQUAL_STRING("https://www.mvg.de/api/bgw-pt/v3/lines/de%3A09162%3A10",
                           widgets::mvg::linesUrl("de:09162:10").c_str());
  TEST_ASSERT_EQUAL_STRING(
      "https://www.mvg.de/api/bgw-pt/v3/departures?globalId=de%3A09162%3A10&limit=100"
      "&offsetInMinutes=120&transportTypes=SBAHN,UBAHN,TRAM,BUS,REGIONAL_BUS,BAHN",
      widgets::mvg::sampleDeparturesUrl("de:09162:10", 120).c_str());
}

void test_weather_place_search() {
  const JsonDocument filter = widgets::weather::placeSearchFilter();
  const JsonDocument doc = fixture("openmeteo_geocoding_holzkirchen_20261025.json", &filter);
  const JsonDocument out = parse(widgets::weather::placesJson(doc.as<JsonObjectConst>()));
  TEST_ASSERT_EQUAL_size_t(5, out.size());
  TEST_ASSERT_EQUAL_STRING("Holzkirchen", out[1]["name"]);
  TEST_ASSERT_EQUAL_STRING("Bayern, Landkreis Miesbach", out[1]["region"]);
  TEST_ASSERT_EQUAL_INT(478766, static_cast<int>(out[1]["lat"].as<double>() * 10000 + 0.5));
  TEST_ASSERT_EQUAL_INT(117018, static_cast<int>(out[1]["lon"].as<double>() * 10000 + 0.5));
  TEST_ASSERT_EQUAL_STRING(
      "https://geocoding-api.open-meteo.com/v1/search?name=Holzkirchen&count=8&language=de"
      "&format=json",
      widgets::weather::placeSearchUrl("Holzkirchen", "de").c_str());
  // Nothing found: an empty list.
  TEST_ASSERT_EQUAL_STRING("[]",
                           widgets::weather::placesJson(parse("{}").as<JsonObjectConst>()).c_str());
}

// --- Firmware upload -------------------------------------------------------------

namespace {

// Image header, segment header and the start of the app description
// (magic word 0xABCD5432, little endian); app = false: like a bootloader.
std::vector<uint8_t> image(uint8_t magic, uint16_t chip, const std::string& body, bool app = true) {
  std::vector<uint8_t> data(36, 0);
  data[0] = magic;
  data[12] = static_cast<uint8_t>(chip & 0xFF);
  data[13] = static_cast<uint8_t>(chip >> 8);
  if (app) {
    data[32] = 0x32;
    data[33] = 0x54;
    data[34] = 0xCD;
    data[35] = 0xAB;
  }
  data.insert(data.end(), body.begin(), body.end());
  return data;
}

// Feeds in pieces of `step` bytes (the marker may be split between them).
core::FirmwareCheck feedAll(const std::vector<uint8_t>& data, size_t step) {
  core::FirmwareCheck check;
  for (size_t i = 0; i < data.size(); i += step) {
    const size_t n = std::min(step, data.size() - i);
    if (!check.feed(data.data() + i, n)) break;
  }
  return check;
}

}  // namespace

void test_firmware_check() {
  const std::string marker = core::kFirmwareMarker;
  const auto good = image(0xE9, 9, "abc InkTavla/firm" + std::string("xx") + marker + " end");
  for (size_t step : {1, 3, 7, 64}) {
    TEST_ASSERT_TRUE(feedAll(good, step).complete());
  }
  // Without the marker (another project), for another chip, no image.
  TEST_ASSERT_FALSE(feedAll(image(0xE9, 9, "some other firmware"), 5).complete());
  TEST_ASSERT_TRUE(feedAll(image(0xE9, 9, "some other firmware"), 5).headerOk());
  core::FirmwareCheck esp32 = feedAll(image(0xE9, 0, marker), 4);
  TEST_ASSERT_FALSE(esp32.headerOk());
  TEST_ASSERT_FALSE(esp32.complete());
  core::FirmwareCheck check;
  const auto littlefs = image(0x00, 9, marker);
  TEST_ASSERT_FALSE(check.feed(littlefs.data(), littlefs.size()));
  // The whole flash image (firmware-full.bin) starts with the bootloader:
  // an ESP32-S3 image without app description, the marker comes later.
  core::FirmwareCheck full = feedAll(image(0xE9, 9, marker, false), 7);
  TEST_ASSERT_FALSE(full.headerOk());
  TEST_ASSERT_FALSE(full.complete());
}

void test_new_firmware_is_confirmed_when_it_runs() {
  TEST_ASSERT_FALSE(core::firmwareConfirmed(29000, true));
  TEST_ASSERT_TRUE(core::firmwareConfirmed(30000, true));
  TEST_ASSERT_FALSE(core::firmwareConfirmed(9 * kMinute, false));
  TEST_ASSERT_TRUE(core::firmwareConfirmed(10 * kMinute, false));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_open_shows_a_six_digit_code);
  RUN_TEST(test_login_with_the_code);
  RUN_TEST(test_five_wrong_codes_close_the_page);
  RUN_TEST(test_closes_30_minutes_after_the_last_action);
  RUN_TEST(test_open_again_after_a_restart);
  RUN_TEST(test_closing_time_on_the_display);
  RUN_TEST(test_token_from_the_cookie_header);
  RUN_TEST(test_no_access_before_the_login);
  RUN_TEST(test_wrong_codes_are_counted_from_the_last_login);
  RUN_TEST(test_a_damaged_snapshot_is_not_trusted);
  RUN_TEST(test_every_route_is_listed);
  RUN_TEST(test_routes_ask_for_the_login_first);
  RUN_TEST(test_save_a_valid_configuration_and_a_secret);
  RUN_TEST(test_problems_are_returned_and_nothing_is_saved);
  RUN_TEST(test_a_bad_secret_is_never_saved);
  RUN_TEST(test_bad_requests_and_write_errors);
  RUN_TEST(test_a_calendar_address_in_the_file_is_never_stored);
  RUN_TEST(test_secrets_are_saved_before_the_file);
  RUN_TEST(test_reset_and_stored_configuration);
  RUN_TEST(test_secrets_of_the_widgets_are_reported_as_set_or_unset);
  RUN_TEST(test_mvg_station_search);
  RUN_TEST(test_mvg_lines_with_example_destinations);
  RUN_TEST(test_mvg_setup_urls);
  RUN_TEST(test_weather_place_search);
  RUN_TEST(test_firmware_check);
  RUN_TEST(test_new_firmware_is_confirmed_when_it_runs);
  return UNITY_END();
}
