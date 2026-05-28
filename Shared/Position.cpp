#include "pch.h"

#include "Position.h"

#include <cstdint>
#include <cstring>

#include <algorithm>
#include <array>
#include <charconv>
#include <exception>
#include <iosfwd>
#include <iostream>
#include <iterator>
#include <limits>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "Card.h"
#include "ConnectionsHelper.h"
#include "DetDefaultPos.h"
#include "Evaluation.h"
#include "Exceptions.h"
#include "Field.h"
#include "Move.h"
#include "MoveGen.h"
#include "Player.h"
#include "State.h"
#include "fixed_hash.h"
#include "util.h"

#ifdef POSITION_ALTERNATIVES
#include "AltPosBitset.h"
#include "AltPosHelper.h"
#include "AltPosIterator.h"
#endif


namespace {
	constexpr std::array<uint8_t, 5> fugOpenLocAfterPly{ {4, 14, 24, 34, 46} };

	std::string get_arg() {
		std::string arg{};
		if (!std::getline(std::cin, arg)) {
			Exceptions::noinput();
		}
		return arg;
	}

	std::set<std::uint8_t> build_possible_locations(const std::set<std::uint8_t>& exclude) {
		constexpr std::array<std::uint8_t, 18> StartLocations{ { 13, 26, 29, 34, 50, 53, 91, 94, 103, 112, 117, 132, 138, 141, 155, 174, 197, 198 } };
		std::set<std::uint8_t> res{};
		std::set_difference(StartLocations.begin(), StartLocations.end(), exclude.begin(), exclude.end(), std::inserter(res, res.end()));
		return res;
	}
}

#ifdef POSITION_ALTERNATIVES
void AltPosBitset::ask_alt_pos(const std::set<std::uint8_t>& alreadyUsed) {
	do {
		std::cout << "Choose an alternative position for Mister X ([1, 199], 0 for stop): ";
		const std::string arg{ get_arg() };
		std::uint8_t num{};

		{
			std::uintmax_t tmp{};
			const char* argEndPtr{ arg.c_str() + arg.size() };
			const auto fcRes{ std::from_chars(arg.c_str(), argEndPtr, tmp) };
			if (fcRes.ec != std::errc{} || fcRes.ptr != argEndPtr || tmp > std::numeric_limits<std::uint8_t>::max()) {
				std::cout << "Enter a value in the available set, or 0.\n";
				continue;
			}
			num = util::narrow_cast<std::uint8_t>(tmp);
		}

		if (alreadyUsed.contains(static_cast<std::uint8_t>(num - 1))) {
			std::cout << "Field is already in use; cannot be used as alternative position\n";
			continue;
		} else if (num > 0 && num < 200) {
#pragma warning(suppress: 5045)	//this would need spectre mitigation if that is enabled
			set(num);
			continue;
		} else if (num == 0) {
			break;
		}
		std::cout << "Enter a value in the available set, or 0.\n";
	} while (true);
}

void AltPosBitset::write_alt_pos(const std::set<std::uint8_t>& exclude) {
	const auto couldBeSet{ build_possible_locations(exclude) };
	for (std::uint8_t field : couldBeSet) {
		set(--field);
	}
}
#endif

using namespace std::string_view_literals;

namespace {
	static inline constexpr std::uint8_t LastPly = 47;

	enum class GetPosType {
		F,
		D1,
		D2,
		D3,
		D4,
		D5
	};

	template <GetPosType Type>
	struct TypeString;

	template <>
	struct TypeString<GetPosType::F> {
		static constexpr std::string_view value = "Mister X"sv;
	};

	template <>
	struct TypeString<GetPosType::D1> {
		static constexpr std::string_view value = "Detective 1"sv;
	};

	template <>
	struct TypeString<GetPosType::D2> {
		static constexpr std::string_view value = "Detective 2"sv;
	};

	template <>
	struct TypeString<GetPosType::D3> {
		static constexpr std::string_view value = "Detective 3"sv;
	};

	template <>
	struct TypeString<GetPosType::D4> {
		static constexpr std::string_view value = "Detective 4"sv;
	};

	template <>
	struct TypeString<GetPosType::D5> {
		static constexpr std::string_view value = "Detective 5"sv;
	};

	std::string build_string(const std::set<std::uint8_t>& positions) {
		const auto end{ std::prev(positions.end()) };
		std::stringstream ss{};
		for (auto iter{ positions.begin() }; iter != end; ++iter) {
			ss << +*iter << ", ";
		}
		ss << +*end;
		return ss.str();
	}

	bool do_extended() {
		do {
			std::cout << "Use extended setup? (y/n): ";
			const std::string arg{ get_arg() };
			if (arg == "y") {
				return true;
			} else if (arg == "n") {
				return false;
			}
			std::cout << "Use either 'y' or 'n'.\n";
		} while (true);
	}

	std::uint8_t get_amount_dets() {
		do {
			std::cout << "Enter amount of detectives (3/4/5): ";
			const std::string arg{ get_arg() };
			if (arg == "3") {
				return 3;
			} else if (arg == "4") {
				return 4;
			} else if (arg == "5") {
				return 5;
			}
			std::cout << "Use either '3', '4' or '5'.\n";
		} while (true);
	}

	template <GetPosType type>
	std::uint8_t get_pos(EvaluationAuxiliary& aux) {
		constexpr std::string_view str{ TypeString<type>::value };
		do {
			std::cout << "Choose Position of " << str << " ([1, 199]; 0 for random): ";
			const std::string arg{ get_arg() };
			std::uint8_t num{};

			{
				std::uintmax_t tmp{};
				const auto* argEndPtr{ arg.c_str() + arg.size() };
				const auto fcRes{ std::from_chars(arg.c_str(), argEndPtr, tmp) };
				if (fcRes.ec != std::errc{} || fcRes.ptr != argEndPtr || tmp > 199) {
					std::cout << "Enter a value in [1, 199], or 0.\n";
					continue;
				}
				num = util::narrow_cast<std::uint8_t>(tmp);
			}

			if (num > 0 && num < 200) {
#pragma warning(suppress: 5045)	//this would need spectre mitigation if that is enabled
				return num;
			} else if (num == 0) {
				const std::uint8_t rndnum{ util::narrow_cast<std::uint8_t>(aux.choose_from_size(199) + 1) };
				std::cout << "Chosen position: " << +rndnum << '\n';
				return rndnum;
			}
			std::cout << "Enter a value in [1, 199], or 0.\n";
		} while (true);
	}

	template <GetPosType type>
	std::uint8_t get_pos(const std::set<std::uint8_t>& possible, EvaluationAuxiliary& aux) {
		constexpr std::string_view str{ TypeString<type>::value };
		do {
			std::cout << "Choose Position of " << str << " (" << build_string(possible) << "; 0 for random): ";
			const std::string arg{ get_arg() };
			std::uint8_t num{};

			{
				std::uintmax_t tmp{};
				const auto* argEndPtr{ arg.c_str() + arg.size() };
				const auto fcRes{ std::from_chars(arg.c_str(), argEndPtr, tmp) };
				if (fcRes.ec != std::errc{} || fcRes.ptr != argEndPtr || tmp > std::numeric_limits<std::uint8_t>::max()) {
					std::cout << "Enter a value in the available set, or 0.\n";
					continue;
				}
				num = util::narrow_cast<std::uint8_t>(tmp);
			}

			if (num > 0 && num < 200 && possible.contains(num)) {
				return num;
			} else if (num == 0) {
				auto iter{ possible.begin() };
				std::advance(iter, aux.choose_from_size(possible.size()));
				const std::uint8_t result{ *iter };
				std::cout << "Chosen position: " << +result << '\n';
				return result;
			}
			std::cout << "Enter a value in the available set, or 0.\n";
		} while (true);
	}

	std::uint8_t get_fpos(EvaluationAuxiliary& aux) {
		const std::set<std::uint8_t> possibleLocations{ build_possible_locations({}) };
		return get_pos<GetPosType::F>(possibleLocations, aux);
	}

	std::uint8_t get_d1pos(std::uint8_t fpos, EvaluationAuxiliary& aux) {
		const std::set<std::uint8_t> possibleLocations{ build_possible_locations({fpos}) };
		return get_pos<GetPosType::D1>(possibleLocations, aux);
	}

