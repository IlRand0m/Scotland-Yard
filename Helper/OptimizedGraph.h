#pragma once
#include <vector>
#include <iosfwd>

#include "BasicGraph.h"

class OptimizedGraph;

class OptGraphConnsObj {
public:
	OptGraphConnsObj() = delete;
	OptGraphConnsObj(const OptGraphConnsObj&) = default;
	OptGraphConnsObj(OptGraphConnsObj&&) = default;
	OptGraphConnsObj& operator=(const OptGraphConnsObj&) = delete;
	OptGraphConnsObj& operator=(OptGraphConnsObj&&) = delete;
	~OptGraphConnsObj() = default;

	OptGraphConnsObj(std::uint16_t nbeg, std::uint16_t nend, const OptimizedGraph& gr) noexcept;

	std::uint16_t size() const noexcept;

	std::vector<std::uint8_t>::const_iterator begin() const noexcept;
	std::vector<std::uint8_t>::const_iterator end() const noexcept;

	friend class OptimizedGraph;

private:
	std::uint16_t m_beg = 0;
	std::uint16_t m_end = 0;
	const OptimizedGraph& m_gr;
};

class OptimizedGraph {
public:
	OptimizedGraph() = delete;
	OptimizedGraph(const OptimizedGraph&) = default;
	OptimizedGraph(OptimizedGraph&&) = default;
	OptimizedGraph& operator=(const OptimizedGraph&) = default;
	OptimizedGraph& operator=(OptimizedGraph&&) = default;
	~OptimizedGraph() = default;

	explicit OptimizedGraph(const BasicGraph& bGraph);

	std::size_t amount_nodes() const noexcept;

	OptGraphConnsObj conns(std::uint8_t from, std::uint8_t card) const;

	friend std::ostream& operator<<(std::ostream& os, const OptimizedGraph& graph);

private:
	friend class OptGraphConnsObj;

	std::vector<std::uint16_t> m_idxs;
	std::vector<std::uint8_t> m_toIdxs;
};

std::ostream& operator<<(std::ostream& os, const OptimizedGraph& graph);
