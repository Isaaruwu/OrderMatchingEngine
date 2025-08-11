
#include "OrderbookEvent.h"


OrderbookEvent::OrderbookEvent(const std::string& message) {
	json event = JsonParser::jsonParse(message)["data"];
	
	populateUpdateIds(event);
	populateUpdateBids(event);
	populateUpdateAsks(event);
}


void OrderbookEvent::populateUpdateIds(const json& event) {
	firstUpdate = event["U"];
	finalUpdate = event["u"];
}


void OrderbookEvent::populateUpdateBids(const json& event) {
	for (const auto& bid : event["b"]) {
		double price = std::stod(bid[0].get<std::string>());
		double quantity = std::stod(bid[1].get<std::string>());

		bidsUpdate[price] = quantity;
	}
}


void OrderbookEvent::populateUpdateAsks(const json& event) {
	for (const auto& ask : event["a"]) {
		double price = std::stod(ask[0].get<std::string>());
		double quantity = std::stod(ask[1].get<std::string>());

		asksUpdate[price] = quantity;
	}
}