	std::uint8_t get_d2pos(std::uint8_t fpos, std::uint8_t d1pos, EvaluationAuxiliary& aux) {
		const std::set<std::uint8_t> possibleLocations{ build_possible_locations({fpos,d1pos}) };
		return get_pos<GetPosType::D2>(possibleLocations, aux);
	}

	std::uint8_t get_d3pos(std::uint8_t fpos, std::uint8_t d1pos, std::uint8_t d2pos, EvaluationAuxiliary& aux) {
		const std::set<std::uint8_t> possibleLocations{ build_possible_locations({fpos,d1pos,d2pos}) };
		return get_pos<GetPosType::D3>(possibleLocations, aux);
	}

	std::uint8_t get_d4pos(std::uint8_t fpos, std::uint8_t d1pos, std::uint8_t d2pos, std::uint8_t d3pos, EvaluationAuxiliary& aux) {
		const std::set<std::uint8_t> possibleLocations{ build_possible_locations({fpos,d1pos,d2pos,d3pos}) };
		return get_pos<GetPosType::D4>(possibleLocations, aux);
	}

	std::uint8_t get_d5pos(std::uint8_t fpos, std::uint8_t d1pos, std::uint8_t d2pos, std::uint8_t d3pos, std::uint8_t d4pos, EvaluationAuxiliary& aux) {
		const std::set<std::uint8_t> possibleLocations{ build_possible_locations({fpos,d1pos,d2pos,d3pos,d4pos}) };
		return get_pos<GetPosType::D5>(possibleLocations, aux);
	}

	enum class GetCardType {
		Tax,
		Bus,
		Und,
		Bla,
		Dou
	};

	template <GetCardType Type>
	struct CardString;

	template <>
	struct CardString<GetCardType::Tax> {
		static constexpr std::string_view value = "Taxi"sv;
	};

	template <>
	struct CardString<GetCardType::Bus> {
		static constexpr std::string_view value = "Bus"sv;
	};

	template <>
	struct CardString<GetCardType::Und> {
		static constexpr std::string_view value = "Und"sv;
	};

	template <>
	struct CardString<GetCardType::Bla> {
		static constexpr std::string_view value = "Bla"sv;
	};

	template <>
	struct CardString<GetCardType::Dou> {
		static constexpr std::string_view value = "Dou"sv;
	};

	template <GetPosType name, GetCardType card>
	std::uint8_t get_cards() {
		constexpr std::string_view name_str{ TypeString<name>::value };
		constexpr std::string_view card_str{ CardString<card>::value };
		do {
			std::cout << "Choose " << card_str << " card amount of " << name_str << " ([0, 31]): ";
			const std::string arg{ get_arg() };
			std::uint8_t num{};

			{
				std::uintmax_t tmp{};
				const auto* argEndPtr{ arg.c_str() + arg.size() };
				const auto fcRes{ std::from_chars(arg.c_str(), argEndPtr, tmp) };
				if (fcRes.ec != std::errc{} || fcRes.ptr != argEndPtr || tmp > 31) {
					std::cout << "Enter a value in [0, 31].\n";
					continue;
				}
				num = util::narrow_cast<std::uint8_t>(tmp);
			}

			if (num < 32) {
				return num;
			}
			std::cout << "Enter a value in [0, 31].\n";
		} while (true);
	}

	std::uint8_t get_ply() {
		do {
			std::cout << "Choose current ply ([0, 47]): ";
			const std::string arg{ get_arg() };
			std::uint8_t num{};

			{
				std::uintmax_t tmp{};
				const auto* argEndPtr{ arg.c_str() + arg.size() };
				const auto fcRes{ std::from_chars(arg.c_str(), argEndPtr, tmp) };
				if (fcRes.ec != std::errc{} || fcRes.ptr != argEndPtr || tmp > 47) {
					std::cout << "Enter a value in [0, 47].\n";
					continue;
				}
				num = util::narrow_cast<std::uint8_t>(tmp);
			}

			if (num <= LastPly) {
				return num;
			}
			std::cout << "Enter a value in [0, 47].\n";
		} while (true);
	}

	struct DetInfo {
	public:
		std::uint8_t pos;
		std::uint8_t tax;
		std::uint8_t bus;
		std::uint8_t und;
	};

	constexpr bool operator<(const DetInfo& l, const DetInfo& r) noexcept {
		return l.pos < r.pos;
	}
}

Position::Position() noexcept = default;
Position::Position(const Position&) noexcept = default;
Position::Position(Position&&) noexcept = default;
Position& Position::operator=(const Position&) noexcept = default;
Position& Position::operator=(Position&&) noexcept = default;
Position::~Position() noexcept = default;

Position::Position(AskUserTag, EvaluationAuxiliary& aux) {
#ifdef POSITION_ALTERNATIVES
	m_altPosBitset.clear();
#endif

	const bool doExtended{ do_extended() };

	const std::uint8_t amountDets{ get_amount_dets() };
	m_amntDets = amountDets;

	if (doExtended) {
		m_fPos = util::narrow<std::uint8_t>(get_pos<GetPosType::F>(aux) - 1);
		m_d1Pos = util::narrow<std::uint8_t>(get_pos<GetPosType::D1>(aux) - 1);
		m_d2Pos = util::narrow<std::uint8_t>(get_pos<GetPosType::D2>(aux) - 1);
		m_d3Pos = util::narrow<std::uint8_t>(get_pos<GetPosType::D3>(aux) - 1);
		if (amountDets > 3) {
			m_d4Pos = util::narrow<std::uint8_t>(get_pos<GetPosType::D4>(aux) - 1);
		} else {
			m_d4Pos = d4PosDefault;
		}
		if (amountDets > 4) {
			m_d5Pos = util::narrow<std::uint8_t>(get_pos<GetPosType::D5>(aux) - 1);
		} else {
			m_d5Pos = d5PosDefault;
		}

		m_fTax = get_cards<GetPosType::F, GetCardType::Tax>();
		m_fBus = get_cards<GetPosType::F, GetCardType::Bus>();
		m_fUnd = get_cards<GetPosType::F, GetCardType::Und>();
		m_fBla = get_cards<GetPosType::F, GetCardType::Bla>();
		m_fDou = get_cards<GetPosType::F, GetCardType::Dou>();
		m_d1Tax = get_cards<GetPosType::D1, GetCardType::Tax>();
		m_d1Bus = get_cards<GetPosType::D1, GetCardType::Bus>();
		m_d1Und = get_cards<GetPosType::D1, GetCardType::Und>();
		m_d2Tax = get_cards<GetPosType::D2, GetCardType::Tax>();
		m_d2Bus = get_cards<GetPosType::D2, GetCardType::Bus>();
		m_d2Und = get_cards<GetPosType::D2, GetCardType::Und>();
		m_d3Tax = get_cards<GetPosType::D3, GetCardType::Tax>();
		m_d3Bus = get_cards<GetPosType::D3, GetCardType::Bus>();
		m_d3Und = get_cards<GetPosType::D3, GetCardType::Und>();
		if (amountDets > 3) {
			m_d4Tax = get_cards<GetPosType::D4, GetCardType::Tax>();
			m_d4Bus = get_cards<GetPosType::D4, GetCardType::Bus>();
			m_d4Und = get_cards<GetPosType::D4, GetCardType::Und>();
		} else {
			m_d4Tax = 0;
			m_d4Bus = 0;
			m_d4Und = 0;
		}
		if (amountDets > 4) {
			m_d5Tax = get_cards<GetPosType::D5, GetCardType::Tax>();
			m_d5Bus = get_cards<GetPosType::D5, GetCardType::Bus>();
			m_d5Und = get_cards<GetPosType::D5, GetCardType::Und>();
		} else {
			m_d5Tax = 0;
			m_d5Bus = 0;
			m_d5Und = 0;
		}

		m_ply = ::get_ply();

#ifdef POSITION_ALTERNATIVES
		m_altPosBitset.clear();
		m_altPosBitset.ask_alt_pos({ m_fPos, m_d1Pos, m_d2Pos, m_d3Pos, m_d4Pos, m_d5Pos });
#endif
	} else {
		const std::uint8_t fPos{ get_fpos(aux) };
		m_fPos = util::narrow<std::uint8_t>(fPos - 1);
		const std::uint8_t d1Pos{ get_d1pos(fPos, aux) };
		m_d1Pos = util::narrow<std::uint8_t>(d1Pos - 1);
		const std::uint8_t d2Pos{ get_d2pos(fPos, d1Pos, aux) };
		m_d2Pos = util::narrow<std::uint8_t>(d2Pos - 1);
		const std::uint8_t d3Pos{ get_d3pos(fPos, d1Pos, d2Pos, aux) };
		m_d3Pos = util::narrow<std::uint8_t>(d3Pos - 1);

		if (amountDets > 3) {
			const std::uint8_t d4Pos{ get_d4pos(fPos, d1Pos, d2Pos, d3Pos, aux) };
			m_d4Pos = util::narrow<std::uint8_t>(d4Pos - 1);
		} else {
			m_d4Pos = d4PosDefault;
		}

		if (amountDets > 4) {
			const std::uint8_t d5Pos{ get_d5pos(fPos, d1Pos, d2Pos, d3Pos, util::narrow<std::uint8_t>(m_d4Pos + 1), aux) };
			m_d5Pos = util::narrow<std::uint8_t>(d5Pos - 1);
		} else {
			m_d5Pos = d5PosDefault;
		}

		m_fTax = 4;
		m_fBus = 3;
		m_fUnd = 3;
		m_fBla = amountDets;
		m_fDou = 2;

		m_d1Tax = 10;
		m_d1Bus = 8;
		m_d1Und = 4;

		m_d2Tax = 10;
		m_d2Bus = 8;
		m_d2Und = 4;

		m_d3Tax = 10;
		m_d3Bus = 8;
		m_d3Und = 4;

		if (amountDets > 3) {
			m_d4Tax = 10;
			m_d4Bus = 8;
			m_d4Und = 4;
		} else {
			m_d4Tax = 0;
			m_d4Bus = 0;
			m_d4Und = 0;
		}

		if (amountDets > 4) {
			m_d5Tax = 10;
			m_d5Bus = 8;
			m_d5Und = 4;
		} else {
			m_d5Tax = 0;
			m_d5Bus = 0;
			m_d5Und = 0;
		}

		m_ply = 0;

#ifdef POSITION_ALTERNATIVES
		m_altPosBitset.clear();
		m_altPosBitset.write_alt_pos({ util::narrow<std::uint8_t>(m_fPos + 1), util::narrow<std::uint8_t>(m_d1Pos + 1),
			util::narrow<std::uint8_t>(m_d2Pos + 1), util::narrow<std::uint8_t>(m_d3Pos + 1), util::narrow<std::uint8_t>(m_d4Pos + 1),
			util::narrow<std::uint8_t>(m_d5Pos + 1) });
#endif
	}

	canonize();
	m_state = calc_current_state();
}

