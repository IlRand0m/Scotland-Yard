#include "pch.h"
#include "OptimizedGraph.h"

#include <ostream>

#include "util.h"

OptimizedGraph::OptimizedGraph(const BasicGraph& bGraph) {
	const std::size_t neededNodes{ bGraph.amount_nodes() };
	const std::size_t neededEdges{ bGraph.amount_edges() };
	m_idxs.resize(neededNodes * 4 - 1);
	m_toIdxs.resize(neededEdges);
	std::uint16_t currentIdx{ 0 };
	for (std::uint8_t fromIdx{ 0 }; fromIdx < neededNodes; ++fromIdx) {
		if (currentIdx != 0) {
			m_idxs.at(std::size_t{ fromIdx } *4 - 1) = currentIdx;
		}
		for (const std::uint8_t toIdx : bGraph.conns(fromIdx, 0)) {
			m_toIdxs.at(currentIdx++) = toIdx;
		}
		m_idxs.at(std::size_t{ fromIdx } *4) = currentIdx;
		for (const std::uint8_t toIdx : bGraph.conns(fromIdx, 1)) {
			m_toIdxs.at(currentIdx++) = toIdx;
		}
		m_idxs.at(std::size_t{ fromIdx } *4 + 1) = currentIdx;
		for (const std::uint8_t toIdx : bGraph.conns(fromIdx, 2)) {
			m_toIdxs.at(currentIdx++) = toIdx;
		}
		m_idxs.at(std::size_t{ fromIdx } *4 + 2) = currentIdx;
		for (const std::uint8_t toIdx : bGraph.conns(fromIdx, 3)) {
			m_toIdxs.at(currentIdx++) = toIdx;
		}
	}
}

std::size_t OptimizedGraph::amount_nodes() const noexcept {
	return (m_idxs.size() + 1) / 4;
}

OptGraphConnsObj OptimizedGraph::conns(std::uint8_t from, std::uint8_t card) const {
	if (from == 0 && card == 0) {
		return OptGraphConnsObj{ 0, m_idxs.front(), *this };
	}
	if (from == amount_nodes() - 1 && card == 3) {
		return OptGraphConnsObj{ m_idxs.back(), util::narrow<std::uint16_t>(m_toIdxs.size()), *this };
	}
	const auto first{ from * 4 - 1 + card };
	return OptGraphConnsObj{ m_idxs.at(first), m_idxs.at(first + 1), *this };
}

std::ostream& operator<<(std::ostream& os, const OptimizedGraph& graph) {
	os << "constexpr std::array<std::uint16_t, " << graph.m_idxs.size() << "> Idxs = {\n\t{\n\t\t\\*implicit 0,*\\ ";
	for (std::size_t i{ 0 }; i < graph.m_idxs.size() - 1; ++i) {
		os << graph.m_idxs.at(i) << ", ";
		if (((i - 2) % 4) == 0) {
			os << "\n\t\t";
		}
	}
	os << graph.m_idxs.back() << "\n\t\t\\*implicit " << graph.m_toIdxs.size() << "*\\\n";
	os << "\t}\n};\n\nconstexpr std::array<std::uint8_t, " << graph.m_toIdxs.size() << "> Tos = {\n\t{\n\t\t";
	for (std::size_t i{ 0 }; i < graph.m_toIdxs.size() - 1; ++i) {
		const int to{ +graph.m_toIdxs.at(i) };
		os << to << ',';
		if (to < 100) {
			os << '\t';
		}
		if (((i + 1) % 10) == 0) {
			os << "\n\t\t";
		}
	}
	os << +graph.m_toIdxs.back() << "\n\t}\n};";
	return os;
}

OptGraphConnsObj::OptGraphConnsObj(std::uint16_t nbeg, std::uint16_t nend, const OptimizedGraph& gr) noexcept : m_beg{ nbeg }, m_end{ nend }, m_gr{ gr } {}

std::uint16_t OptGraphConnsObj::size() const noexcept {
	return m_end - m_beg;
}

std::vector<std::uint8_t>::const_iterator OptGraphConnsObj::begin() const noexcept {
	return m_gr.m_toIdxs.begin() + m_beg;
}

std::vector<std::uint8_t>::const_iterator OptGraphConnsObj::end() const noexcept {
	return m_gr.m_toIdxs.begin() + m_end;
}
