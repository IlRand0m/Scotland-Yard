#include "pch.h"
#include "PSQT.h"

#include <array>
#include <filesystem>
#include <fstream>
#include "OptimizedGraph.h"


std::array<std::uint64_t, 32238> psqt_fug_arr{};
std::array<std::uint64_t, 1592> psqt_det_arr{};

std::uint64_t connections(const OptimizedGraph& g, unsigned pos, unsigned tax, unsigned bus, unsigned und, unsigned bla = 0, bool dou = false) {
	std::uint64_t result{ 0 };
	if (tax != 0) {
		result += g.conns(static_cast<std::uint8_t>(pos), 0).size();
	}
	if (bus != 0) {
		result += g.conns(static_cast<std::uint8_t>(pos), 1).size();
	}
	if (und != 0) {
		result += g.conns(static_cast<std::uint8_t>(pos), 2).size();
	}
	if (bla != 0) {
		result += g.conns(static_cast<std::uint8_t>(pos), 3).size();
	}
	if (dou) {
		if (tax != 0) {
			--tax;
			for (const auto to : g.conns(static_cast<std::uint8_t>(pos), 0)) {
				if (tax != 0) {
					result += g.conns(to, 0).size();
				}
				if (bus != 0) {
					result += g.conns(to, 1).size();
				}
				if (und != 0) {
					result += g.conns(to, 2).size();
				}
				if (bla != 0) {
					result += g.conns(to, 3).size();
				}
			}
			++tax;
		}
		if (bus != 0) {
			--bus;
			for (const auto to : g.conns(static_cast<std::uint8_t>(pos), 1)) {
				if (tax != 0) {
					result += g.conns(to, 0).size();
				}
				if (bus != 0) {
					result += g.conns(to, 1).size();
				}
				if (und != 0) {
					result += g.conns(to, 2).size();
				}
				if (bla != 0) {
					result += g.conns(to, 3).size();
				}
			}
			++bus;
		}
		if (und != 0) {
			--und;
			for (const auto to : g.conns(static_cast<std::uint8_t>(pos), 2)) {
				if (tax != 0) {
					result += g.conns(to, 0).size();
				}
				if (bus != 0) {
					result += g.conns(to, 1).size();
				}
				if (und != 0) {
					result += g.conns(to, 2).size();
				}
				if (bla != 0) {
					result += g.conns(to, 3).size();
				}
			}
			++und;
		}
		if (bla != 0) {
			--bla;
			for (const auto to : g.conns(static_cast<std::uint8_t>(pos), 3)) {
				if (tax != 0) {
					result += g.conns(to, 0).size();
				}
				if (bus != 0) {
					result += g.conns(to, 1).size();
				}
				if (und != 0) {
					result += g.conns(to, 2).size();
				}
				if (bla != 0) {
					result += g.conns(to, 3).size();
				}
			}
			++bla;
		}
	}
	return result;
}

void print_fug(const OptimizedGraph& g) {
	std::ofstream o{ std::filesystem::path{ "psqtFug.txt" } };
	std::uint64_t maximumValue{ 0 };
	for (unsigned dou{ 0 }; dou < 2; ++dou) {
		for (unsigned bla{ 0 }; bla < 3; ++bla) {
			for (unsigned und{ 0 }; und < 3; ++und) {
				for (unsigned bus{ 0 }; bus < 3; ++bus) {
					for (unsigned tax{ 0 }; tax < 3; ++tax) {
						for (unsigned pos{ 0 }; pos < 199; ++pos) {
							const std::uint64_t idx{ dou + 2ui64 * bla + 6ui64 * und + 18ui64 * bus + 54ui64 * tax + 162ui64 * pos };
							const std::uint64_t val{ connections(g, pos, tax, bus, und, bla, dou > 0) };
							if (val > maximumValue) {
								maximumValue = val;
							}
							psqt_fug_arr[static_cast<std::size_t>(idx)] = val;
						}
					}
				}
			}
		}
	}
	o << "std::array<";
	if (maximumValue <= std::numeric_limits<std::uint8_t>::max()) {
		o << "std::uint8_t";
	} else if (maximumValue <= std::numeric_limits<std::uint16_t>::max()) {
		o << "std::uint16_t";
	} else if (maximumValue <= std::numeric_limits<std::uint32_t>::max()) {
		o << "std::uint32_t";
	} else {
		o << "std::uint64_t";
	}
	o << ", " << psqt_fug_arr.size() << "> psqt_fug_arr = {\n\t";
	for (unsigned i{ 0 }; i < ((psqt_fug_arr.size() / 1000) + 1); ++i) {
		for (unsigned j{ 0 }; j < std::min((psqt_fug_arr.size() - i * 1000ui64), 1000ui64); ++j) {
			o << psqt_fug_arr[i * 1000ui64 + j] << ',';
		}
		if (i == psqt_fug_arr.size() / 1000) {
			o << '\n';
		} else {
			o << "\n\t";
		}
	}
	o << "};";
}

void print_det(const OptimizedGraph& g) {
	std::ofstream o{ std::filesystem::path{ "psqtDet.txt" } };
	std::uint64_t maximumValue{ 0 };
	for (unsigned und{ 0 }; und < 2; ++und) {
		for (unsigned bus{ 0 }; bus < 2; ++bus) {
			for (unsigned tax{ 0 }; tax < 2; ++tax) {
				for (unsigned pos{ 0 }; pos < 199; ++pos) {
					const std::uint64_t idx{ und + 2ui64 * bus + 4ui64 * tax + 8ui64 * pos };
					const std::uint64_t val{ connections(g, pos, tax, bus, und) };
					if (val > maximumValue) {
						maximumValue = val;
					}
					psqt_det_arr[static_cast<std::size_t>(idx)] = val;
				}
			}
		}
	}
	o << "std::array<";
	if (maximumValue <= std::numeric_limits<std::uint8_t>::max()) {
		o << "std::uint8_t";
	} else if (maximumValue <= std::numeric_limits<std::uint16_t>::max()) {
		o << "std::uint16_t";
	} else if (maximumValue <= std::numeric_limits<std::uint32_t>::max()) {
		o << "std::uint32_t";
	} else {
		o << "std::uint64_t";
	}
	o << ", " << psqt_det_arr.size() << "> psqt_det_arr = {\n\t";
	for (unsigned i{ 0 }; i < ((psqt_det_arr.size() / 100) + 1); ++i) {
		for (unsigned j{ 0 }; j < std::min((psqt_det_arr.size() - i * 100ui64), 100ui64); ++j) {
			o << psqt_det_arr[i * 100ui64 + j] << ',';
		}
		if (i == psqt_det_arr.size() / 100) {
			o << '\n';
		} else {
			o << "\n\t";
		}
	}
	o << "};";
}

void PSQT::print_psqt() {
	const BasicGraph bGraph{};
	const OptimizedGraph oGraph{ bGraph };
	print_fug(oGraph);
	print_det(oGraph);
}
