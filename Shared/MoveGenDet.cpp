#include "pch.h"

#include "MoveGenDet.h"

#include <cstdint>

#include <algorithm>
#include <array>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "Card.h"
#include "ConditionCheck.h"
#include "ConnectionsHelper.h"
#include "Exceptions.h"
#include "Field.h"
#include "Move.h"
#include "Player.h"
#include "Position.h"
#include "util.h"


namespace MoveGen::Det {
	namespace {
		using Pos5T = std::array<std::uint8_t, 5>;
		using Car5T = std::array<std::array<bool, 3>, 5>;
		using Con5T = std::array<std::array<ConnectionsHelper, 3>, 5>;


		class ToIter {
		public:
			ToIter(bool didNone, std::uint8_t pos) noexcept : doNone{ true }, didNone{ didNone }, pos{ pos }, iter{} {}
			explicit ToIter(std::array<std::uint8_t, 1792>::const_iterator iter) noexcept : iter{ iter } {}

			std::uint8_t operator*() const noexcept {
				if (doNone) {
					return pos;
				} else {
					return *iter;
				}
			}

			ToIter& operator++() noexcept {
				if (doNone) {
					didNone = true;
				} else {
					++iter;
				}
				return *this;
			}

			auto operator<=>(const ToIter&) const noexcept = default;
		private:
			bool doNone = false;
			bool didNone = false;
			std::uint8_t pos = 0;
			std::array<std::uint8_t, 1792>::const_iterator iter = {};
		};

		class ToIterHelper {
		public:
			explicit ToIterHelper(std::uint8_t pos) noexcept : pos{ pos }, doNone{ true } {}
			ToIterHelper(bool has, ConnectionsHelper conns) noexcept : hasCard{ has }, conns{ conns } {}

			ToIter begin() const noexcept {
				if (doNone) {
					return ToIter{ false, pos };
				} else {
					if (hasCard) {
						return ToIter{ conns.begin() };
					} else {
						return ToIter{ conns.end() };
					}
				}
			}

			ToIter end() const noexcept {
				if (doNone) {
					return ToIter{ true, pos };
				} else {
					return ToIter{ conns.end() };
				}
			}

		private:
			std::uint8_t pos = 0;
			bool hasCard = false;
			ConnectionsHelper conns = ConnectionsHelper{ 0, 0 };
			bool doNone = false;
		};


		bool any(std::array<bool, 3> hasCards, std::array<ConnectionsHelper, 3> conns) {
			if (hasCards[0]) {
				if (std::distance(conns[0].begin(), conns[0].end()) != 0) {
					return true;
				}
			}

			if (hasCards[1]) {
				if (std::distance(conns[1].begin(), conns[1].end()) != 0) {
					return true;
				}
			}

			if (hasCards[2]) {
				if (std::distance(conns[2].begin(), conns[2].end()) != 0) {
					return true;
				}
			}

			return false;
		}
	}

