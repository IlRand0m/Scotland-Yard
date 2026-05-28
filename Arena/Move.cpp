#include "pch.h"
#include "Move.h"

#include <ostream>
#include <istream>


std::ostream& operator<<(std::ostream& os, const Move& move) {
	if (move.isFugMove) {
		os << 'f';
		if (move.isFugDoubleMove) {
			os << '1';
			switch (move.fCard1) {
			case 1:
				os << "Tax";
				break;
			case 2:
				os << "Bus";
				break;
			case 3:
				os << "Und";
				break;
			case 4:
				os << "Bla";
				break;
			default:
				break;
			}
			os << 1 + move.fTo1;
			switch (move.fCard2) {
			case 1:
				os << "Tax";
				break;
			case 2:
				os << "Bus";
				break;
			case 3:
				os << "Und";
				break;
			case 4:
				os << "Bla";
				break;
			default:
				break;
			}
			os << 1 + move.fTo2;
			return os;
		} else {
			os << '0';
			switch (move.fCard1) {
			case 1:
				os << "Tax";
				break;
			case 2:
				os << "Bus";
				break;
			case 3:
				os << "Und";
				break;
			case 4:
				os << "Bla";
				break;
			default:
				break;
			}
			os << 1 + move.fTo1;
			return os;
		}
	} else {
		os << 'd';
		switch (move.d1card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << 1 + move.d1to;
		switch (move.d2card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << 1 + move.d2to;
		switch (move.d3card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << 1 + move.d3to;
		switch (move.d4card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << 1 + move.d4to;
		switch (move.d5card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << 1 + move.d5to;
		return os;
	}
}

int parse_card(std::istream& is) {
	char buf[3]{};
	is.read(buf, 3);
	std::string_view bufView{ buf, buf + 3 };
	if (bufView == "Tax") {
		return 1;
	} else if (bufView == "Bus") {
		return 2;
	} else if (bufView == "Und") {
		return 3;
	} else if (bufView == "Bla") {
		return 4;
	} else if (bufView == "Dou") {
		return 5;
	}
	return 0;
}

std::istream& operator>>(std::istream& is, Move& move) {
	while (is.peek() == ' ') {
		is.ignore();
	}

	char leadingChar{};
	is >> leadingChar;
	if (leadingChar == 'f') {
		move.isFugMove = true;
		char doubleMoveFlag{};
		is >> doubleMoveFlag;
		if (doubleMoveFlag == '1') {
			move.isFugDoubleMove = true;
			int tmp{};
			move.fCard1 = static_cast<std::uint8_t>(parse_card(is));
			is >> tmp;
			move.fTo1 = static_cast<std::uint8_t>(tmp - 1);
			move.fCard2 = static_cast<std::uint8_t>(parse_card(is));
			is >> tmp;
			move.fTo2 = static_cast<std::uint8_t>(tmp - 1);
			return is;
		} else if (doubleMoveFlag == '0') {
			move.isFugDoubleMove = false;
			int tmp{};
			move.fCard1 = static_cast<std::uint8_t>(parse_card(is));
			is >> tmp;
			move.fTo1 = static_cast<std::uint8_t>(tmp - 1);
			move.fCard2 = 0;
			move.fTo2 = 0;
			return is;
		}
	} else if (leadingChar == 'd') {
		move.isFugMove = false;
		int tmp{};
		move.d1card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d1to = static_cast<std::uint8_t>(tmp - 1);
		move.d2card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d2to = static_cast<std::uint8_t>(tmp - 1);
		move.d3card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d3to = static_cast<std::uint8_t>(tmp - 1);
		move.d4card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d4to = static_cast<std::uint8_t>(tmp - 1);
		move.d5card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d5to = static_cast<std::uint8_t>(tmp - 1);
		return is;
	}

	return is;
}
