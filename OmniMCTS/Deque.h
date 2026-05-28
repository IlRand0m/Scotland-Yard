#pragma once
#include <memory>
#include <utility>
#include <vector>

#include "Exceptions.h"


template <class T>
class alignas(4096) DequeBlock {
private:
	static inline constexpr int SizeBytesWanted = 1024 * 1024 * 4;//4 MB

public:
	static inline constexpr int SizeElems = SizeBytesWanted / sizeof(T);

	DequeBlock() noexcept = default;
	DequeBlock(const DequeBlock&) = delete;
	DequeBlock(DequeBlock&&) = delete;
	DequeBlock& operator=(const DequeBlock&) = delete;
	DequeBlock& operator=(DequeBlock&&) = delete;
	~DequeBlock() noexcept = default;

	T* get(int i) noexcept {
		T* arr{ reinterpret_cast<T*>(buffer) };
		return arr + i;
	}

	const T* get(int i) const noexcept {
		const T* arr{ reinterpret_cast<const T*>(buffer) };
		return arr + i;
	}

private:
	static inline constexpr int SizeBytesActual = SizeElems * sizeof(T);
	unsigned char buffer[SizeBytesActual];
#pragma warning (suppress: 4324)	//structure was padded due to alignment specifier
};

template <class T>
class DequeBlockHolder {
public:
	DequeBlockHolder()
		: block{ std::make_unique<DequeBlock<T>>() }, usedElems{ 0 } {}
	DequeBlockHolder(const DequeBlockHolder&) = delete;
	DequeBlockHolder(DequeBlockHolder&&) noexcept = default;//does not actually move
	DequeBlockHolder& operator=(const DequeBlockHolder&) = delete;
	DequeBlockHolder& operator=(DequeBlockHolder&&) noexcept = default;//does not actually move
	~DequeBlockHolder() noexcept {
		if (block) {
			for (int elem{ usedElems - 1 }; elem >= 0; --elem) {
				std::destroy_at(block->get(elem));
			}
		}
	}

	T& front() noexcept {
		return *block->get(0);
	}

	const T& front() const noexcept {
		return *block->get(0);
	}

	T& at(std::size_t i) {
		if (std::cmp_greater_equal(i, usedElems)) {
			Exceptions::logic_error();
		}
		return *block->get(static_cast<int>(i));
	}

	const T& at(std::size_t i) const {
		if (std::cmp_greater_equal(i, usedElems)) {
			Exceptions::logic_error();
		}
		return *block->get(static_cast<int>(i));
	}

	bool isFull() const noexcept {
		return usedElems == DequeBlock<T>::SizeElems;
	}

	template <class... Args>
	T& emplace_back(Args&&... args) {
		return *std::construct_at(block->get(usedElems++), std::forward<Args>(args)...);
	}

	std::size_t used() const noexcept {
		return usedElems;
	}

private:
	std::unique_ptr<DequeBlock<T>> block;
	int usedElems;
};

template <class T>
class Deque {
public:
	Deque() = default;
	Deque(const Deque&) = delete;
	Deque(Deque&&) = delete;
	Deque& operator=(const Deque&) = delete;
	Deque& operator=(Deque&&) = delete;
	~Deque() noexcept = default;

	T& front() noexcept {
		return data.front().front();
	}

	const T& front() const noexcept {
		return data.front().front();
	}

	T& at(std::size_t i) {
		const std::size_t bucket{ i / DequeBlock<T>::SizeElems };
		const std::size_t offset{ i % DequeBlock<T>::SizeElems };
		DequeBlockHolder<T>& buck{ data.at(bucket) };
		return buck.at(offset);
	}

	const T& at(std::size_t i) const {
		const std::size_t bucket{ i / DequeBlock<T>::SizeElems };
		const std::size_t offset{ i % DequeBlock<T>::SizeElems };
		const DequeBlockHolder<T>& buck{ data.at(bucket) };
		return buck.at(offset);
	}

	template <class... Args>
	T& emplace_back(Args&&... args) {
		if (data.empty()) {
			return data.emplace_back().emplace_back(std::forward<Args>(args)...);
		}
		DequeBlockHolder<T>* bucket{ &data.back() };
		if (bucket->isFull()) {
			bucket = &data.emplace_back();
		}
		return bucket->emplace_back(std::forward<Args>(args)...);
	}

	std::size_t size() const noexcept {
		std::size_t sum{ 0 };
		for (const DequeBlockHolder<T>& holder : data) {
			sum += holder.used();
		}
		return sum;
	}

private:
	std::vector<DequeBlockHolder<T>> data;
};