	std::vector<Move> moves(const Position& pos) noexcept {
		const Pos5T detPos{ pos.get_d_pos() };
		const Car5T detCards{ pos.get_d_has_card_mat() };
		const Con5T detConns{ pos.get_d_conn_mat() };
		std::vector<Move> result{};
		const int baseNoneMoves{ 5 - pos.det_amount() };
		//these are 11 nested loops
		//ain't no way this is performant, but it is the neatest way to do it
		//i bet there are more ways to cut loops by looking at the needed amount of none-moves more closely
		for (int enforcedNoneMoves{ baseNoneMoves }; enforcedNoneMoves < 5; ++enforcedNoneMoves) {
			for (Card d1Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
				const int currentNoneMoves1{ d1Card == Card::None };
				if (currentNoneMoves1 > enforcedNoneMoves || currentNoneMoves1 < enforcedNoneMoves - 4) {
					continue;
				}
				for (std::uint8_t d1To : d1Card == Card::None ? ToIterHelper{ detPos[0] } : ToIterHelper{ detCards[0][std::to_underlying(d1Card) - 1], detConns[0][std::to_underlying(d1Card) - 1] }) {
					for (Card d2Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
						const int currentNoneMoves2{ currentNoneMoves1 + (d2Card == Card::None) };
						if (currentNoneMoves2 > enforcedNoneMoves || currentNoneMoves2 < enforcedNoneMoves - 3) {
							continue;
						}
						for (std::uint8_t d2To : d2Card == Card::None ? ToIterHelper{ detPos[1] } : ToIterHelper{ detCards[1][std::to_underlying(d2Card) - 1], detConns[1][std::to_underlying(d2Card) - 1] }) {
							if (d1To == d2To) {
								continue;
							}
							for (Card d3Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
								const int currentNoneMoves3{ currentNoneMoves2 + (d3Card == Card::None) };
								if (currentNoneMoves3 > enforcedNoneMoves || currentNoneMoves3 < enforcedNoneMoves - 2) {
									continue;
								}
								for (std::uint8_t d3To : d3Card == Card::None ? ToIterHelper{ detPos[2] } : ToIterHelper{ detCards[2][std::to_underlying(d3Card) - 1], detConns[2][std::to_underlying(d3Card) - 1] }) {
									if (d1To == d3To || d2To == d3To) {
										continue;
									}
									for (Card d4Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
										const int currentNoneMoves4{ currentNoneMoves3 + (d4Card == Card::None) };
										if (currentNoneMoves4 > enforcedNoneMoves || currentNoneMoves4 < enforcedNoneMoves - 1) {
											continue;
										}
										for (std::uint8_t d4To : d4Card == Card::None ? ToIterHelper{ detPos[3] } : ToIterHelper{ detCards[3][std::to_underlying(d4Card) - 1], detConns[3][std::to_underlying(d4Card) - 1] }) {
											if (d1To == d4To || d2To == d4To || d3To == d4To) {
												continue;
											}
											for (Card d5Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
												const int currentNoneMoves5{ currentNoneMoves4 + (d5Card == Card::None) };
												if (currentNoneMoves5 != enforcedNoneMoves) {
													continue;
												}
												for (std::uint8_t d5To : d5Card == Card::None ? ToIterHelper{ detPos[4] } : ToIterHelper{ detCards[4][std::to_underlying(d5Card) - 1], detConns[4][std::to_underlying(d5Card) - 1] }) {
													if (d1To == d5To || d2To == d5To || d3To == d5To || d4To == d5To) {
														continue;
													}
													result.emplace_back(d1To, d1Card, d2To, d2Card, d3To, d3Card, d4To, d4Card, d5To, d5Card);
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
			if (!result.empty()) {
				return result;
			}
		}
		//if we are here then there would be 5 none-moves, which means the current position has no legal move
		//but then movegen would have been called on a finished position
		//which should never happen
		Exceptions::logic_error();
	}

	bool no_moves(const Position& pos) noexcept {
		const Pos5T detPos{ pos.get_d_pos() };
		const Car5T detCards{ pos.get_d_has_card_mat() };
		const Con5T detConns{ pos.get_d_conn_mat() };
		const int baseNoneMoves{ 5 - pos.det_amount() };
		//these are 11 nested loops
		//ain't no way this is performant, but it is the neatest way to do it
		//i bet there are more ways to cut loops by looking at the needed amount of none-moves more closely
		for (int enforcedNoneMoves{ baseNoneMoves }; enforcedNoneMoves < 5; ++enforcedNoneMoves) {
			for (const Card d1Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
				const int currentNoneMoves1{ d1Card == Card::None };
				if (currentNoneMoves1 > enforcedNoneMoves || currentNoneMoves1 < enforcedNoneMoves - 4) {
					continue;
				}
				for (const std::uint8_t d1To : d1Card == Card::None ? ToIterHelper{ detPos[0] } : ToIterHelper{ detCards[0][std::to_underlying(d1Card) - 1], detConns[0][std::to_underlying(d1Card) - 1] }) {
					for (const Card d2Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
						const int currentNoneMoves2{ currentNoneMoves1 + (d2Card == Card::None) };
						if (currentNoneMoves2 > enforcedNoneMoves || currentNoneMoves2 < enforcedNoneMoves - 3) {
							continue;
						}
						for (const std::uint8_t d2To : d2Card == Card::None ? ToIterHelper{ detPos[1] } : ToIterHelper{ detCards[1][std::to_underlying(d2Card) - 1], detConns[1][std::to_underlying(d2Card) - 1] }) {
							if (d1To == d2To) {
								continue;
							}
							for (const Card d3Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
								const int currentNoneMoves3{ currentNoneMoves2 + (d3Card == Card::None) };
								if (currentNoneMoves3 > enforcedNoneMoves || currentNoneMoves3 < enforcedNoneMoves - 2) {
									continue;
								}
								for (const std::uint8_t d3To : d3Card == Card::None ? ToIterHelper{ detPos[2] } : ToIterHelper{ detCards[2][std::to_underlying(d3Card) - 1], detConns[2][std::to_underlying(d3Card) - 1] }) {
									if (d1To == d3To || d2To == d3To) {
										continue;
									}
									for (const Card d4Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
										const int currentNoneMoves4{ currentNoneMoves3 + (d4Card == Card::None) };
										if (currentNoneMoves4 > enforcedNoneMoves || currentNoneMoves4 < enforcedNoneMoves - 1) {
											continue;
										}
										for (const std::uint8_t d4To : d4Card == Card::None ? ToIterHelper{ detPos[3] } : ToIterHelper{ detCards[3][std::to_underlying(d4Card) - 1], detConns[3][std::to_underlying(d4Card) - 1] }) {
											if (d1To == d4To || d2To == d4To || d3To == d4To) {
												continue;
											}
											for (const Card d5Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
												const int currentNoneMoves5{ currentNoneMoves4 + (d5Card == Card::None) };
												if (currentNoneMoves5 != enforcedNoneMoves) {
													continue;
												}
												for (const std::uint8_t d5To : d5Card == Card::None ? ToIterHelper{ detPos[4] } : ToIterHelper{ detCards[4][std::to_underlying(d5Card) - 1], detConns[4][std::to_underlying(d5Card) - 1] }) {
													if (d1To == d5To || d2To == d5To || d3To == d5To || d4To == d5To) {
														continue;
													}
													return false;
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
		//if we are here then there would be 5 none-moves, which means the current position has no legal move
		return true;
	}

	bool is_legal(const Position& pos, Move move) noexcept {
		if (move.is_fug_move()) {
			return false;
		}
		//we technically need to check if no move with more moving detectives is possible
		//eg, if 3 dets could move but only 2 do in the supplied move

		const Pos5T detPos{ pos.get_d_pos() };
		const Car5T detCards{ pos.get_d_has_card_mat() };
		const Con5T detConns{ pos.get_d_conn_mat() };
		const int baseNoneMoves{ 5 - pos.det_amount() };
		const int moveNoneMoves{ util::narrow<int>(move.det_amount_moving_dets()) };
		for (int enforcedNoneMoves{ baseNoneMoves }; enforcedNoneMoves < moveNoneMoves; ++enforcedNoneMoves) {
			for (const Card d1Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
				const int currentNoneMoves1{ d1Card == Card::None };
				if (currentNoneMoves1 > enforcedNoneMoves || currentNoneMoves1 < enforcedNoneMoves - 4) {
					continue;
				}
				for (const std::uint8_t d1To : d1Card == Card::None ? ToIterHelper{ detPos[0] } : ToIterHelper{ detCards[0][std::to_underlying(d1Card) - 1], detConns[0][std::to_underlying(d1Card) - 1] }) {
					for (const Card d2Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
						const int currentNoneMoves2{ currentNoneMoves1 + (d2Card == Card::None) };
						if (currentNoneMoves2 > enforcedNoneMoves || currentNoneMoves2 < enforcedNoneMoves - 3) {
							continue;
						}
						for (const std::uint8_t d2To : d2Card == Card::None ? ToIterHelper{ detPos[1] } : ToIterHelper{ detCards[1][std::to_underlying(d2Card) - 1], detConns[1][std::to_underlying(d2Card) - 1] }) {
							if (d1To == d2To) {
								continue;
							}
							for (const Card d3Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
								const int currentNoneMoves3{ currentNoneMoves2 + (d3Card == Card::None) };
								if (currentNoneMoves3 > enforcedNoneMoves || currentNoneMoves3 < enforcedNoneMoves - 2) {
									continue;
								}
								for (const std::uint8_t d3To : d3Card == Card::None ? ToIterHelper{ detPos[2] } : ToIterHelper{ detCards[2][std::to_underlying(d3Card) - 1], detConns[2][std::to_underlying(d3Card) - 1] }) {
									if (d1To == d3To || d2To == d3To) {
										continue;
									}
									for (const Card d4Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
										const int currentNoneMoves4{ currentNoneMoves3 + (d4Card == Card::None) };
										if (currentNoneMoves4 > enforcedNoneMoves || currentNoneMoves4 < enforcedNoneMoves - 1) {
											continue;
										}
										for (const std::uint8_t d4To : d4Card == Card::None ? ToIterHelper{ detPos[3] } : ToIterHelper{ detCards[3][std::to_underlying(d4Card) - 1], detConns[3][std::to_underlying(d4Card) - 1] }) {
											if (d1To == d4To || d2To == d4To || d3To == d4To) {
												continue;
											}
											for (const Card d5Card : {Card::None, Card::Taxi, Card::Bus, Card::Underground}) {
												const int currentNoneMoves5{ currentNoneMoves4 + (d5Card == Card::None) };
												if (currentNoneMoves5 != enforcedNoneMoves) {
													continue;
												}
												for (const std::uint8_t d5To : d5Card == Card::None ? ToIterHelper{ detPos[4] } : ToIterHelper{ detCards[4][std::to_underlying(d5Card) - 1], detConns[4][std::to_underlying(d5Card) - 1] }) {
													if (d1To == d5To || d2To == d5To || d3To == d5To || d4To == d5To) {
														continue;
													}
													return false;
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}

		const Card ca1 = move.det1_card();
		std::uint8_t post1{};
		if (ca1 != Card::None) {
			if (!pos.has<Player::D1>(ca1)) {
				return false;
			}
			ConnectionsHelper conns = Field{ pos.pos<Player::D1>() }.connections(ca1);
			const std::uint8_t to1 = move.det1_to();
			if (std::none_of(conns.begin(), conns.end(), [=] (std::uint8_t to) {return to == to1; })) {
				return false;
			}
			post1 = to1;
		} else {
			post1 = pos.pos<Player::D1>();
		}

		const Card ca2 = move.det2_card();
		std::uint8_t post2{};
		if (ca2 != Card::None) {
			if (!pos.has<Player::D2>(ca2)) {
				return false;
			}
			ConnectionsHelper conns = Field{ pos.pos<Player::D2>() }.connections(ca2);
			const std::uint8_t to2 = move.det2_to();
			if (std::none_of(conns.begin(), conns.end(), [=] (std::uint8_t to) {return to == to2; })) {
				return false;
			}
			post2 = to2;
		} else {
			post2 = pos.pos<Player::D2>();
		}

		const Card ca3 = move.det3_card();
		std::uint8_t post3{};
		if (ca3 != Card::None) {
			if (!pos.has<Player::D3>(ca3)) {
				return false;
			}
			ConnectionsHelper conns = Field{ pos.pos<Player::D3>() }.connections(ca3);
			const std::uint8_t to3 = move.det3_to();
			if (std::none_of(conns.begin(), conns.end(), [=] (std::uint8_t to) {return to == to3; })) {
				return false;
			}
			post3 = to3;
		} else {
			post3 = pos.pos<Player::D3>();
		}

		const Card ca4 = move.det4_card();
		std::uint8_t post4{};
		if (ca4 != Card::None) {
			if (!pos.has<Player::D4>(ca4)) {
				return false;
			}
			ConnectionsHelper conns = Field{ pos.pos<Player::D4>() }.connections(ca4);
			const std::uint8_t to4 = move.det4_to();
			if (std::none_of(conns.begin(), conns.end(), [=] (std::uint8_t to) {return to == to4; })) {
				return false;
			}
			post4 = to4;
		} else {
			post4 = pos.pos<Player::D4>();
		}

		const Card ca5 = move.det5_card();
		std::uint8_t post5{};
		if (ca5 != Card::None) {
			if (!pos.has<Player::D5>(ca5)) {
				return false;
			}
			ConnectionsHelper conns = Field{ pos.pos<Player::D5>() }.connections(ca5);
			const std::uint8_t to5 = move.det5_to();
			if (std::none_of(conns.begin(), conns.end(), [=] (std::uint8_t to) {return to == to5; })) {
				return false;
			}
			post5 = to5;
		} else {
			post5 = pos.pos<Player::D5>();
		}

		if (ca1 == Card::None && ca2 == Card::None && ca3 == Card::None && ca4 == Card::None && ca5 == Card::None) {
			return false;
		}

		if (post1 == post2 || post1 == post3 || post1 == post4 || post1 == post5 || post2 == post3 || post2 == post4 || post2 == post5 || post3 == post4 || post3 == post5 || post4 == post5) {
			return false;
		}

		return true;
	}

	unsigned amount_dets_with_moves(const Position& pos) {
		const Car5T detCards{ pos.get_d_has_card_mat() };
		const Con5T detConns{ pos.get_d_conn_mat() };

		const unsigned anyD1{ any(detCards.at(0), detConns.at(0)) ? 1u : 0u };
		const unsigned anyD2{ any(detCards.at(1), detConns.at(1)) ? 1u : 0u };
		const unsigned anyD3{ any(detCards.at(2), detConns.at(2)) ? 1u : 0u };
		const unsigned anyD4{ any(detCards.at(3), detConns.at(3)) ? 1u : 0u };
		const unsigned anyD5{ any(detCards.at(4), detConns.at(4)) ? 1u : 0u };

		return anyD1 + anyD2 + anyD3 + anyD4 + anyD5;
	}

	bool has_moves(const Position& pos, unsigned detIndex) {
		const Car5T detCards{ pos.get_d_has_card_mat() };
		const Con5T detConns{ pos.get_d_conn_mat() };

		return any(detCards.at(detIndex), detConns.at(detIndex));
	}
}
