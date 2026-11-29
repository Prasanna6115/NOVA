#pragma once

#include <map>
#include <string>
#include <string_view>

namespace nova {

// NOVA's IPC envelope is deliberately a flat JSON object with scalar values.
// Nested objects and arrays are rejected so the local protocol stays small.
using JsonObject = std::map<std::string, std::string>;
JsonObject parse_json_object(std::string_view input);
std::string json_quote(std::string_view input);

}  // namespace nova

