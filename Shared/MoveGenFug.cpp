#include "pch.h"

#include "MoveGenFug.h"

#include <cstdint>

#include <algorithm>
#include <array>
#include <utility>
#include <vector>

#include "Card.h"
#include "ConnectionsHelper.h"
#include "Exceptions.h"
#include "Field.h"
#include "Move.h"
#include "Player.h"
#include "Position.h"


namespace MoveGen::Fug {
	namespace {
		template <Card CT>
		void moves(std::vector<Move>& result, const Position& pos, std::array<std::uint8_t, 5> avoid, Field fField) {
			if (pos.has<Player::F, CT>()) {
				for (const std::uint8_t to : fField.connections<CT>()) {
					if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
						continue;
					}
					result.emplace_back(to, CT);
				}
			}
		}

		template <Card CT, Card Card1>
		void double_moves2(std::vector<Move>& result, const std::array<std::uint8_t, 4>& cardsArr, std::array<std::uint8_t, 5> avoid, Field fField) {
			constexpr int cardIdx{ std::to_underlying(CT) - 1 };
			if (cardsArr.at(cardIdx) != 0) {
				for (const std::uint8_t to : fField.connections<CT>()) {
					if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
						continue;
					}
					result.emplace_back(static_cast<std::uint8_t>(static_cast<unsigned>(fField)), Card1, to, CT);
				}
			}
		}

		template <Card CT>
		void double_moves(std::vector<Move>& result, std::array<std::uint8_t, 4>& cardsArr, const std::array<std::uint8_t, 5>& avoid, Field fField) {
			constexpr int cardIdx{ std::to_underlying(CT) - 1 };
			std::uint8_t& cardsElement{ cardsArr.at(cardIdx) };
			if (cardsElement != 0) {
				--cardsElement;
				for (const std::uint8_t to : fField.connections<CT>()) {
					if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
						continue;
					}
					double_moves2<Card::Taxi, CT>(result, cardsArr, avoid, Field{ to });
					double_moves2<Card::Bus, CT>(result, cardsArr, avoid, Field{ to });
					double_moves2<Card::Underground, CT>(result, cardsArr, avoid, Field{ to });
					double_moves2<Card::Black, CT>(result, cardsArr, avoid, Field{ to });
				}
				++cardsElement;
			}
		}


		template <Card CT>
		bool any_moves(const Position& pos, const std::array<std::uint8_t, 5>& avoid, Field fField) {
			if (pos.has<Player::F, CT>()) {
				for (const std::uint8_t to : fField.connections<CT>()) {
					if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
						continue;
					}
					return true;
				}
			}
			return false;
		}

		template <Card CT>
		bool any_double_moves2(std::array<std::uint8_t, 4>& cardsArr, const std::array<std::uint8_t, 5>& avoid, Field fField) {
			constexpr int cardIdx{ std::to_underlying(CT) - 1 };
			if (cardsArr.at(cardIdx) != 0) {
				for (const std::uint8_t to : fField.connections<CT>()) {
					if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
						continue;
					}
					return true;
				}
			}
			return false;
		}

		template <Card CT>
		bool any_double_moves(std::array<std::uint8_t, 4>& cardsArr, const std::array<std::uint8_t, 5>& avoid, Field fField) {
			constexpr int cardIdx{ std::to_underlying(CT) - 1 };
			std::uint8_t& cardsElement{ cardsArr.at(cardIdx) };
			if (cardsElement != 0) {
				--cardsElement;
				for (const std::uint8_t to : fField.connections<CT>()) {
					if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
						continue;
					}
					const Field tField{ to };
					if (any_double_moves2<Card::Taxi>(cardsArr, avoid, tField)) {
						return true;
					}
					if (any_double_moves2<Card::Bus>(cardsArr, avoid, tField)) {
						return true;
					}
					if (any_double_moves2<Card::Underground>(cardsArr, avoid, tField)) {
						return true;
					}
					if (any_double_moves2<Card::Black>(cardsArr, avoid, tField)) {
						return true;
					}
				}
				++cardsElement;
			}
			return false;
		}
	}

	std::vector<Move> moves(const Position& pos) {
		std::vector<Move> result{};
		const Field fField{ pos.pos<Player::F>() };
		const std::array<std::uint8_t, 5> avoid{ pos.get_d_pos() };
		moves<Card::Taxi>(result, pos, avoid, fField);
		moves<Card::Bus>(result, pos, avoid, fField);
		moves<Card::Underground>(result, pos, avoid, fField);
		moves<Card::Black>(result, pos, avoid, fField);
		if (pos.has<Player::F, Card::Double>()) {
			std::array<std::uint8_t, 4> cardsArr{ pos.get_f_card_arr() };
			double_moves<Card::Taxi>(result, cardsArr, avoid, fField);
			double_moves<Card::Bus>(result, cardsArr, avoid, fField);
			double_moves<Card::Underground>(result, cardsArr, avoid, fField);
			double_moves<Card::Black>(result, cardsArr, avoid, fField);
		}
		return result;
	}

	bool no_moves(const Position& pos) {
		const Field fField{ pos.pos<Player::F>() };
		const std::array<std::uint8_t, 5> avoid{ pos.get_d_pos() };
		if (any_moves<Card::Taxi>(pos, avoid, fField)) return false;
		if (any_moves<Card::Bus>(pos, avoid, fField)) return false;
		if (any_moves<Card::Underground>(pos, avoid, fField)) return false;
		if (any_moves<Card::Black>(pos, avoid, fField)) return false;
		if (pos.has<Player::F, Card::Double>()) {
			std::array<std::uint8_t, 4> cardsArr{ pos.get_f_card_arr() };
			if (any_double_moves<Card::Taxi>(cardsArr, avoid, fField)) return false;
			if (any_double_moves<Card::Bus>(cardsArr, avoid, fField)) return false;
			if (any_double_moves<Card::Underground>(cardsArr, avoid, fField)) return false;
			if (any_double_moves<Card::Black>(cardsArr, avoid, fField)) return false;
		}
		return true;
	}

	bool is_legal(const Position& pos, Move move) {
		if (!move.is_fug_move()) {
			return false;
		}
		const std::uint8_t to1 = move.fug_to1();
		const Card ca1 = move.fug_card1();
		if (!pos.has<Player::F>(ca1)) {
			return false;
		}
		ConnectionsHelper helper1 = Field{ pos.pos<Player::F>() }.connections(ca1);
		if (std::none_of(helper1.begin(), helper1.end(), [=] (std::uint8_t to) { return to == to1; })) {
			return false;
		}
		if (move.fug_is_double()) {
			if (!pos.has<Player::F, Card::Double>()) {
				return false;
			}
			std::array<std::uint8_t, 4> cardsArr{ pos.get_f_card_arr() };
			cardsArr.at(static_cast<std::size_t>(std::to_underlying(ca1)) - 1)--;
			const std::uint8_t to2 = move.fug_to2();
			const Card ca2 = move.fug_card2();
			if (cardsArr.at(static_cast<std::size_t>(std::to_underlying(ca2)) - 1) == 0) {
				return false;
			}
			ConnectionsHelper helper2 = Field{ to1 }.connections(ca2);
			if (std::none_of(helper2.begin(), helper2.end(), [=] (std::uint8_t to) { return to == to2; })) {
				return false;
			}
		}
		return true;
	}
}
