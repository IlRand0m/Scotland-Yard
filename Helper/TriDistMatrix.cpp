#include "pch.h"
#include "TriDistMatrix.h"

#include <iomanip>
#include <sstream>

TriDistMatrix::TriDistMatrix(std::size_t dim) : m_mat(((dim - 1)* dim) / 2), m_dim{ dim } {}

std::uint8_t TriDistMatrix::get_dist(std::size_t from, std::size_t to) const {
	if (from == to) {
		throw std::exception{ "from and to were same value" };
	}
	if (!(from < m_dim - 1) || !(to < m_dim) || !(0 < to)) {
		throw std::exception{ "access out of bounds" };
	}
	if (!(from < to)) {
		return get_dist(to, from);
	}
	const std::size_t idx{ calc_idx(from, to) };
	return m_mat.at(idx);
}

void TriDistMatrix::set_dist(std::size_t from, std::size_t to, std::uint8_t val) {
	if (from == to) {
		throw std::exception{ "from and to were same value" };
	}
	if (!(from < m_dim - 1) || !(to < m_dim) || !(0 < to)) {
		throw std::exception{ "access out of bounds" };
	}
	if (!(from < to)) {
		set_dist(to, from, val);
		return;
	}
	const std::size_t idx{ calc_idx(from, to) };
	m_mat.at(idx) = val;
}

std::vector<std::uint8_t>::iterator TriDistMatrix::begin() noexcept {
	return m_mat.begin();
}

std::vector<std::uint8_t>::iterator TriDistMatrix::end() noexcept {
	return m_mat.end();
}

std::vector<std::uint8_t>::const_iterator TriDistMatrix::begin() const noexcept {
	return m_mat.begin();
}

std::vector<std::uint8_t>::const_iterator TriDistMatrix::end() const noexcept {
	return m_mat.end();
}

std::size_t TriDistMatrix::size() const noexcept {
	return m_mat.size();
}

std::size_t TriDistMatrix::calc_idx(std::size_t from, std::size_t to) const {
	std::size_t result{ 0 };
	std::size_t entriesPerCurrentRow{ m_dim - 1 };
	to -= 1;
	while (from != 0) {
		result += entriesPerCurrentRow;
		from -= 1;
		entriesPerCurrentRow -= 1;
		to -= 1;
	}
	result += to;
	return result;
}

std::ostream& operator<<(std::ostream& os, const TriDistMatrix& mat) {
	std::stringstream ss{};
	ss << "{\n\t";
	for (std::size_t row{ 0 }; row < mat.m_dim - 2; ++row) {
		for (std::size_t col{ 1 }; col < mat.m_dim - 1; ++col) {
			if (col <= row) {
				ss << "     ";
			} else {
				ss << "0x" << std::setw(2) << std::setfill('0') << std::hex << +mat.get_dist(row, col) << ",";
			}
		}
		ss << "0x" << std::setw(2) << std::setfill('0') << std::hex << +mat.get_dist(row, mat.m_dim - 1) << ",\n\t";
	}
	for (std::size_t col{ 1 }; col < mat.m_dim - 1; ++col) {
		if (col <= mat.m_dim - 1) {
			ss << "     ";
		} else {
			ss << "0x" << std::setw(2) << std::setfill('0') << std::hex << +mat.get_dist(mat.m_dim - 2, col) << ",";
		}
	}
	ss << "0x" << std::setw(2) << std::setfill('0') << std::hex << +mat.get_dist(mat.m_dim - 2, mat.m_dim - 1) << "\n}";
	os << ss.rdbuf();
	return os;
}

bool operator==(const TriDistMatrix& l, const TriDistMatrix& r) {
	return l.m_dim == r.m_dim && l.m_mat == r.m_mat;
}
