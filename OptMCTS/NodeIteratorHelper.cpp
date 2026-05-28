#include "pch.h"
#include "NodeIteratorHelper.h"

#include <vector>

#include "SearchTree.h"


NodeIterator::NodeIterator(SearchTree& st, std::size_t index, const std::vector<std::size_t>& childIndices, const std::vector<bool>& childExists)
	: st{ &st }, index{ index }, childIndices{ &childIndices }, childExists{ &childExists }
{}

float NodeIterator::operator*() const {
	if (not childExists->at(index)) {
		return 1.5f;
	}
	/*if (std::find(childIndices->begin(), childIndices->begin() + index, childIndices->at(index)) != childIndices->begin() + index) {
		return 0;
	}*/
	const float chooseScore{ st->node_at(childIndices->at(index)).get_choose_score() };
	//const float chooseScore{ st->node_at(childIndices->at(index)).get_upper_bound() };
	return chooseScore;
}

NodeIterator& NodeIterator::operator++() noexcept {
	++index;
	return *this;
}

NodeIterator& NodeIterator::operator+=(std::ptrdiff_t off) noexcept {
	index += off;
	return *this;
}

NodeIteratorHelper::NodeIteratorHelper(SearchTree& st, std::size_t myIndex, const std::vector<std::size_t>& childIndices, const std::vector<bool>& childExists)
	: st{ st }, myIndex{ myIndex }, childIndices{ childIndices }, childExists{ childExists }
{}

NodeIterator NodeIteratorHelper::begin() {
	return { st, 0, childIndices, childExists };
}

NodeIterator NodeIteratorHelper::end() {
	return { st, childIndices.size(), childIndices, childExists };
}

bool operator==(const NodeIterator& l, const NodeIterator& r) noexcept {
	return l.index == r.index;
}

bool operator!=(const NodeIterator& l, const NodeIterator& r) noexcept {
	return not (l == r);
}

std::ptrdiff_t operator-(const NodeIterator& l, const NodeIterator& r) noexcept {
	return l.index - r.index;
}
