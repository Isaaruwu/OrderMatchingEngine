#pragma once
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class JsonParser {
public:
    static json jsonParse(const std::string& str);
};