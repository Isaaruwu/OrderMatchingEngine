#include "JsonParser.h"

#include <spdlog/spdlog.h>


json JsonParser::jsonParse(const std::string& str) {
	json j;

	try {
		j = json::parse(str);
	}
	catch (json::parse_error& e) {
		spdlog::error("[JSONParser] parse error: [{}]", e.what());
	}

	return j;
}