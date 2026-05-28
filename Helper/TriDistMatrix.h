#pragma once
#include <vector>
#include <iosfwd>

class TriDistMatrix {
public:
	TriDistMatrix() = delete;
	TriDistMatrix(const TriDistMatrix&) = default;
	TriDistMatrix(TriDistMatrix&&) = default;
	TriDistMatrix& operator=(const TriDistMatrix&) = default;
	TriDistMatrix& operator=(TriDistMatrix&&) = default;
	~TriDistMatrix() = default;
	explicit TriDistMatrix(std::size_t dim);

	std::uint8_t get_dist(std::size_t from, std::size_t to) const;
	void set_dist(std::size_t from, std::size_t to, std::uint8_t val);

	std::vector<std::uint8_t>::iterator begin() noexcept;
	std::vector<std::uint8_t>::iterator end() noexcept;
	std::vector<std::uint8_t>::const_iterator begin() const noexcept;
	std::vector<std::uint8_t>::const_iterator end() const noexcept;
	std::size_t size() const noexcept;

	friend std::ostream& operator<<(std::ostream& os, const TriDistMatrix& graph);
	friend bool operator==(const TriDistMatrix& l, const TriDistMatrix& r);

private:
	std::size_t calc_idx(std::size_t from, std::size_t to) const;

	std::vector<std::uint8_t> m_mat;
	std::size_t m_dim = 0;
};

std::ostream& operator<<(std::ostream& os, const TriDistMatrix& mat);
bool operator==(const TriDistMatrix& l, const TriDistMatrix& r);