Position::Position(InitPosOnlyTag, std::uint8_t fPos, std::uint8_t d1Pos, std::uint8_t d2Pos, std::uint8_t d3Pos) {
	m_amntDets = 3;

	m_fPos = fPos - 1;
	m_d1Pos = d1Pos - 1;
	m_d2Pos = d2Pos - 1;
	m_d3Pos = d3Pos - 1;
	m_d4Pos = d4PosDefault;
	m_d5Pos = d5PosDefault;

	m_fTax = 4;
	m_fBus = 3;
	m_fUnd = 3;
	m_fBla = 3;
	m_fDou = 2;

	m_d1Tax = 10;
	m_d1Bus = 8;
	m_d1Und = 4;

	m_d2Tax = 10;
	m_d2Bus = 8;
	m_d2Und = 4;

	m_d3Tax = 10;
	m_d3Bus = 8;
	m_d3Und = 4;

	m_d4Tax = 0;
	m_d4Bus = 0;
	m_d4Und = 0;

	m_d5Tax = 0;
	m_d5Bus = 0;
	m_d5Und = 0;

	m_ply = 0;

#ifdef POSITION_ALTERNATIVES
	m_altPosBitset.clear();
	m_altPosBitset.write_alt_pos({ fPos, d1Pos, d2Pos, d3Pos });
#endif

	canonize();
	m_state = calc_current_state();
}

Position::Position(InitPosOnlyTag, std::uint8_t fPos, std::uint8_t d1Pos, std::uint8_t d2Pos, std::uint8_t d3Pos, std::uint8_t d4Pos) {
	m_amntDets = 4;

	m_fPos = fPos - 1;
	m_d1Pos = d1Pos - 1;
	m_d2Pos = d2Pos - 1;
	m_d3Pos = d3Pos - 1;
	m_d4Pos = d4Pos - 1;
	m_d5Pos = d5PosDefault;

	m_fTax = 4;
	m_fBus = 3;
	m_fUnd = 3;
	m_fBla = 4;
	m_fDou = 2;

	m_d1Tax = 10;
	m_d1Bus = 8;
	m_d1Und = 4;

	m_d2Tax = 10;
	m_d2Bus = 8;
	m_d2Und = 4;

	m_d3Tax = 10;
	m_d3Bus = 8;
	m_d3Und = 4;

	m_d4Tax = 10;
	m_d4Bus = 8;
	m_d4Und = 4;

	m_d5Tax = 0;
	m_d5Bus = 0;
	m_d5Und = 0;

	m_ply = 0;

#ifdef POSITION_ALTERNATIVES
	m_altPosBitset.clear();
	m_altPosBitset.write_alt_pos({ fPos, d1Pos, d2Pos, d3Pos, d4Pos });
#endif

	canonize();
	m_state = calc_current_state();
}

Position::Position(InitPosOnlyTag, std::uint8_t fPos, std::uint8_t d1Pos, std::uint8_t d2Pos, std::uint8_t d3Pos, std::uint8_t d4Pos, std::uint8_t d5Pos) {
	m_amntDets = 5;

	m_fPos = fPos - 1;
	m_d1Pos = d1Pos - 1;
	m_d2Pos = d2Pos - 1;
	m_d3Pos = d3Pos - 1;
	m_d4Pos = d4Pos - 1;
	m_d5Pos = d5Pos - 1;

	m_fTax = 4;
	m_fBus = 3;
	m_fUnd = 3;
	m_fBla = 4;
	m_fDou = 2;

	m_d1Tax = 10;
	m_d1Bus = 8;
	m_d1Und = 4;

	m_d2Tax = 10;
	m_d2Bus = 8;
	m_d2Und = 4;

	m_d3Tax = 10;
	m_d3Bus = 8;
	m_d3Und = 4;

	m_d4Tax = 10;
	m_d4Bus = 8;
	m_d4Und = 4;

	m_d5Tax = 10;
	m_d5Bus = 8;
	m_d5Und = 4;

	m_ply = 0;

#ifdef POSITION_ALTERNATIVES
	m_altPosBitset.clear();
	m_altPosBitset.write_alt_pos({ fPos, d1Pos, d2Pos, d3Pos, d4Pos, d5Pos });
#endif

	canonize();
	m_state = calc_current_state();
}

