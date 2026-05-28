#include "pch.h"

#include "ButterflyHistory.h"

#include <immintrin.h>

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include <algorithm>
#include <iterator>
#include <memory>
#include <new>

#include "ConditionCheck.h"
#include "Exceptions.h"
#include "Move.h"
#include "Statistic.h"
#include "intrinsic.h"


ButterflyHistory::ButterflyHistory() :
	capacity{ 64 },
	smallHashesPtr{ reinterpret_cast<unsigned char*>(internalBuffer) },
	keysPtr{ reinterpret_cast<Move*>(smallHashesPtr + 64) },
	valsPtr{ reinterpret_cast<Statistic**>(keysPtr + 64) },
	entries{ 0 },
	bufferPtr{ internalBuffer },
	internalBuffer{}
{
	check(reinterpret_cast<std::uintptr_t>(smallHashesPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(keysPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(valsPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(bufferPtr) % 64 == 0, __FILE__, __LINE__);

	std::uninitialized_fill_n(smallHashesPtr, 64, 0ui8);
	std::uninitialized_default_construct_n(keysPtr, 64);
	std::uninitialized_fill_n(valsPtr, 64, nullptr);
}

ButterflyHistory::ButterflyHistory(ButterflyHistory&& o) :
	capacity{ o.capacity },
	smallHashesPtr{ nullptr },
	keysPtr{ nullptr },
	valsPtr{ nullptr },
	entries{ o.entries },
	bufferPtr{ nullptr },
	internalBuffer{}
{
	std::copy_n(o.internalBuffer, std::size(internalBuffer), internalBuffer);
	if (o.bufferPtr == o.internalBuffer) {
		smallHashesPtr = reinterpret_cast<unsigned char*>(internalBuffer);
		keysPtr = reinterpret_cast<Move*>(smallHashesPtr + 64);
		valsPtr = reinterpret_cast<Statistic**>(keysPtr + 64);
		bufferPtr = internalBuffer;

		std::uninitialized_default_construct_n(smallHashesPtr, 64);
		std::uninitialized_default_construct_n(keysPtr, 64);
		std::uninitialized_default_construct_n(valsPtr, 64);

		o.capacity = 0;
		o.smallHashesPtr = nullptr;
		o.keysPtr = nullptr;
		o.valsPtr = nullptr;
		o.entries = 0;
		o.bufferPtr = nullptr;
		std::fill_n(o.internalBuffer, std::size(internalBuffer), std::byte{ 0 });
	} else {
		smallHashesPtr = o.smallHashesPtr;
		keysPtr = o.keysPtr;
		valsPtr = o.valsPtr;
		bufferPtr = o.bufferPtr;

		o.capacity = 0;
		o.smallHashesPtr = nullptr;
		o.keysPtr = nullptr;
		o.valsPtr = nullptr;
		o.entries = 0;
		o.bufferPtr = nullptr;
		std::fill_n(o.internalBuffer, std::size(internalBuffer), std::byte{ 0 });
	}

	check(reinterpret_cast<std::uintptr_t>(smallHashesPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(keysPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(valsPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(bufferPtr) % 64 == 0, __FILE__, __LINE__);
}

ButterflyHistory& ButterflyHistory::operator=(ButterflyHistory&& o) {
	if (this != &o) {
		if (capacity != 0) {
			for (std::size_t i{ 0 }; i < capacity; ++i) {
				if (smallHashesPtr[i] != 0) {
					std::destroy_at(valsPtr[i]);
					::operator delete(valsPtr[i], std::align_val_t{ alignof(Statistic) });
				}
			}
			std::destroy_n(smallHashesPtr, capacity);
			std::destroy_n(keysPtr, capacity);
			std::destroy_n(valsPtr, capacity);
			if (bufferPtr != internalBuffer) {
				::operator delete(static_cast<void*>(bufferPtr), capacity * (sizeof(unsigned char) + sizeof(Move) + sizeof(Move*)), std::align_val_t{ 64 });
			}
		}

		if (o.bufferPtr == o.internalBuffer) {
			capacity = o.capacity;
			smallHashesPtr = reinterpret_cast<unsigned char*>(internalBuffer);
			keysPtr = reinterpret_cast<Move*>(smallHashesPtr + 64);
			valsPtr = reinterpret_cast<Statistic**>(keysPtr + 64);
			entries = o.entries;
			bufferPtr = internalBuffer;
			std::copy_n(o.internalBuffer, std::size(internalBuffer), internalBuffer);

			std::uninitialized_default_construct_n(smallHashesPtr, 64);
			std::uninitialized_default_construct_n(keysPtr, 64);
			std::uninitialized_default_construct_n(valsPtr, 64);

			o.capacity = 0;
			o.smallHashesPtr = nullptr;
			o.keysPtr = nullptr;
			o.valsPtr = nullptr;
			o.entries = 0;
			o.bufferPtr = nullptr;
			std::fill_n(o.internalBuffer, std::size(internalBuffer), std::byte{ 0 });
		} else {
			capacity = o.capacity;
			smallHashesPtr = o.smallHashesPtr;
			keysPtr = o.keysPtr;
			valsPtr = o.valsPtr;
			entries = o.entries;
			bufferPtr = o.bufferPtr;
			std::fill_n(internalBuffer, std::size(internalBuffer), std::byte{ 0 });

			o.capacity = 0;
			o.smallHashesPtr = nullptr;
			o.keysPtr = nullptr;
			o.valsPtr = nullptr;
			o.entries = 0;
			o.bufferPtr = nullptr;
			std::fill_n(o.internalBuffer, std::size(internalBuffer), std::byte{ 0 });
		}
	}

	check(reinterpret_cast<std::uintptr_t>(smallHashesPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(keysPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(valsPtr) % 64 == 0, __FILE__, __LINE__);
	check(reinterpret_cast<std::uintptr_t>(bufferPtr) % 64 == 0, __FILE__, __LINE__);

	return *this;
}

ButterflyHistory::~ButterflyHistory() noexcept {
	if (capacity != 0) {
		for (std::size_t i{ 0 }; i < capacity; ++i) {
			if (smallHashesPtr[i] != 0) {
				std::destroy_at(valsPtr[i]);
				::operator delete(valsPtr[i], std::align_val_t{ alignof(Statistic) });
			}
		}
		std::destroy_n(smallHashesPtr, capacity);
		std::destroy_n(keysPtr, capacity);
		std::destroy_n(valsPtr, capacity);
		if (bufferPtr != internalBuffer) {
			::operator delete(static_cast<void*>(bufferPtr), capacity * (sizeof(unsigned char) + sizeof(Move) + sizeof(Move*)), std::align_val_t{ 64 });
		}
	}
}

Statistic& ButterflyHistory::lookup(Move key) {
	const std::size_t hash{ ::hash(key) };
	const std::size_t capacityGroups{ capacity / 32 };
	const std::size_t startGroupOffset{ intrinsic::hash_to_startgroup(hash, capacityGroups) };
	const unsigned char smallHash{ static_cast<unsigned char>((hash % 255) + 1) };
	const __m256i smallHashMask{ _mm256_set1_epi8(static_cast<char>(smallHash)) };
	const __m256i zeroMask{ _mm256_setzero_si256() };
	for (std::size_t group{ 0 }; group < capacityGroups; ++group) {
		const std::size_t actualGroup{ (group + startGroupOffset) % capacityGroups };
		const __m256i data{ _mm256_load_si256(reinterpret_cast<const __m256i*>(smallHashesPtr + actualGroup * 32)) };
		const __m256i zero{ _mm256_cmpeq_epi8(data, zeroMask) };
		const __m256i equal{ _mm256_cmpeq_epi8(data, smallHashMask) };
		const std::uint32_t isZero{ static_cast<std::uint32_t>(_mm256_movemask_epi8(zero)) };
		const std::uint32_t isEqual{ static_cast<std::uint32_t>(_mm256_movemask_epi8(equal)) };
		//this next part assumes if a given isZero bit is set, all higher bits are set as well
		//meaning it is strictly a set of 0s starting in the lower bits and 1s in the higher bits with one single point of change
		for (std::uint32_t entriesToCheck{ isEqual & ~isZero }; entriesToCheck != 0; entriesToCheck = intrinsic::reset_lowest_set_bit(entriesToCheck)) {
			const std::size_t overallOffset{ static_cast<std::size_t>(actualGroup * 32 + intrinsic::trailing_zero_count(entriesToCheck)) };
			if (keysPtr[overallOffset] == key) {
				return *valsPtr[overallOffset];
			}
		}
		//if any zeros were in the group we do not go to the next group
		if (isZero != 0) {
			const std::size_t insertOffset{ static_cast<std::size_t>(actualGroup * 32 + intrinsic::trailing_zero_count(isZero)) };
			smallHashesPtr[insertOffset] = smallHash;
			keysPtr[insertOffset] = key;
			Statistic*& retPtr{ valsPtr[insertOffset] };
			retPtr = static_cast<Statistic*>(::operator new(sizeof(Statistic), std::align_val_t{ alignof(Statistic) }));
			std::construct_at(retPtr);
			Statistic& result{ *retPtr };
			++entries;
			if (entries >= (capacity - (capacity >> 2))) {
				grow();
			}
			return result;
		}
	}
	Exceptions::logic_error();
}

Statistic* ButterflyHistory::clookup(Move key) const noexcept {
	const std::size_t hash{ ::hash(key) };
	const std::size_t capacityGroups{ capacity / 32 };
	const std::size_t startGroupOffset{ intrinsic::hash_to_startgroup(hash, capacityGroups) };
	const unsigned char smallHash{ static_cast<unsigned char>((hash % 255) + 1) };
	const __m256i smallHashMask{ _mm256_set1_epi8(static_cast<char>(smallHash)) };
	const __m256i zeroMask{ _mm256_setzero_si256() };

	//inline looking into first group to skip loop setup instructions
	{
		const std::size_t actualGroup{ startGroupOffset };
		const __m256i data{ _mm256_load_si256(reinterpret_cast<const __m256i*>(smallHashesPtr + actualGroup * 32)) };
		const __m256i zero{ _mm256_cmpeq_epi8(data, zeroMask) };
		const __m256i equal{ _mm256_cmpeq_epi8(data, smallHashMask) };
		const std::uint32_t isZero{ static_cast<std::uint32_t>(_mm256_movemask_epi8(zero)) };
		const std::uint32_t isEqual{ static_cast<std::uint32_t>(_mm256_movemask_epi8(equal)) };
		//this next part assumes if a given isZero bit is set, all higher bits are set as well
		//meaning it is strictly a set of 0s starting in the lower bits and 1s in the higher bits with one single point of change
		for (std::uint32_t entriesToCheck{ isEqual & ~isZero }; entriesToCheck != 0; entriesToCheck = intrinsic::reset_lowest_set_bit(entriesToCheck)) {
			const std::size_t overallOffset{ static_cast<std::size_t>(actualGroup * 32 + intrinsic::trailing_zero_count(entriesToCheck)) };
			if (keysPtr[overallOffset] == key) {
				return valsPtr[overallOffset];
			}
		}
		//if any zeros were in the group we do not go to the next group
		if (isZero != 0) {
			return nullptr;
		}
	}

	//loop over all other groups
	for (std::size_t group{ 1 }; group < capacityGroups; ++group) {
		const std::size_t actualGroup{ (group + startGroupOffset) & (capacityGroups - 1) };//use & instead of % here, capacityGroups is always power of 2
		const __m256i data{ _mm256_load_si256(reinterpret_cast<const __m256i*>(smallHashesPtr + actualGroup * 32)) };
		const __m256i zero{ _mm256_cmpeq_epi8(data, zeroMask) };
		const __m256i equal{ _mm256_cmpeq_epi8(data, smallHashMask) };
		const std::uint32_t isZero{ static_cast<std::uint32_t>(_mm256_movemask_epi8(zero)) };
		const std::uint32_t isEqual{ static_cast<std::uint32_t>(_mm256_movemask_epi8(equal)) };
		//this next part assumes if a given isZero bit is set, all higher bits are set as well
		//meaning it is strictly a set of 0s starting in the lower bits and 1s in the higher bits with one single point of change
		for (std::uint32_t entriesToCheck{ isEqual & ~isZero }; entriesToCheck != 0; entriesToCheck = intrinsic::reset_lowest_set_bit(entriesToCheck)) {
			const std::size_t overallOffset{ static_cast<std::size_t>(actualGroup * 32 + intrinsic::trailing_zero_count(entriesToCheck)) };
			if (keysPtr[overallOffset] == key) {
				return valsPtr[overallOffset];
			}
		}
		//if any zeros were in the group we do not go to the next group
		if (isZero != 0) {
			return nullptr;
		}
	}

	return nullptr;
}

void ButterflyHistory::clear() noexcept {
	if (capacity != 0) {
		for (std::size_t i{ 0 }; i < capacity; ++i) {
			if (smallHashesPtr[i] != 0) {
				std::destroy_at(valsPtr[i]);
				::operator delete(valsPtr[i], std::align_val_t{ alignof(Statistic) });
			}
		}
		std::destroy_n(smallHashesPtr, capacity);
		std::destroy_n(keysPtr, capacity);
		std::destroy_n(valsPtr, capacity);
		if (bufferPtr != internalBuffer) {
			::operator delete(static_cast<void*>(bufferPtr), capacity * (sizeof(unsigned char) + sizeof(Move) + sizeof(Move*)), std::align_val_t{ 64 });
		}
	}

	capacity = 64;
	smallHashesPtr = reinterpret_cast<unsigned char*>(internalBuffer);
	keysPtr = reinterpret_cast<Move*>(smallHashesPtr + 64);
	valsPtr = reinterpret_cast<Statistic**>(keysPtr + 64);
	entries = 0;
	bufferPtr = internalBuffer;
	std::fill_n(internalBuffer, std::size(internalBuffer), std::byte{ 0 });

	std::uninitialized_fill_n(smallHashesPtr, 64, 0ui8);
	std::uninitialized_default_construct_n(keysPtr, 64);
	std::uninitialized_fill_n(valsPtr, 64, nullptr);
}

void ButterflyHistory::grow() {
	const std::size_t oldCapacity{ capacity };
	const unsigned char* const oldSmallHashesPtr{ smallHashesPtr };
	const Move* const oldKeysPtr{ keysPtr };
	Statistic** const oldValsPtr{ valsPtr };
	std::byte* oldBufferPtr{ bufferPtr };

	const std::size_t newCapacity{ oldCapacity * 2 };
	std::byte* const newBufferPointer{ static_cast<std::byte*>(::operator new(newCapacity * (sizeof(unsigned char) + sizeof(Move) + sizeof(Statistic*)), std::align_val_t{64})) };
	std::memset(newBufferPointer, 0, newCapacity * (sizeof(unsigned char) + sizeof(Move) + sizeof(Statistic*)));
	unsigned char* const newSmallHashesPtr{ reinterpret_cast<unsigned char*>(newBufferPointer) };
	Move* const newKeysPtr{ reinterpret_cast<Move*>(newSmallHashesPtr + newCapacity) };
	Statistic** const newValsPtr{ reinterpret_cast<Statistic**>(newKeysPtr + newCapacity) };

	std::uninitialized_fill_n(newSmallHashesPtr, newCapacity, 0ui8);
	std::uninitialized_default_construct_n(newKeysPtr, newCapacity);
	std::uninitialized_fill_n(newValsPtr, newCapacity, nullptr);

	const std::size_t oldCapacityGroups{ oldCapacity / 32 };
	const std::size_t newCapacityGroups{ oldCapacityGroups * 2 };
	for (std::size_t oldGroup{ 0 }; oldGroup < oldCapacityGroups; ++oldGroup) {
		for (std::size_t oldOffset{ 0 }; oldOffset < 32; ++oldOffset) {
			const std::size_t oldIndex{ oldGroup * 32 + oldOffset };
			const unsigned char oldSmallHash{ oldSmallHashesPtr[oldIndex] };
			if (oldSmallHash == 0) {
				break;
			}
			const Move key{ oldKeysPtr[oldIndex] };
			const std::size_t hash{ ::hash(key) };
			const std::size_t newStartGroupOffset{ intrinsic::hash_to_startgroup(hash, newCapacityGroups) };
			for (std::size_t newGroupBase{ 0 }; newGroupBase < newCapacityGroups; ++newGroupBase) {
				const std::size_t newGroup{ (newGroupBase + newStartGroupOffset) % newCapacityGroups };
				for (std::size_t newOffset{ 0 }; newOffset < 32; ++newOffset) {
					const std::size_t newIndex{ newGroup * 32 + newOffset };
					if (newSmallHashesPtr[newIndex] == 0) {
						//found new location
						newSmallHashesPtr[newIndex] = oldSmallHash;
						newKeysPtr[newIndex] = key;
						newValsPtr[newIndex] = oldValsPtr[oldIndex];
						goto placeFound;
					}
					//even if the value in newSmallHash is identical to current small hash it cannot be identical to current key
					//so i skip checking for an equal key here, the old map should have made sure they do not compare equal
				}
			}
			//no place found in bigger map???
			Exceptions::logic_error();
		placeFound:;
			//we did find a place for the current item, go to next one
		}
	}
	//all items moved over! yay!

	std::destroy_n(oldSmallHashesPtr, oldCapacity);
	std::destroy_n(oldKeysPtr, oldCapacity);
	std::destroy_n(oldValsPtr, oldCapacity);
	if (oldBufferPtr != internalBuffer) {
		::operator delete(static_cast<void*>(bufferPtr), oldCapacity * (sizeof(unsigned char) + sizeof(Move) + sizeof(Move*)), std::align_val_t{ 64 });
	}
	capacity = newCapacity;
	smallHashesPtr = newSmallHashesPtr;
	keysPtr = newKeysPtr;
	valsPtr = newValsPtr;
	bufferPtr = newBufferPointer;
}
