#pragma once

// The built-in list of DB stations (OpenStation of DB InfraGO AG, CC0;
// station_list.cpp, made by tools/gen_db_stations.py) and the station search
// of the settings page. The list holds the stations of DB InfraGO only;
// others (other railways, abroad) are set by their EVA number.

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace widgets::db {

extern const char kStationListDate[];  // "2026-12-18"
extern const char kStationList[];      // lines "EVA;category;name"

struct StationHit {
  std::string eva;
  std::string name;
};

// The stations of list that fit query, best first: the name itself, then
// names that begin with it, then names with words that begin with each word
// of it, then names containing each word; large stations first within each.
// Case, umlauts ("ü" = "ue" = "u"), "ß" and punctuation do not matter,
// "Hauptbahnhof" finds "Hbf". Seven digits find the station with this EVA
// number. Fewer than two letters find nothing.
std::vector<StationHit> searchStations(std::string_view query, size_t max_hits,
                                       const char* list = kStationList);

// The hits as the settings page gets them: [{"eva":"8000261","name":"München Hbf"}].
std::string stationsJson(const std::vector<StationHit>& hits);

}  // namespace widgets::db