Position::Position(std::istream& is) {
	unsigned num{ 0 };

	is >> std::skipws >> num;
	if (!is || num < 3 || num > 5) {
		Exceptions::wronginput();
	}
	m_amntDets = util::narrow<std::uint8_t>(num);

	char slash{ '\0' };

	is >> slash;
	if (!is || slash != '/') {
		Exceptions::wronginput();
	}

	is >> num;
	if (!is || num > 47) {
		Exceptions::wronginput();
	}
	m_ply = util::narrow<std::uint8_t>(num);

	is >> slash;
	if (!is || slash != '/') {
		Exceptions::wronginput();
	}


	is >> num;
	if (!is || num < 1 || num > 199) {
		Exceptions::wronginput();
	}
	m_fPos = util::narrow<std::uint8_t>(num - 1);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_fTax = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_fBus = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_fUnd = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_fBla = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_fDou = util::narrow<std::uint8_t>(num);

	is >> slash;
	if (!is || slash != '/') {
		Exceptions::wronginput();
	}


	is >> num;
	if (!is || num < 1 || num > 199 || num == util::narrow<unsigned>(m_fPos + 1)) {
		Exceptions::wronginput();
	}
	m_d1Pos = util::narrow<std::uint8_t>(num - 1);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d1Tax = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d1Bus = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d1Und = util::narrow<std::uint8_t>(num);

	is >> slash;
	if (!is || slash != '/') {
		Exceptions::wronginput();
	}


	is >> num;
	if (!is || num < 1 || num > 199 || num == util::narrow<unsigned>(m_fPos + 1)
		|| num == util::narrow<unsigned>(m_d1Pos + 1)) {
		Exceptions::wronginput();
	}
	m_d2Pos = util::narrow<std::uint8_t>(num - 1);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d2Tax = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d2Bus = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d2Und = util::narrow<std::uint8_t>(num);

	is >> slash;
	if (!is || slash != '/') {
		Exceptions::wronginput();
	}


	is >> num;
	if (!is || num < 1 || num > 199 || num == util::narrow<unsigned>(m_fPos + 1)
		|| num == util::narrow<unsigned>(m_d1Pos + 1) || num == util::narrow<unsigned>(m_d2Pos + 1)) {
		Exceptions::wronginput();
	}
	m_d3Pos = util::narrow<std::uint8_t>(num - 1);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d3Tax = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d3Bus = util::narrow<std::uint8_t>(num);

	is >> num;
	if (!is || num > 31) {
		Exceptions::wronginput();
	}
	m_d3Und = util::narrow<std::uint8_t>(num);

	is >> slash;
	if (!is || slash != '/') {
		Exceptions::wronginput();
	}


	if (m_amntDets > 3) {
		is >> num;
		if (!is || num < 1 || num > 199 || num == util::narrow<unsigned>(m_fPos + 1)
			|| num == util::narrow<unsigned>(m_d1Pos + 1) || num == util::narrow<unsigned>(m_d2Pos + 1)
			|| num == util::narrow<unsigned>(m_d3Pos + 1)) {
			Exceptions::wronginput();
		}
		m_d4Pos = util::narrow<std::uint8_t>(num - 1);

		is >> num;
		if (!is || num > 31) {
			Exceptions::wronginput();
		}
		m_d4Tax = util::narrow<std::uint8_t>(num);

		is >> num;
		if (!is || num > 31) {
			Exceptions::wronginput();
		}
		m_d4Bus = util::narrow<std::uint8_t>(num);

		is >> num;
		if (!is || num > 31) {
			Exceptions::wronginput();
		}
		m_d4Und = util::narrow<std::uint8_t>(num);

		is >> slash;
		if (!is || slash != '/') {
			Exceptions::wronginput();
		}
	} else {
		m_d4Pos = d4PosDefault;
		m_d4Tax = 0;
		m_d4Bus = 0;
		m_d4Und = 0;
	}


	if (m_amntDets > 4) {
		is >> num;
		if (!is || num < 1 || num > 199 || num == util::narrow<unsigned>(m_fPos + 1)
			|| num == util::narrow<unsigned>(m_d1Pos + 1) || num == util::narrow<unsigned>(m_d2Pos + 1)
			|| num == util::narrow<unsigned>(m_d3Pos + 1) || num == util::narrow<unsigned>(m_d4Pos + 1)) {
			Exceptions::wronginput();
		}
		m_d5Pos = util::narrow<std::uint8_t>(num - 1);

		is >> num;
		if (!is || num > 31) {
			Exceptions::wronginput();
		}
		m_d5Tax = util::narrow<std::uint8_t>(num);

		is >> num;
		if (!is || num > 31) {
			Exceptions::wronginput();
		}
		m_d5Bus = util::narrow<std::uint8_t>(num);

		is >> num;
		if (!is || num > 31) {
			Exceptions::wronginput();
		}
		m_d5Und = util::narrow<std::uint8_t>(num);

		is >> slash;
		if (!is || slash != '/') {
			Exceptions::wronginput();
		}
	} else {
		m_d5Pos = d5PosDefault;
		m_d5Tax = 0;
		m_d5Bus = 0;
		m_d5Und = 0;
	}

	// TODO: why is this loop here?
	while (is.peek() == ' ') {
		is.ignore();
	}
#ifdef POSITION_ALTERNATIVES
	m_altPosBitset.clear();
#endif
	while (is.peek() != '/') {
		is >> num;
		if (!is || num < 1 || num > 199) {
			Exceptions::wronginput();
		}
		const std::uint8_t idx{ util::narrow<std::uint8_t>(num - 1) };
		if (idx < 199 && idx != m_fPos && idx != m_d1Pos && idx != m_d2Pos && idx != m_d3Pos && idx != m_d4Pos && idx != m_d5Pos) {
#ifdef POSITION_ALTERNATIVES
			//keep the loop here even if we are in omniscient mode, just to keep accepting legal pos strings
#pragma warning(suppress: 5045)	//this would need spectre mitigation if that is enabled
			m_altPosBitset.set(idx);
#endif
		}
		while (is.peek() == ' ') {
			is.ignore();
		}
	}


	is >> slash;
	if (!is || slash != '/') {
		Exceptions::wronginput();
	}

	canonize();
	m_state = calc_current_state();
}

bool Position::is_tf() const noexcept {
	return (m_ply & 1) == 0;
}

template<>
std::uint8_t Position::pos<Player::F>() const noexcept {
	return m_fPos;
}

template<>
std::uint8_t Position::pos<Player::D1>() const noexcept {
	return m_d1Pos;
}

template<>
std::uint8_t Position::pos<Player::D2>() const noexcept {
	return m_d2Pos;
}

template<>
std::uint8_t Position::pos<Player::D3>() const noexcept {
	return m_d3Pos;
}

template<>
std::uint8_t Position::pos<Player::D4>() const noexcept {
	return m_d4Pos;
}

template<>
std::uint8_t Position::pos<Player::D5>() const noexcept {
	return m_d5Pos;
}

template<>
bool Position::has<Player::F, Card::Taxi>() const noexcept {
	return m_fTax != 0;
}

template<>
bool Position::has<Player::F, Card::Bus>() const noexcept {
	return m_fBus != 0;
}

template<>
bool Position::has<Player::F, Card::Underground>() const noexcept {
	return m_fUnd != 0;
}

template<>
bool Position::has<Player::F, Card::Black>() const noexcept {
	return m_fBla != 0;
}

template<>
bool Position::has<Player::F, Card::Double>() const noexcept {
	return m_fDou != 0;
}

template<>
bool Position::has<Player::F>(Card card) const noexcept {
	switch (card) {
	case Card::Taxi:
		return has<Player::F, Card::Taxi>();
	case Card::Bus:
		return has<Player::F, Card::Bus>();
	case Card::Underground:
		return has<Player::F, Card::Underground>();
	case Card::Black:
		return has<Player::F, Card::Black>();
	case Card::Double:
		return has<Player::F, Card::Double>();
	default:
		return false;
	}
}

template<>
bool Position::has<Player::D1, Card::Taxi>() const noexcept {
	return m_d1Tax != 0;
}

template<>
bool Position::has<Player::D1, Card::Bus>() const noexcept {
	return m_d1Bus != 0;
}

template<>
bool Position::has<Player::D1, Card::Underground>() const noexcept {
	return m_d1Und != 0;
}

template<>
bool Position::has<Player::D1>(Card card) const noexcept {
	switch (card) {
	case Card::Taxi:
		return has<Player::D1, Card::Taxi>();
	case Card::Bus:
		return has<Player::D1, Card::Bus>();
	case Card::Underground:
		return has<Player::D1, Card::Underground>();
	default:
		return false;
	}
}

template<>
bool Position::has<Player::D2, Card::Taxi>() const noexcept {
	return m_d2Tax != 0;
}

template<>
bool Position::has<Player::D2, Card::Bus>() const noexcept {
	return m_d2Bus != 0;
}

template<>
bool Position::has<Player::D2, Card::Underground>() const noexcept {
	return m_d2Und != 0;
}

template<>
bool Position::has<Player::D2>(Card card) const noexcept {
	switch (card) {
	case Card::Taxi:
		return has<Player::D2, Card::Taxi>();
	case Card::Bus:
		return has<Player::D2, Card::Bus>();
	case Card::Underground:
		return has<Player::D2, Card::Underground>();
	default:
		return false;
	}
}

template<>
bool Position::has<Player::D3, Card::Taxi>() const noexcept {
	return m_d3Tax != 0;
}

template<>
bool Position::has<Player::D3, Card::Bus>() const noexcept {
	return m_d3Bus != 0;
}

template<>
bool Position::has<Player::D3, Card::Underground>() const noexcept {
	return m_d3Und != 0;
}

template<>
bool Position::has<Player::D3>(Card card) const noexcept {
	switch (card) {
	case Card::Taxi:
		return has<Player::D3, Card::Taxi>();
	case Card::Bus:
		return has<Player::D3, Card::Bus>();
	case Card::Underground:
		return has<Player::D3, Card::Underground>();
	default:
		return false;
	}
}

