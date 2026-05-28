#pragma once
#include <cstddef>
#include "Move.h"

class Statistic;

class ButterflyHistory {
public:
	ButterflyHistory();
	ButterflyHistory(const ButterflyHistory&) = delete;
	ButterflyHistory(ButterflyHistory&& o);
	ButterflyHistory& operator=(const ButterflyHistory&) = delete;
	ButterflyHistory& operator=(ButterflyHistory&& o);
	~ButterflyHistory() noexcept;

	Statistic& lookup(Move key);
	Statistic* clookup(Move key) const noexcept;
	void clear() noexcept;

private:
	void grow();

	/// <summary>
	/// when looking up data we do the following steps:
	///		calculate hash
	///		calculate start offset from capacity
	///		calculate short hash
	///		linear probe from start offset
	///			check if stored short hash is equal to current short hash
	///			if true, check if big hash is also equal	for Move, a hash has equally many bytes as the Move itself, so skip big hashes completely
	///			if true, check if key is also equal
	///			if true, return value
	///			|
	///			if any are not:
	///			if entry is empty key will not be in map
	///				place new element here if doing inserting lookup
	///			otherwise, go to next short hash
	///		return element not found
	/// note that the map will never be completely full (if everything goes right)
	/// so we will find an empty element in all cases instead of looping forever
	/// </summary>

	std::size_t capacity;
	unsigned char* smallHashesPtr;
	Move* keysPtr;
	Statistic** valsPtr;
	std::size_t entries;
	std::byte* bufferPtr;
#pragma warning(suppress: 4324)	//structure was padded due to alignment specifier
	alignas(64) std::byte internalBuffer[64 * (sizeof(unsigned char) + sizeof(Move) + sizeof(Statistic*))];
};
