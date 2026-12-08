#pragma once

#include <string>
#include <string_view>

namespace core {

// Percent-encoding for a URL query parameter: letters, digits and "-_.~"
// stay, everything else (UTF-8 byte by byte) becomes %XX.
std::string urlEncode(std::string_view text);

// Host of an address: "api.mvg.de" from "https://api.mvg.de:443/x?y";
// empty if there is none.
std::string urlHost(std::string_view url);

}  // namespace core