template<>
bool Position::has<Player::D4, Card::Taxi>() const noexcept {
	return m_d4Tax != 0;
}

template<>
bool Position::has<Player::D4, Card::Bus>() const noexcept {
	return m_d4Bus != 0;
}

template<>
bool Position::has<Player::D4, Card::Underground>() const noexcept {
	return m_d4Und != 0;
}

template<>
bool Position::has<Player::D4>(Card card) const noexcept {
	switch (card) {
	case Card::Taxi:
		return has<Player::D4, Card::Taxi>();
	case Card::Bus:
		return has<Player::D4, Card::Bus>();
	case Card::Underground:
		return has<Player::D4, Card::Underground>();
	default:
		return false;
	}
}

template<>
bool Position::has<Player::D5, Card::Taxi>() const noexcept {
	return m_d5Tax != 0;
}

template<>
bool Position::has<Player::D5, Card::Bus>() const noexcept {
	return m_d5Bus != 0;
}

template<>
bool Position::has<Player::D5, Card::Underground>() const noexcept {
	return m_d5Und != 0;
}

template<>
bool Position::has<Player::D5>(Card card) const noexcept {
	switch (card) {
	case Card::Taxi:
		return has<Player::D5, Card::Taxi>();
	case Card::Bus:
		return has<Player::D5, Card::Bus>();
	case Card::Underground:
		return has<Player::D5, Card::Underground>();
	default:
		return false;
	}
}


template<>
std::uint8_t Position::card<Player::F, Card::Taxi>() const noexcept {
	return m_fTax;
}

template<>
std::uint8_t Position::card<Player::F, Card::Bus>() const noexcept {
	return m_fBus;
}

template<>
std::uint8_t Position::card<Player::F, Card::Underground>() const noexcept {
	return m_fUnd;
}

template<>
std::uint8_t Position::card<Player::F, Card::Black>() const noexcept {
	return m_fBla;
}

template<>
std::uint8_t Position::card<Player::F, Card::Double>() const noexcept {
	return m_fDou;
}


template<>
std::uint8_t Position::card<Player::D1, Card::Taxi>() const noexcept {
	return m_d1Tax;
}

template<>
std::uint8_t Position::card<Player::D1, Card::Bus>() const noexcept {
	return m_d1Bus;
}

template<>
std::uint8_t Position::card<Player::D1, Card::Underground>() const noexcept {
	return m_d1Und;
}

template<>
std::uint8_t Position::card<Player::D2, Card::Taxi>() const noexcept {
	return m_d2Tax;
}

template<>
std::uint8_t Position::card<Player::D2, Card::Bus>() const noexcept {
	return m_d2Bus;
}

template<>
std::uint8_t Position::card<Player::D2, Card::Underground>() const noexcept {
	return m_d2Und;
}

template<>
std::uint8_t Position::card<Player::D3, Card::Taxi>() const noexcept {
	return m_d3Tax;
}

template<>
std::uint8_t Position::card<Player::D3, Card::Bus>() const noexcept {
	return m_d3Bus;
}

template<>
std::uint8_t Position::card<Player::D3, Card::Underground>() const noexcept {
	return m_d3Und;
}

template<>
std::uint8_t Position::card<Player::D4, Card::Taxi>() const noexcept {
	return m_d4Tax;
}

template<>
std::uint8_t Position::card<Player::D4, Card::Bus>() const noexcept {
	return m_d4Bus;
}

template<>
std::uint8_t Position::card<Player::D4, Card::Underground>() const noexcept {
	return m_d4Und;
}

template<>
std::uint8_t Position::card<Player::D5, Card::Taxi>() const noexcept {
	return m_d5Tax;
}

template<>
std::uint8_t Position::card<Player::D5, Card::Bus>() const noexcept {
	return m_d5Bus;
}

template<>
std::uint8_t Position::card<Player::D5, Card::Underground>() const noexcept {
	return m_d5Und;
}


std::array<std::uint8_t, 4> Position::get_f_card_arr() const noexcept {
	return { {m_fTax, m_fBus, m_fUnd, m_fBla} };
}

std::array<std::uint8_t, 3> Position::get_d3_pos() const noexcept {
	return { {m_d1Pos, m_d2Pos, m_d3Pos} };
}

std::array<std::uint8_t, 4> Position::get_d4_pos() const noexcept {
	return { {m_d1Pos, m_d2Pos, m_d3Pos, m_d4Pos} };
}

std::array<std::uint8_t, 5> Position::get_d5_pos() const noexcept {
	return { {m_d1Pos, m_d2Pos, m_d3Pos, m_d4Pos, m_d5Pos} };
}

std::array<std::uint8_t, 5> Position::get_d_pos() const noexcept {
	return { {m_d1Pos, m_d2Pos, m_d3Pos, m_d4Pos, m_d5Pos} };
}

template <> std::array<std::uint8_t, 3> Position::get_d_pos<3>() const noexcept {
	return get_d3_pos();
}

template <> std::array<std::uint8_t, 4> Position::get_d_pos<4>() const noexcept {
	return get_d4_pos();
}

template <> std::array<std::uint8_t, 5> Position::get_d_pos<5>() const noexcept {
	return get_d5_pos();
}


std::array<std::array<bool, 3>, 3> Position::get_d3_has_card_mat() const noexcept {
	return { { { m_d1Tax != 0, m_d1Bus != 0, m_d1Und != 0 }, { m_d2Tax != 0, m_d2Bus != 0, m_d2Und != 0 }, { m_d3Tax != 0, m_d3Bus != 0, m_d3Und != 0 } } };
}

std::array<std::array<bool, 3>, 4> Position::get_d4_has_card_mat() const noexcept {
	return { { { m_d1Tax != 0, m_d1Bus != 0, m_d1Und != 0 }, { m_d2Tax != 0, m_d2Bus != 0, m_d2Und != 0 }, { m_d3Tax != 0, m_d3Bus != 0, m_d3Und != 0 }, { m_d4Tax != 0, m_d4Bus != 0, m_d4Und != 0 } } };
}

std::array<std::array<bool, 3>, 5> Position::get_d5_has_card_mat() const noexcept {
	return { { { m_d1Tax != 0, m_d1Bus != 0, m_d1Und != 0 }, { m_d2Tax != 0, m_d2Bus != 0, m_d2Und != 0 }, { m_d3Tax != 0, m_d3Bus != 0, m_d3Und != 0 }, { m_d4Tax != 0, m_d4Bus != 0, m_d4Und != 0 }, { m_d5Tax != 0, m_d5Bus != 0, m_d5Und != 0 } } };
}

std::array<std::array<bool, 3>, 5> Position::get_d_has_card_mat() const noexcept {
	return get_d5_has_card_mat();
}

std::array<std::array<ConnectionsHelper, 3>, 3> Position::get_d3_conn_mat() const noexcept {
	return { {
		{ Field{m_d1Pos}.connections<Card::Taxi>(), Field{m_d1Pos}.connections<Card::Bus>(), Field{m_d1Pos}.connections<Card::Underground>() },
		{ Field{m_d2Pos}.connections<Card::Taxi>(), Field{m_d2Pos}.connections<Card::Bus>(), Field{m_d2Pos}.connections<Card::Underground>() },
		{ Field{m_d3Pos}.connections<Card::Taxi>(), Field{m_d3Pos}.connections<Card::Bus>(), Field{m_d3Pos}.connections<Card::Underground>() }
		} };
}

std::array<std::array<ConnectionsHelper, 3>, 4> Position::get_d4_conn_mat() const noexcept {
	return { {
		{ Field{m_d1Pos}.connections<Card::Taxi>(), Field{m_d1Pos}.connections<Card::Bus>(), Field{m_d1Pos}.connections<Card::Underground>() },
		{ Field{m_d2Pos}.connections<Card::Taxi>(), Field{m_d2Pos}.connections<Card::Bus>(), Field{m_d2Pos}.connections<Card::Underground>() },
		{ Field{m_d3Pos}.connections<Card::Taxi>(), Field{m_d3Pos}.connections<Card::Bus>(), Field{m_d3Pos}.connections<Card::Underground>() },
		{ Field{m_d4Pos}.connections<Card::Taxi>(), Field{m_d4Pos}.connections<Card::Bus>(), Field{m_d4Pos}.connections<Card::Underground>() }
		} };
}

