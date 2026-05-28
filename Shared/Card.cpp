#include "pch.h"
#include "Card.h"
#include <ostream>
#include <istream>
#include <string_view>
#include "OmegaException.h"


std::ostream& operator<<(std::ostream& os, Card card) {
	switch (card) {
	case Card::None:
		os << "Non";
		break;
	case Card::Taxi:
		os << "Tax";
		break;
	case Card::Bus:
		os << "Bus";
		break;
	case Card::Underground:
		os << "Und";
		break;
	case Card::Black:
		os << "Bla";
		break;
	case Card::Double:
		os << "Dou";
		break;
	default:
		throw OmegaException{ "Attempted to write a card to a stream but value given was not member of the enum; value is: ", +std::to_underlying(card) };
	}
	return os;
}

std::istream& operator>>(std::istream& is, Card& card) {
	char buf[3]{};
	is.read(std::begin(buf), 3);
	const std::string_view bufView{ buf + 0, buf + 3 };
	if (bufView == "Tax") {
		card = Card::Taxi;
	} else if (bufView == "Bus") {
		card = Card::Bus;
	} else if (bufView == "Und") {
		card = Card::Underground;
	} else if (bufView == "Bla") {
		card = Card::Black;
	} else if (bufView == "Dou") {
		card = Card::Double;
	} else {
		card = Card::None;
	}
	return is;
}
