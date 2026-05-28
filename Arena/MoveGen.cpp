#include "pch.h"
#include "MoveGen.h"

#include "CheckedPosition.h"
#include "Card.h"
#include "Field.h"
#include "Player.h"
#include "Move.h"
#include "ConnectionsHelper.h"


namespace MoveGen {
	namespace Fug {
		namespace {
			template <Card CT>
			std::vector<Move> moves(const CheckedPosition& pos, std::array<std::uint8_t, 5> avoid, Board::Field fField) {
				std::vector<Move> result{};
				if (pos.has(Player::F, CT)) {
					for (const std::uint8_t to : fField.connections<CT>()) {
						if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
							continue;
						}
						result.push_back(Move{ to, 0, std::to_underlying(CT), 0,
											0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
											true, false });
					}
				}
				return result;
			}

			template <Card CT, Card Card1>
			std::vector<Move> double_moves2(const std::array<std::uint8_t, 4>& cardsArr, std::array<std::uint8_t, 5> avoid, Board::Field fField) {
				constexpr auto cardIdx{ std::to_underlying(CT) - 1 };
				std::vector<Move> result{};
#pragma warning(suppress: 26458)
				if (cardsArr.at(cardIdx) != 0) {
					for (const std::uint8_t to : fField.connections<CT>()) {
						if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
							continue;
						}
						result.push_back(Move{ static_cast<std::uint8_t>(fField), to, std::to_underlying(Card1), std::to_underlying(CT),
											0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
											true, false });
					}
				}
				return result;
			}

			template <Card CT>
			std::vector<Move> double_moves(std::array<std::uint8_t, 4>& cardsArr, const std::array<std::uint8_t, 5>& avoid, Board::Field fField) {
				constexpr auto cardIdx{ std::to_underlying(CT) - 1 };
				std::vector<Move> result{};
#pragma warning(suppress: 26458)
				auto& cardsElement{ cardsArr.at(cardIdx) };
				if (cardsElement != 0) {
					--cardsElement;
					for (const std::uint8_t to : fField.connections<CT>()) {
						if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
							continue;
						}
						result.append_range(double_moves2<Card::Taxi, CT>(cardsArr, avoid, Board::Field{ to }));
						result.append_range(double_moves2<Card::Bus, CT>(cardsArr, avoid, Board::Field{ to }));
						result.append_range(double_moves2<Card::Underground, CT>(cardsArr, avoid, Board::Field{ to }));
						result.append_range(double_moves2<Card::Black, CT>(cardsArr, avoid, Board::Field{ to }));
					}
					++cardsElement;
				}
				return result;
			}


			template <Card CT>
			bool any_moves(const CheckedPosition& pos, const std::array<std::uint8_t, 5>& avoid, Board::Field fField) {
				if (pos.has(Player::F, CT)) {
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
			bool any_double_moves2(std::array<std::uint8_t, 4>& cardsArr, const std::array<std::uint8_t, 5>& avoid, Board::Field fField) {
				constexpr auto cardIdx{ static_cast<std::underlying_type_t<Card>>(CT) - 1 };
#pragma warning(suppress: 26458)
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
			bool any_double_moves(std::array<std::uint8_t, 4>& cardsArr, const std::array<std::uint8_t, 5>& avoid, Board::Field fField) {
				constexpr auto cardIdx{ static_cast<std::underlying_type_t<Card>>(CT) - 1 };
#pragma warning(suppress: 26458)
				auto& cardsElement{ cardsArr.at(cardIdx) };
				if (cardsElement != 0) {
					--cardsElement;
					for (const std::uint8_t to : fField.connections<CT>()) {
						if (std::find(avoid.begin(), avoid.end(), to) != avoid.end()) {
							continue;
						}
						const Board::Field tField{ to };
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

		static std::vector<Move> moves(const CheckedPosition& pos) {
			std::vector<Move> result{};
			const Board::Field fField{ pos.pos(Player::F) };
			const auto avoid{ pos.get_d_pos() };
			result.append_range(moves<Card::Taxi>(pos, avoid, fField));
			result.append_range(moves<Card::Bus>(pos, avoid, fField));
			result.append_range(moves<Card::Underground>(pos, avoid, fField));
			result.append_range(moves<Card::Black>(pos, avoid, fField));
			if (pos.has(Player::F, Card::Double)) {
				auto cardsArr{ pos.get_f_card_arr() };
				result.append_range(double_moves<Card::Taxi>(cardsArr, avoid, fField));
				result.append_range(double_moves<Card::Bus>(cardsArr, avoid, fField));
				result.append_range(double_moves<Card::Underground>(cardsArr, avoid, fField));
				result.append_range(double_moves<Card::Black>(cardsArr, avoid, fField));
			}
			return result;
		}

		static bool no_moves(const CheckedPosition& pos) {
			const Board::Field fField{ pos.pos(Player::F) };
			const auto avoid{ pos.get_d_pos() };
			if (any_moves<Card::Taxi>(pos, avoid, fField)) return false;
			if (any_moves<Card::Bus>(pos, avoid, fField)) return false;
			if (any_moves<Card::Underground>(pos, avoid, fField)) return false;
			if (any_moves<Card::Black>(pos, avoid, fField)) return false;
			if (pos.has(Player::F, Card::Double)) {
				auto cardsArr{ pos.get_f_card_arr() };
				if (any_double_moves<Card::Taxi>(cardsArr, avoid, fField)) return false;
				if (any_double_moves<Card::Bus>(cardsArr, avoid, fField)) return false;
				if (any_double_moves<Card::Underground>(cardsArr, avoid, fField)) return false;
				if (any_double_moves<Card::Black>(cardsArr, avoid, fField)) return false;
			}
			return true;
		}
	}

	namespace Det {
		namespace {
			using Pos5T = std::array<std::uint8_t, 5>;
			using Car5T = std::array<std::array<bool, 3>, 5>;
			using Con5T = std::array<std::array<Board::ConnectionsHelper, 3>, 5>;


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
				ToIterHelper(bool has, Board::ConnectionsHelper conns) noexcept : hasCard{ has }, conns{ conns } {}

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
				Board::ConnectionsHelper conns = Board::ConnectionsHelper{ 0, 0 };
				bool doNone = false;
			};
		}

		static std::vector<Move> moves(const CheckedPosition& pos) {
			const Pos5T detPos{ pos.get_d_pos() };
			const Car5T detCards{ pos.get_d5_has_card_mat() };
			const Con5T detConns{ pos.get_d5_conn_mat() };
			std::vector<Move> result{};
			const int baseNoneMoves{ 5 - pos.amount_dets() };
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
														result.emplace_back(0ui8, 0ui8, 0ui8, 0ui8,
																			d1To, std::to_underlying(d1Card),
																			d2To, std::to_underlying(d2Card),
																			d3To, std::to_underlying(d3Card),
																			d4To, std::to_underlying(d4Card),
																			d5To, std::to_underlying(d5Card),
																			false, false);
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
			throw std::exception{};
		}

		static bool no_moves(const CheckedPosition& pos) {
			const Pos5T detPos{ pos.get_d_pos() };
			const Car5T detCards{ pos.get_d5_has_card_mat() };
			const Con5T detConns{ pos.get_d5_conn_mat() };
			const int baseNoneMoves{ 5 - pos.amount_dets() };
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
	}

	std::vector<Move> moves(const CheckedPosition& pos) {
		return pos.is_tf() ? Fug::moves(pos) : Det::moves(pos);
	}

	bool no_moves(const CheckedPosition& pos) {
		return pos.is_tf() ? Fug::no_moves(pos) : Det::no_moves(pos);
	}
}