std::array<std::array<ConnectionsHelper, 3>, 5> Position::get_d5_conn_mat() const noexcept {
	return { {
		{ Field{m_d1Pos}.connections<Card::Taxi>(), Field{m_d1Pos}.connections<Card::Bus>(), Field{m_d1Pos}.connections<Card::Underground>() },
		{ Field{m_d2Pos}.connections<Card::Taxi>(), Field{m_d2Pos}.connections<Card::Bus>(), Field{m_d2Pos}.connections<Card::Underground>() },
		{ Field{m_d3Pos}.connections<Card::Taxi>(), Field{m_d3Pos}.connections<Card::Bus>(), Field{m_d3Pos}.connections<Card::Underground>() },
		{ Field{m_d4Pos}.connections<Card::Taxi>(), Field{m_d4Pos}.connections<Card::Bus>(), Field{m_d4Pos}.connections<Card::Underground>() },
		{ Field{m_d5Pos}.connections<Card::Taxi>(), Field{m_d5Pos}.connections<Card::Bus>(), Field{m_d5Pos}.connections<Card::Underground>() }
		} };
}

std::array<std::array<ConnectionsHelper, 3>, 5> Position::get_d_conn_mat() const noexcept {
	return get_d5_conn_mat();
}

std::uint8_t Position::get_ply() const noexcept {
	return m_ply;
}

std::uint8_t Position::det_amount() const noexcept {
	return m_amntDets;
}

#ifdef POSITION_ALTERNATIVES
void Position::assume_f_pos(std::uint8_t altPos) noexcept {
	if (m_fPos == altPos) {
		return;
	}
	if (m_altPosBitset.get(altPos)) {
		m_altPosBitset.set(m_fPos);//effectively do a swap of possibilities with m_fPos and altPos
	}
	m_altPosBitset.clear(altPos);
	m_fPos = altPos;
	if (m_fPos == m_d1Pos || m_fPos == m_d2Pos || m_fPos == m_d3Pos || m_fPos == m_d4Pos || m_fPos == m_d5Pos) {
		m_state = State::DetsCaughtFug;
	} else if (m_ply >= LastPly) {
		m_state = State::FugEscaped;
	} else if (is_tf() && MoveGen::no_moves(*this)) {
		m_state = State::NoMovesForFug;
	} else if (not is_tf() && MoveGen::no_moves(*this)) {
		m_state = State::NoMovesForAllDets;
	} else {
		m_state = State::Ongoing;
	}
}

AltPosHelper Position::alt_pos() const noexcept {
	return AltPosHelper{ *this };
}

unsigned Position::amount_possible_flocations() const noexcept {
	return 1 + m_altPosBitset.count();
}

AltPosBitset Position::get_alt_pos() const noexcept {
	return m_altPosBitset;
}

void Position::set_alt_pos(const AltPosBitset& altPos) noexcept {
	m_altPosBitset = altPos;
}

void Position::clear_alt_pos() noexcept {
	m_altPosBitset.clear();
}
#endif

bool Position::is_finished() const noexcept {
	return m_state != State::Ongoing && m_state != State::None;
}

bool Position::is_win_for_fug() const noexcept {
	return m_state == State::FugEscaped || m_state == State::NoMovesForAllDets;
}

bool Position::is_win_for_det() const noexcept {
	return m_state == State::DetsCaughtFug || m_state == State::NoMovesForFug;
}

Position Position::do_move(Move move) const {
	return move.is_fug_move() ? do_fug_move(move) : do_det_move(move);
}

Position Position::do_move_precheck(Move move) const {
	if (not MoveGen::is_legal(*this, move)) {
		Exceptions::illegal_move();
	}

	return do_move(move);
}

Position Position::do_null_move() const {
	Position result{ *this };
	++result.m_ply;
	if (is_tf()) {
		result.update_state_after_fug();
	} else {
		result.update_state_after_det();
	}
	return result;
}

State Position::state() const noexcept {
	return m_state;
}

void Position::clear() noexcept {
	m_fPos = 0;
	m_d1Pos = 0;
	m_d2Pos = 0;
	m_d3Pos = 0;
	m_d4Pos = 0;
	m_d5Pos = 0;

	m_fTax = 0;
	m_fBus = 0;
	m_fUnd = 0;
	m_fBla = 0;
	m_fDou = 0;

	m_d1Tax = 0;
	m_d1Bus = 0;
	m_d1Und = 0;

	m_d2Tax = 0;
	m_d2Bus = 0;
	m_d2Und = 0;

	m_d3Tax = 0;
	m_d3Bus = 0;
	m_d3Und = 0;

	m_d4Tax = 0;
	m_d4Bus = 0;
	m_d4Und = 0;

	m_d5Tax = 0;
	m_d5Bus = 0;
	m_d5Und = 0;

	m_ply = 0;
	m_amntDets = 0;

#ifdef POSITION_ALTERNATIVES
	m_altPosBitset.clear();
#endif

	m_state = State::None;
}

State Position::calc_current_state() const {
	if (m_ply >= LastPly) {
		return State::FugEscaped;
	}
	if (MoveGen::no_moves(*this)) {
		return is_tf() ? State::NoMovesForFug : State::NoMovesForAllDets;
	}
	if (m_d1Pos == m_fPos || m_d2Pos == m_fPos || m_d3Pos == m_fPos || m_d4Pos == m_fPos || m_d5Pos == m_fPos) {
		return State::DetsCaughtFug;
	}
	return State::Ongoing;
}

Position Position::do_fug_move(Move move) const {
	Position result{ move.fug_is_double() ? do_fug_double_move(move) : do_fug_single_move(move) };
	result.canonize();
	result.update_state_after_fug();
	return result;
}

Position Position::do_fug_single_move(Move move) const {
	Position result{ *this };
	result.m_fPos = move.fug_to1();

	const Card card{ move.fug_card1() };
	switch (card) {
	case Card::Taxi:
		--result.m_fTax;
		break;
	case Card::Bus:
		--result.m_fBus;
		break;
	case Card::Underground:
		--result.m_fUnd;
		break;
	case Card::Black:
		--result.m_fBla;
		break;
	case Card::None:
	case Card::Double:
	default:
		Exceptions::logic_error();
	}

	result.m_ply = util::narrow<std::uint8_t>(m_ply + 1);

#ifdef POSITION_ALTERNATIVES
	result.m_altPosBitset.clear();

	std::array<std::uint8_t, 200> newAltPosBitsetArr{};

	if (std::find(fugOpenLocAfterPly.begin(), fugOpenLocAfterPly.end(), m_ply) != fugOpenLocAfterPly.end()) {
		for (const std::uint8_t to : Field{ m_fPos }.connections(card)) {
			newAltPosBitsetArr[to] = 255;
		}
	} else {
		for (const std::uint8_t altPos : alt_pos()) {
			for (const std::uint8_t to : Field{ altPos }.connections(card)) {
				newAltPosBitsetArr[to] = 255;
			}
		}
	}

	newAltPosBitsetArr[result.m_fPos] = 0;
	newAltPosBitsetArr[result.m_d1Pos] = 0;
	newAltPosBitsetArr[result.m_d2Pos] = 0;
	newAltPosBitsetArr[result.m_d3Pos] = 0;
	if (result.m_d4Pos < 199) {
		newAltPosBitsetArr[result.m_d4Pos] = 0;
	}
	if (result.m_d5Pos < 199) {
		newAltPosBitsetArr[result.m_d5Pos] = 0;
	}

	result.m_altPosBitset.gather(newAltPosBitsetArr);
#endif

	return result;
}

