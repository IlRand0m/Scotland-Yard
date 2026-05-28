#pragma once
#include <list>
#include <vector>

class BasicGraph {
public:
	BasicGraph() noexcept(false);
	BasicGraph(const BasicGraph&) = default;
	BasicGraph(BasicGraph&&) = default;
	BasicGraph& operator=(const BasicGraph&) = default;
	BasicGraph& operator=(BasicGraph&&) = default;
	~BasicGraph() = default;

	std::size_t amount_nodes() const noexcept;
	std::size_t amount_edges() const noexcept;
	const std::list<std::uint8_t>& conns(std::uint8_t fromIdx, std::uint8_t cardType) const;

private:
	void check_consistency() const;

	std::vector<std::list<std::uint8_t>> m_taxList;
	std::vector<std::list<std::uint8_t>> m_busList;
	std::vector<std::list<std::uint8_t>> m_undList;
	std::vector<std::list<std::uint8_t>> m_blaList;
};
