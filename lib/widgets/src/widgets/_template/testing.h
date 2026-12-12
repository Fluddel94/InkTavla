#pragma once

// What the tests need to know about this widget (included by the tests only,
// not part of the firmware).

#include <string>

#include "widgets/_template/widget.h"

namespace widgets::_template::testing {

// For test_widget_settings: reads the section and puts the value kept for a
// field of widget.json into out (lists: their length); false for a field not
// listed here. With key "" only reads.
inline bool readSetting(JsonObjectConst section, const std::string& key, JsonVariant out,
                        core::ConfigIssues& issues) {
  const Config c = parseConfig(section, issues);
  if (key == "message") return out.set(c.message);
  if (key == "centered") return out.set(c.centered);
  return key.empty();
}

// A widget with "api": true also has here, for test_widget_contract:
//   class Replay : public Source  - answers with *body instead of the network
//                                   and then runs core::fetchCheckpoint(), like
//                                   the body reader at the last block
//   std::string largeResponse(int64_t now_s)  - a valid, very large answer
// One with a "secret" and no API, set up only with the secret:
//   std::unique_ptr<DataSource> setUpSource()  - set up with an invented secret

}  // namespace widgets::_template::testing