Position Position::do_fug_double_move(Move move) const {
	Position result{ *this };
	result.m_fPos = move.fug_to2();

	--result.m_fDou;
	const Card card1{ move.fug_card1() };
	switch (card1) {
	case Card::Taxi:
		--result.m_fTax;
		break;
	case Card::Bus:
		--result.m_fBus;
		break;
	case Card::Underground:
		--result.m_fUnd;
		break;
	case Card::Black:
		--result.m_fBla;
		break;
	case Card::None:
	case Card::Double:
	default:
		Exceptions::logic_error();
	}
	const Card card2{ move.fug_card2() };
	switch (card2) {
	case Card::Taxi:
		--result.m_fTax;
		break;
	case Card::Bus:
		--result.m_fBus;
		break;
	case Card::Underground:
		--result.m_fUnd;
		break;
	case Card::Black:
		--result.m_fBla;
		break;
	case Card::None:
	case Card::Double:
	default:
		Exceptions::logic_error();
	}

	result.m_ply = util::narrow<std::uint8_t>(m_ply + 3);

#ifdef POSITION_ALTERNATIVES
	result.m_altPosBitset.clear();

	std::array<std::uint8_t, 200> newAltPosBitsetArr{};

	if (std::find(fugOpenLocAfterPly.begin(), fugOpenLocAfterPly.end(), m_ply) != fugOpenLocAfterPly.end()) {
		std::array<std::uint8_t, 199> tmpHelper{};

		for (const std::uint8_t to : Field{ m_fPos }.connections(card1)) {
			tmpHelper[to] = 255;
		}

		tmpHelper[result.m_d1Pos] = 0;
		tmpHelper[result.m_d2Pos] = 0;
		tmpHelper[result.m_d3Pos] = 0;
		if (result.m_d4Pos < 199) {
			tmpHelper[result.m_d4Pos] = 0;
		}
		if (result.m_d5Pos < 199) {
			tmpHelper[result.m_d5Pos] = 0;
		}

		for (auto it{ std::find(tmpHelper.begin(), tmpHelper.end(), 255) };
			 it != tmpHelper.end();
			 it = std::find(std::next(it), tmpHelper.end(), 255)) {
			const std::uint8_t altPos = static_cast<std::uint8_t>(std::distance(tmpHelper.begin(), it));
			for (const std::uint8_t to : Field{ altPos }.connections(card2)) {
				newAltPosBitsetArr[to] = 255;
			}
		}
	} else if (std::find(fugOpenLocAfterPly.begin(), fugOpenLocAfterPly.end(), m_ply + 2) != fugOpenLocAfterPly.end()) {
		for (const std::uint8_t to : Field{ move.fug_to1() }.connections(card2)) {
			newAltPosBitsetArr[to] = 255;
		}
	} else {
		std::array<std::uint8_t, 199> tmpHelper{};

		for (const std::uint8_t altPos : alt_pos()) {
			for (const std::uint8_t to : Field{ altPos }.connections(card1)) {
				tmpHelper[to] = 255;
			}
		}

		tmpHelper[result.m_d1Pos] = 0;
		tmpHelper[result.m_d2Pos] = 0;
		tmpHelper[result.m_d3Pos] = 0;
		if (result.m_d4Pos < 199) {
			tmpHelper[result.m_d4Pos] = 0;
		}
		if (result.m_d5Pos < 199) {
			tmpHelper[result.m_d5Pos] = 0;
		}

		for (auto it{ std::find(tmpHelper.begin(), tmpHelper.end(), 255) };
			 it != tmpHelper.end();
			 it = std::find(std::next(it), tmpHelper.end(), 255)) {
			const std::uint8_t altPos = static_cast<std::uint8_t>(std::distance(tmpHelper.begin(), it));
			for (const std::uint8_t to : Field{ altPos }.connections(card2)) {
				newAltPosBitsetArr[to] = 255;
			}
		}
	}

	newAltPosBitsetArr[result.m_fPos] = 0;
	newAltPosBitsetArr[result.m_d1Pos] = 0;
	newAltPosBitsetArr[result.m_d2Pos] = 0;
	newAltPosBitsetArr[result.m_d3Pos] = 0;
	if (result.m_d4Pos < 199) {
		newAltPosBitsetArr[result.m_d4Pos] = 0;
	}
	if (result.m_d5Pos < 199) {
		newAltPosBitsetArr[result.m_d5Pos] = 0;
	}

	result.m_altPosBitset.gather(newAltPosBitsetArr);
#endif

	return result;
}

void Position::update_state_after_fug() {
	if (m_ply >= LastPly) {
		m_state = State::FugEscaped;
		return;
	}
	if (MoveGen::no_moves(*this)) {
		m_state = State::NoMovesForAllDets;
		return;
	}
}

Position Position::do_det_move(Move move) const {
	Position result{ *this };
	++result.m_ply;

	if (move.det1_card() != Card::None) {
		result.m_d1Pos = move.det1_to();
#ifdef POSITION_ALTERNATIVES
		result.m_altPosBitset.clear(result.m_d1Pos);
#endif
		switch (move.det1_card()) {
		case Card::Taxi:
			--result.m_d1Tax;
			++result.m_fTax;
			break;
		case Card::Bus:
			--result.m_d1Bus;
			++result.m_fBus;
			break;
		case Card::Underground:
			--result.m_d1Und;
			++result.m_fUnd;
			break;
		case Card::Black:
		case Card::None:
		case Card::Double:
		default:
			Exceptions::logic_error();
		}
	}

	if (move.det2_card() != Card::None) {
		result.m_d2Pos = move.det2_to();
#ifdef POSITION_ALTERNATIVES
		result.m_altPosBitset.clear(result.m_d2Pos);
#endif
		switch (move.det2_card()) {
		case Card::Taxi:
			--result.m_d2Tax;
			++result.m_fTax;
			break;
		case Card::Bus:
			--result.m_d2Bus;
			++result.m_fBus;
			break;
		case Card::Underground:
			--result.m_d2Und;
			++result.m_fUnd;
			break;
		case Card::Black:
		case Card::None:
		case Card::Double:
		default:
			Exceptions::logic_error();
		}
	}

	if (move.det3_card() != Card::None) {
		result.m_d3Pos = move.det3_to();
#ifdef POSITION_ALTERNATIVES
		result.m_altPosBitset.clear(result.m_d3Pos);
#endif
		switch (move.det3_card()) {
		case Card::Taxi:
			--result.m_d3Tax;
			++result.m_fTax;
			break;
		case Card::Bus:
			--result.m_d3Bus;
			++result.m_fBus;
			break;
		case Card::Underground:
			--result.m_d3Und;
			++result.m_fUnd;
			break;
		case Card::Black:
		case Card::None:
		case Card::Double:
		default:
			Exceptions::logic_error();
		}
	}

	if (move.det4_card() != Card::None) {
		result.m_d4Pos = move.det4_to();
#ifdef POSITION_ALTERNATIVES
		result.m_altPosBitset.clear(result.m_d4Pos);
#endif
		switch (move.det4_card()) {
		case Card::Taxi:
			--result.m_d4Tax;
			++result.m_fTax;
			break;
		case Card::Bus:
			--result.m_d4Bus;
			++result.m_fBus;
			break;
		case Card::Underground:
			--result.m_d4Und;
			++result.m_fUnd;
			break;
		case Card::Black:
		case Card::None:
		case Card::Double:
		default:
			Exceptions::logic_error();
		}
	}

	if (move.det5_card() != Card::None) {
		result.m_d5Pos = move.det5_to();
#ifdef POSITION_ALTERNATIVES
		result.m_altPosBitset.clear(result.m_d5Pos);
#endif
		switch (move.det5_card()) {
		case Card::Taxi:
			--result.m_d5Tax;
			++result.m_fTax;
			break;
		case Card::Bus:
			--result.m_d5Bus;
			++result.m_fBus;
			break;
		case Card::Underground:
			--result.m_d5Und;
			++result.m_fUnd;
			break;
		case Card::Black:
		case Card::None:
		case Card::Double:
		default:
			Exceptions::logic_error();
		}
	}

	result.canonize();
	result.update_state_after_det();
	return result;
}

void Position::update_state_after_det() {
	if (m_fPos == m_d1Pos || m_fPos == m_d2Pos || m_fPos == m_d3Pos || m_fPos == m_d4Pos || m_fPos == m_d5Pos) {
		m_state = State::DetsCaughtFug;
		return;
	}
	if (MoveGen::no_moves(*this)) {
		m_state = State::NoMovesForFug;
		return;
	}
	if (m_ply >= LastPly) {
		m_state = State::FugEscaped;
		return;
	}
}

