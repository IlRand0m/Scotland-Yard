#pragma once
#include <cstdint>
#include <iosfwd>


enum class Card : std::uint8_t;
enum class Player : std::uint8_t;
class Move;


class MoveStorage {
public:
	struct NoneTag {};

	MoveStorage() noexcept;
	MoveStorage(const MoveStorage&) noexcept;
	MoveStorage(MoveStorage&&) noexcept;
	MoveStorage& operator=(const MoveStorage&) noexcept;
	MoveStorage& operator=(MoveStorage&&) noexcept;
	~MoveStorage() noexcept;
	explicit MoveStorage(NoneTag) noexcept;
	MoveStorage(const Move& o) noexcept;

	MoveStorage(std::uint8_t to, Card card) noexcept;
	MoveStorage(std::uint8_t to1, Card card1, std::uint8_t to2, Card card2) noexcept;
	MoveStorage(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card) noexcept;
	MoveStorage(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card) noexcept;
	MoveStorage(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card, std::uint8_t d5To, Card d5Card) noexcept;


	bool is_null() const noexcept;
	bool not_null() const noexcept;


	bool is_fug_move() const noexcept;
	bool fug_is_double() const noexcept;
	std::uint8_t fug_to1() const noexcept;
	std::uint8_t fug_to2() const noexcept;
	Card fug_card1() const noexcept;
	Card fug_card2() const noexcept;


	std::uint8_t det1_to() const noexcept;
	std::uint8_t det2_to() const noexcept;
	std::uint8_t det3_to() const noexcept;
	std::uint8_t det4_to() const noexcept;
	std::uint8_t det5_to() const noexcept;


	Card det1_card() const noexcept;
	Card det2_card() const noexcept;
	Card det3_card() const noexcept;
	Card det4_card() const noexcept;
	Card det5_card() const noexcept;


	template <Player>
	std::uint8_t to() const noexcept;


	template <Player>
	Card card() const noexcept;


	void clear() noexcept;


	friend bool operator==(MoveStorage l, MoveStorage r) noexcept;
	friend bool operator!=(MoveStorage l, MoveStorage r) noexcept;
	friend bool operator<(MoveStorage l, MoveStorage r) noexcept;
	friend bool operator<=(MoveStorage l, MoveStorage r) noexcept;
	friend bool operator>(MoveStorage l, MoveStorage r) noexcept;
	friend bool operator>=(MoveStorage l, MoveStorage r) noexcept;
	friend std::ostream& operator<<(std::ostream& os, const MoveStorage& move);
	friend std::size_t hash(MoveStorage move) noexcept;

private:
	void set_f_move_dest1(std::uint8_t to) noexcept;
	void set_f_move_dest2(std::uint8_t to) noexcept;
	void set_f_move_card1(Card card) noexcept;
	void set_f_move_card2(Card card) noexcept;
	void set_as_f_move() noexcept;


	void set_d1_move_dest(std::uint8_t to) noexcept;
	void set_d2_move_dest(std::uint8_t to) noexcept;
	void set_d3_move_dest(std::uint8_t to) noexcept;
	void set_d4_move_dest(std::uint8_t to) noexcept;
	void set_d5_move_dest(std::uint8_t to) noexcept;
	void set_d1_move_card(Card card) noexcept;
	void set_d2_move_card(Card card) noexcept;
	void set_d3_move_card(Card card) noexcept;
	void set_d4_move_card(Card card) noexcept;
	void set_d5_move_card(Card card) noexcept;
	void set_as_d_move() noexcept;


	static inline constexpr std::size_t NeededBytes{ 7 };//5 bytes for 5 det target squares, 10 bits for used cards, rest to distinguish det from fug move, which uses less space
	std::uint8_t m_data[NeededBytes];
};

bool operator==(MoveStorage l, MoveStorage r) noexcept;
bool operator!=(MoveStorage l, MoveStorage r) noexcept;
bool operator<(MoveStorage l, MoveStorage r) noexcept;
bool operator<=(MoveStorage l, MoveStorage r) noexcept;
bool operator>(MoveStorage l, MoveStorage r) noexcept;
bool operator>=(MoveStorage l, MoveStorage r) noexcept;

std::ostream& operator<<(std::ostream& os, const MoveStorage& move);

std::size_t hash(MoveStorage move) noexcept;
