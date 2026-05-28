#pragma once
#include <cstdint>

#include <iterator>
#include <vector>


class SearchTree;


class NodeIterator {
public:
	using iterator_category = std::random_access_iterator_tag;
	using value_type = float;
	using difference_type = std::ptrdiff_t;
	using pointer = void;
	using reference = void;

	NodeIterator(SearchTree& st, std::size_t index, const std::vector<std::size_t>& childIndices, const std::vector<bool>& childExists);

	float operator*() const;
	NodeIterator& operator++() noexcept;
	NodeIterator& operator+=(std::ptrdiff_t off) noexcept;
	friend bool operator==(const NodeIterator& l, const NodeIterator& r) noexcept;
	friend bool operator!=(const NodeIterator& l, const NodeIterator& r) noexcept;
	friend std::ptrdiff_t operator -(const NodeIterator& l, const NodeIterator& r) noexcept;

private:
	SearchTree* st = nullptr;
	std::size_t index;
	const std::vector<std::size_t>* childIndices = nullptr;
	const std::vector<bool>* childExists = nullptr;
};

class NodeIteratorHelper {
public:
	NodeIteratorHelper(SearchTree& st, std::size_t myIndex, const std::vector<std::size_t>& childIndices, const std::vector<bool>& childExists);

	NodeIterator begin();
	NodeIterator end();

private:
	SearchTree& st;
	std::size_t myIndex;
	const std::vector<std::size_t>& childIndices;
	const std::vector<bool>& childExists;
};