void Position::canonize() noexcept {
	std::array<DetInfo, 5> dets{};
	dets.at(0) = { m_d1Pos, m_d1Tax, m_d1Bus, m_d1Und };
	dets.at(1) = { m_d2Pos, m_d2Tax, m_d2Bus, m_d2Und };
	dets.at(2) = { m_d3Pos, m_d3Tax, m_d3Bus, m_d3Und };
	dets.at(3) = { m_d4Pos, m_d4Tax, m_d4Bus, m_d4Und };
	dets.at(4) = { m_d5Pos, m_d5Tax, m_d5Bus, m_d5Und };

	std::sort(dets.begin(), dets.end());

	m_d1Pos = dets.at(0).pos;
	m_d1Tax = dets.at(0).tax;
	m_d1Bus = dets.at(0).bus;
	m_d1Und = dets.at(0).und;

	m_d2Pos = dets.at(1).pos;
	m_d2Tax = dets.at(1).tax;
	m_d2Bus = dets.at(1).bus;
	m_d2Und = dets.at(1).und;

	m_d3Pos = dets.at(2).pos;
	m_d3Tax = dets.at(2).tax;
	m_d3Bus = dets.at(2).bus;
	m_d3Und = dets.at(2).und;

	m_d4Pos = dets.at(3).pos;
	m_d4Tax = dets.at(3).tax;
	m_d4Bus = dets.at(3).bus;
	m_d4Und = dets.at(3).und;

	m_d5Pos = dets.at(4).pos;
	m_d5Tax = dets.at(4).tax;
	m_d5Bus = dets.at(4).bus;
	m_d5Und = dets.at(4).und;
}

bool operator==(const Position& l, const Position& r) noexcept {
	return std::memcmp(&l, &r, sizeof(Position)) == 0;
}

bool operator!=(const Position& l, const Position& r) noexcept {
	return !(l == r);
}

bool operator<(const Position& l, const Position& r) noexcept {
	return std::memcmp(&l, &r, sizeof(Position)) < 0;
}

bool operator<=(const Position& l, const Position& r) noexcept {
	return !(l > r);
}

bool operator>(const Position& l, const Position& r) noexcept {
	return r < l;
}

bool operator>=(const Position& l, const Position& r) noexcept {
	return !(l < r);
}

std::istream& operator>>(std::istream& is, Position& pos) {
	int amntDets{};
	int ply{};
	int fPos{};
	int fTax{};
	int fBus{};
	int fUnd{};
	int fBla{};
	int fDou{};
	int d1Pos{};
	int d1Tax{};
	int d1Bus{};
	int d1Und{};
	int d2Pos{};
	int d2Tax{};
	int d2Bus{};
	int d2Und{};
	int d3Pos{};
	int d3Tax{};
	int d3Bus{};
	int d3Und{};
	int d4Pos{};
	int d4Tax{};
	int d4Bus{};
	int d4Und{};
	int d5Pos{};
	int d5Tax{};
	int d5Bus{};
	int d5Und{};
	char separator{};
	pos.clear();

	is >> amntDets;
	is >> separator;
	is >> ply;
	is >> separator;
	is >> fPos;
	is >> fTax;
	is >> fBus;
	is >> fUnd;
	is >> fBla;
	is >> fDou;
	is >> separator;

	is >> d1Pos;
	is >> d1Tax;
	is >> d1Bus;
	is >> d1Und;
	is >> separator;

	is >> d2Pos;
	is >> d2Tax;
	is >> d2Bus;
	is >> d2Und;
	is >> separator;

	is >> d3Pos;
	is >> d3Tax;
	is >> d3Bus;
	is >> d3Und;
	is >> separator;

	pos.m_amntDets = static_cast<std::uint8_t>(amntDets);
	pos.m_ply = static_cast<std::uint8_t>(ply);
	pos.m_fPos = static_cast<std::uint8_t>(fPos - 1);
	pos.m_fTax = static_cast<std::uint8_t>(fTax);
	pos.m_fBus = static_cast<std::uint8_t>(fBus);
	pos.m_fUnd = static_cast<std::uint8_t>(fUnd);
	pos.m_fBla = static_cast<std::uint8_t>(fBla);
	pos.m_fDou = static_cast<std::uint8_t>(fDou);
	pos.m_d1Pos = static_cast<std::uint8_t>(d1Pos - 1);
	pos.m_d1Tax = static_cast<std::uint8_t>(d1Tax);
	pos.m_d1Bus = static_cast<std::uint8_t>(d1Bus);
	pos.m_d1Und = static_cast<std::uint8_t>(d1Und);
	pos.m_d2Pos = static_cast<std::uint8_t>(d2Pos - 1);
	pos.m_d2Tax = static_cast<std::uint8_t>(d2Tax);
	pos.m_d2Bus = static_cast<std::uint8_t>(d2Bus);
	pos.m_d2Und = static_cast<std::uint8_t>(d2Und);
	pos.m_d3Pos = static_cast<std::uint8_t>(d3Pos - 1);
	pos.m_d3Tax = static_cast<std::uint8_t>(d3Tax);
	pos.m_d3Bus = static_cast<std::uint8_t>(d3Bus);
	pos.m_d3Und = static_cast<std::uint8_t>(d3Und);

	if (amntDets > 3) {
		is >> d4Pos
			>> d4Tax
			>> d4Bus
			>> d4Und
			>> separator;

		pos.m_d4Pos = static_cast<std::uint8_t>(d4Pos - 1);
		pos.m_d4Tax = static_cast<std::uint8_t>(d4Tax);
		pos.m_d4Bus = static_cast<std::uint8_t>(d4Bus);
		pos.m_d4Und = static_cast<std::uint8_t>(d4Und);

		if (amntDets > 4) {
			is >> d5Pos
				>> d5Tax
				>> d5Bus
				>> d5Und
				>> separator;

			pos.m_d5Pos = static_cast<std::uint8_t>(d5Pos - 1);
			pos.m_d5Tax = static_cast<std::uint8_t>(d5Tax);
			pos.m_d5Bus = static_cast<std::uint8_t>(d5Bus);
			pos.m_d5Und = static_cast<std::uint8_t>(d5Und);
		} else {
			pos.m_d5Pos = d5PosDefault;
			pos.m_d5Tax = 0;
			pos.m_d5Bus = 0;
			pos.m_d5Und = 0;
		}
	} else {
		pos.m_d4Pos = d4PosDefault;
		pos.m_d4Tax = 0;
		pos.m_d4Bus = 0;
		pos.m_d4Und = 0;

		pos.m_d5Pos = d5PosDefault;
		pos.m_d5Tax = 0;
		pos.m_d5Bus = 0;
		pos.m_d5Und = 0;
	}

	while (is.peek() != '/') {
		int altpos{};
		is >> altpos;
#ifdef POSITION_ALTERNATIVES
		pos.m_altPosBitset.set(altpos - 1);
#endif
		is.ignore(1);
	}
	
	is >> separator;

	pos.canonize();
	pos.calc_current_state();

	return is;
}

std::ostream& operator<<(std::ostream& os, const Position& pos) {
	os << +pos.m_amntDets
		<< '/'
		<< +pos.m_ply
		<< '/'
		<< 1 + pos.m_fPos
		<< ' '
		<< +pos.m_fTax
		<< ' '
		<< +pos.m_fBus
		<< ' '
		<< +pos.m_fUnd
		<< ' '
		<< +pos.m_fBla
		<< ' '
		<< +pos.m_fDou
		<< '/';
	os << 1 + pos.m_d1Pos
		<< ' '
		<< +pos.m_d1Tax
		<< ' '
		<< +pos.m_d1Bus
		<< ' '
		<< +pos.m_d1Und
		<< '/';
	os << 1 + pos.m_d2Pos
		<< ' '
		<< +pos.m_d2Tax
		<< ' '
		<< +pos.m_d2Bus
		<< ' '
		<< +pos.m_d2Und
		<< '/';
	os << 1 + pos.m_d3Pos
		<< ' '
		<< +pos.m_d3Tax
		<< ' '
		<< +pos.m_d3Bus
		<< ' '
		<< +pos.m_d3Und
		<< '/';
	if (pos.m_amntDets > 3) {
		os << 1 + pos.m_d4Pos
			<< ' '
			<< +pos.m_d4Tax
			<< ' '
			<< +pos.m_d4Bus
			<< ' '
			<< +pos.m_d4Und
			<< '/';
	}
	if (pos.m_amntDets > 4) {
		os << 1 + pos.m_d5Pos
			<< ' '
			<< +pos.m_d5Tax
			<< ' '
			<< +pos.m_d5Bus
			<< ' '
			<< +pos.m_d5Und
			<< '/';
	}

#ifdef POSITION_ALTERNATIVES
	for (const std::uint8_t altPos : pos.alt_pos()) {
		if (altPos == pos.m_fPos) {
			continue;
		}
		os << 1 + altPos << ' ';
	}
#endif

	os << "/";

	return os;
}

std::size_t std::hash<Position>::operator()(const Position& pos) const noexcept {
	return fixed_hash::hash(pos);
}
