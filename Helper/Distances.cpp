#include "pch.h"

#include "Distances.h"

#include <cstdint>
#include <cstdlib>

#include <algorithm>
#include <exception>
#include <iomanip>
#include <ios>
#include <map>
#include <memory>
#include <ostream>
#include <queue>
#include <utility>
#include <vector>

#include "OptimizedGraph.h"
#include "TriDistMatrix.h"


namespace Dists {
	namespace {
		struct Cost {
		public:
			constexpr Cost(std::uint8_t a, std::uint8_t b, std::uint8_t c, std::uint8_t d) noexcept : dist{ a }, tax{ b }, bus{ c }, und{ d } {}

			bool dominates(const Cost& o) const noexcept;

			std::uint8_t dist = 255;
			std::uint8_t tax = 255;
			std::uint8_t bus = 255;
			std::uint8_t und = 255;
		};

		std::uint8_t get_min_dist_of_list(const std::vector<Cost>& costs) {
			if (costs.empty()) {
				return 255;
			}
			return std::ranges::min_element(costs, [] (const Cost& l, const Cost& r) { return l.dist < r.dist; })->dist;
		}

		bool none_dominate(const std::vector<Cost>& costs, const Cost& cost) {
			return costs.empty() || std::ranges::none_of(costs, [&] (const Cost& lCost) noexcept { return lCost.dominates(cost); });
		}

		void remove_dominated(std::vector<Cost>& costs, const Cost& cost) {
			const auto iter{ std::remove_if(costs.begin(), costs.end(), [&] (const Cost& lCost) noexcept { return cost.dominates(lCost); }) };
			costs.erase(iter, costs.end());
		}

		class FullCostMatrix {
		public:
			FullCostMatrix() = delete;
			FullCostMatrix(const FullCostMatrix&) = default;
			FullCostMatrix(FullCostMatrix&&) = default;
			FullCostMatrix& operator=(const FullCostMatrix&) = default;
			FullCostMatrix& operator=(FullCostMatrix&&) = default;
			~FullCostMatrix() = default;
			explicit FullCostMatrix(std::size_t dim);

			std::uint8_t get_cost(std::size_t from, std::size_t to) const;
			void set_cost(std::size_t from, std::size_t to, std::uint8_t val);

		private:
			std::vector<std::uint8_t> m_costs;
			std::size_t m_dim = 0;
		};

		TriDistMatrix build_dist_mat(const OptimizedGraph& graph, std::uint8_t undCards, std::uint8_t busCards, std::uint8_t taxCards) {
			const std::size_t nodes{ graph.amount_nodes() };
			FullCostMatrix fcm{ nodes };

			for (std::uint8_t source{ 0 }; source < nodes - 1; ++source) {
				std::vector<std::vector<Cost>> subCosts(nodes);
				subCosts.at(source) = { { 0, 0, 0, 0 } };
				std::queue<std::uint8_t> idxQueue{};
				idxQueue.push(source);
				while (!idxQueue.empty()) {
					const std::uint8_t currIdx{ idxQueue.front() };
					idxQueue.pop();
					const std::vector<Cost>& currCosts{ subCosts.at(currIdx) };
					for (const Cost currCost : currCosts) {
						if (currCost.tax < taxCards) {
							const Cost nextCost(currCost.dist + 1, currCost.tax + 1, currCost.bus, currCost.und);
							for (const std::uint8_t toIdx : graph.conns(currIdx, 0)) {
								std::vector<Cost>& nextList{ subCosts.at(toIdx) };
								if (none_dominate(nextList, nextCost)) {
									remove_dominated(nextList, nextCost);
									nextList.push_back(nextCost);
									idxQueue.push(toIdx);
								}
							}
						}
						if (currCost.bus < busCards) {
							const Cost nextCost(currCost.dist + 1, currCost.tax, currCost.bus + 1, currCost.und);
							for (const std::uint8_t toIdx : graph.conns(currIdx, 1)) {
								std::vector<Cost>& nextList{ subCosts.at(toIdx) };
								if (none_dominate(nextList, nextCost)) {
									remove_dominated(nextList, nextCost);
									nextList.push_back(nextCost);
									idxQueue.push(toIdx);
								}
							}
						}
						if (currCost.und < undCards) {
							const Cost nextCost(currCost.dist + 1, currCost.tax, currCost.bus, currCost.und + 1);
							for (const std::uint8_t toIdx : graph.conns(currIdx, 2)) {
								std::vector<Cost>& nextList{ subCosts.at(toIdx) };
								if (none_dominate(nextList, nextCost)) {
									remove_dominated(nextList, nextCost);
									nextList.push_back(nextCost);
									idxQueue.push(toIdx);
								}
							}
						}
					}
				}
				fcm.set_cost(source, source, get_min_dist_of_list(subCosts.at(source)));
				for (std::uint8_t i(source + 1); i < nodes; ++i) {
					const std::uint8_t cost{ get_min_dist_of_list(subCosts.at(i)) };
					fcm.set_cost(source, i, cost);
					fcm.set_cost(i, source, cost);
				}
			}

			TriDistMatrix result{ nodes };
			for (std::size_t from{ 0 }; from < nodes - 1; ++from) {
				for (std::size_t to{ from + 1 }; to < nodes; ++to) {
					result.set_dist(from, to, fcm.get_cost(from, to));
				}
			}
			return result;
		}

		using PerTaxVec = Distances::PerTaxVec;
		using PerBusVec = Distances::PerBusVec;
		using PerUndVec = Distances::PerUndVec;

		PerTaxVec build_tax_vec(const OptimizedGraph& graph, std::uint8_t undCards, std::uint8_t busCards) {
			PerTaxVec result{};
			const TriDistMatrix lastDistMat{ build_dist_mat(graph, undCards, busCards, 255) };
			for (std::uint8_t taxCards{ 0 };; ++taxCards) {
				const TriDistMatrix dists{ build_dist_mat(graph, undCards, busCards, taxCards) };
				result.push_back(dists);
				if (dists == lastDistMat) {
					break;
				}
			}
			return result;
		}

		PerBusVec build_bus_vec(const OptimizedGraph& graph, std::uint8_t undCards) {
			PerBusVec result{};
			const PerTaxVec lastTaxVec{ build_tax_vec(graph, undCards, 255) };
			for (std::uint8_t busCards{ 0 };; ++busCards) {
				const PerTaxVec dists{ build_tax_vec(graph, undCards, busCards) };
				result.push_back(dists);
				if (dists == lastTaxVec) {
					break;
				}
			}
			return result;
		}

		PerUndVec build_und_vec(const OptimizedGraph& graph) {
			PerUndVec result{};
			const PerBusVec lastBusVec{ build_bus_vec(graph, 255) };
			for (std::uint8_t undCards{ 0 };; ++undCards) {
				const PerBusVec dists{ build_bus_vec(graph, undCards) };
				result.push_back(dists);
				if (dists == lastBusVec) {
					break;
				}
			}
			return result;
		}


		TriDistMatrix build_quick_dist(const OptimizedGraph& graph) {
			const std::size_t N{ graph.amount_nodes() };
			std::vector<int> distances(N * N, 1000000);
			for (std::size_t i{ 0 }; i < N; ++i) {
				distances[i * N + i] = 0;
			}
			for (std::size_t from{ 0 }; from < N; ++from) {
				for (unsigned card{ 0 }; card < 3; ++card) {
					for (std::size_t to : graph.conns(static_cast<std::uint8_t>(from), static_cast<std::uint8_t>(card))) {
						distances[from * N + to] = 1;
					}
				}
			}
			for (std::size_t k{ 0 }; k < N; ++k) {
				for (std::size_t i{ 0 }; i < N; ++i) {
					for (std::size_t j{ 0 }; j < N; ++j) {
						distances[i * N + j] = std::min(distances[i * N + j], distances[i * N + k] + distances[k * N + j]);
					}
				}
			}
			TriDistMatrix tdm{ N };
			for (std::size_t i{ 0 }; i < N; ++i) {
				for (std::size_t j{ i + 1 }; j < N; ++j) {
					tdm.set_dist(i, j, static_cast<std::uint8_t>(distances[i * N + j]));
				}
			}
			return tdm;
		}

		FullCostMatrix::FullCostMatrix(std::size_t dim) : m_costs(dim* dim), m_dim{ dim } {}

		std::uint8_t FullCostMatrix::get_cost(std::size_t from, std::size_t to) const {
			if (!(from < m_dim) || !(to < m_dim)) {
				throw std::exception{ "out of bounds access" };
			}
			return m_costs.at(from * m_dim + to);
		}

		void FullCostMatrix::set_cost(std::size_t from, std::size_t to, std::uint8_t val) {
			if (!(from < m_dim) || !(to < m_dim)) {
				throw std::exception{ "out of bounds access" };
			}
			m_costs.at(from * m_dim + to) = val;
		}

		bool Cost::dominates(const Cost& o) const noexcept {
			return dist <= o.dist && tax <= o.tax && bus <= o.bus && und <= o.und;
		}


		std::vector<Distances::CompressionData::IndexDataPair> build_rawdata_vector(const PerUndVec& m_dists) {
			std::vector<Distances::CompressionData::IndexDataPair> result{};
			for (unsigned und{ 0 }; und != m_dists.size(); ++und) {
				const PerBusVec& perBusVec{ *std::next(m_dists.begin(), und) };
				for (unsigned bus{ 0 }; bus != perBusVec.size(); ++bus) {
					const PerTaxVec& perTaxVec{ *std::next(perBusVec.begin(), bus) };
					for (unsigned tax{ 0 }; tax != perTaxVec.size(); ++tax) {
						const TriDistMatrix& distMat{ *std::next(perTaxVec.begin(), tax) };
						result.emplace_back(Distances::CompressionData::OldIndex{ und, bus, tax }, &distMat);
					}
				}
			}
			return result;
		}

		std::vector<Distances::CompressionData::CompressedIndexData> compress_data(const std::vector<Distances::CompressionData::IndexDataPair>& rawData) {
			std::vector<Distances::CompressionData::CompressedIndexData> result{};
			for (const Distances::CompressionData::IndexDataPair& oldPair : rawData) {
				const auto iter{ std::find_if(result.begin(), result.end(),
											  [&] (const Distances::CompressionData::CompressedIndexData& knownData) {
					return *knownData.dataPtr == *oldPair.dataPtr;
				}) };
				if (iter != result.end()) {
					Distances::CompressionData::CompressedIndexData& knowndata{ *iter };
					knowndata.oldIndices.emplace_back(oldPair.oldIndex);
				} else {
					result.emplace_back(std::vector<Distances::CompressionData::OldIndex>{ oldPair.oldIndex }, oldPair.dataPtr, static_cast<unsigned>(result.size()));
				}
			}
			std::stable_sort(result.begin(), result.end(), [] (const Distances::CompressionData::CompressedIndexData& l, const Distances::CompressionData::CompressedIndexData& r) {
				if (l.dataPtr == r.dataPtr) {
					return false;
				}
				const Distances::CompressionData::OldIndex lIndex{ *std::min_element(l.oldIndices.begin(), l.oldIndices.end()) };
				const Distances::CompressionData::OldIndex rIndex{ *std::min_element(r.oldIndices.begin(), r.oldIndices.end()) };
				return lIndex < rIndex;
			});
			return result;
		}


		constexpr const char* OutputPreamble{ R"%(#include "Macros.h"
#if GET_DISTANCE_TYPE == 2

#include "Board.h"

#include <cinttypes>

#include <array>
#include <span>

#ifndef _PREFAST_

namespace Board {
	namespace {
		constexpr std::uint8_t get_dist(const std::uint8_t* arr, unsigned from, unsigned to) noexcept {
			unsigned row{ from < to ? from : to };
			unsigned col{ from < to ? to : from };
			
			//see https://math.stackexchange.com/questions/646117/how-to-find-a-function-mapping-matrix-indices
			unsigned index{ (2*row*199-row*row+2*col-3*row-2) / (2) };
			
			return arr[index];
		}
		
		)%" };

		constexpr const char* OutputPost{ R"%(}

#endif

#endif
)%" };

		void write_switch(std::ostream& os, const Distances& dists) {
			os << "class TriDistMatrix {\npublic:\n\tTriDistMatrix() = delete;\n\tTriDistMatrix(const TriDistMatrix&) = delete;\n\t";
			os << "TriDistMatrix(TriDistMatrix&&) = delete;\n\tTriDistMatrix& operator=(const TriDistMatrix&) = delete;\n\t";
			os << "TriDistMatrix& operator=(TriDistMatrix&&) = delete;\n\t~TriDistMatrix() = default;\n\n\t";
			os << "constexpr TriDistMatrix(std::initializer_list<std::uint8_t> l) noexcept : m_mat{} {\n\t\t";
			os << "std::copy(l.begin(), l.end(), m_mat.begin());\n\t}\n\n\t";
			os << "constexpr std::uint8_t get_dist(std::uint8_t from, std::uint8_t to) const noexcept {\n\t\t";
			os << "std::uint8_t row{ from < to ? from : to };\n\t\tstd::uint8_t col{ from < to ? to : from };\n\t\t";
			os << "std::size_t index{ 0 };\n\t\tstd::size_t entriesPerCurrentRow{ 198 };\n\t\tcol -= 1;\n\t\t";
			os << "while (from != 0) {\n\t\t\tindex += entriesPerCurrentRow;\n\t\t\tentriesPerCurrentRow -= 1;\n\t\t\t";
			os << "row -= 1;\n\t\t\tcol -= 1;\n\t\t}\n\t\tindex += col;\n\t\treturn m_mat[index];\n\t}\n\nprivate:\n\t";
			os << "std::array<std::uint8_t, 19701> m_mat;\n};\n\n";

			os << "template <unsigned MaxVal>\nconstexpr unsigned umin(unsigned val) noexcept {\n\treturn val < MaxVal ? val : MaxVal;\n}\n\n";
			//os << "template <unsigned MaxVal>\nFORCEINLINE constexpr unsigned umin(unsigned val) noexcept {\n\treturn val < MaxVal ? val : MaxVal;\n}\n\n";

			os << "template <std::uint8_t UndCards, std::uint8_t BusCards, std::uint8_t TaxCards>\nstd::uint8_t get_distance(std::uint8_t from, std::uint8_t to);\n\n";
			//os << "template <std::uint8_t UndCards, std::uint8_t BusCards, std::uint8_t TaxCards>\nFORCEINLINE unsigned get_distance(unsigned from, unsigned to);\n\n";
			for (std::size_t undCards{ 0 }; undCards < dists.m_dists.size(); ++undCards) {
				const auto& perUndList{ *std::next(dists.m_dists.begin(), undCards) };
				for (std::size_t busCards{ 0 }; busCards < perUndList.size(); ++busCards) {
					const auto& perBusList{ *std::next(perUndList.begin(), busCards) };
					const bool forceAddTaxCard{ undCards == 0 && busCards == 0 };
					for (std::size_t taxCards{ 0 }; taxCards < perBusList.size(); ++taxCards) {
						const auto& subDists{ *std::next(perBusList.begin(), taxCards) };
						const std::size_t actualTaxcards{ forceAddTaxCard ? taxCards + 1 : taxCards };

						os << "template <>\nstd::uint8_t get_distance<" << undCards << ", " << busCards << ", " << actualTaxcards << ">(std::uint8_t from, std::uint8_t to) {\n\t";
						//os << "template <>\nFORCEINLINE unsigned get_distance<" << undCards << ", " << busCards << ", " << actualTaxcards << ">(unsigned from, unsigned to) {\n\t";
						os << "static constexpr TriDistMatrix DistMatrix{\n" << subDists << "};\n\t";
						os << "return DistMatrix.get_dist(from, to);\n}\n\n";
						//os << "return (((from % " << (actualTaxcards + 2) << ") * " << (busCards + 1) << ") + " << undCards << ") % (to + 1);\n}\n\n";
					}
				}
			}

			os << "template <std::uint8_t UndCards, std::uint8_t BusCards>\nstd::uint8_t get_distance(std::uint8_t from, std::uint8_t to, std::uint8_t taxCards);\n\n";
			//os << "template <std::uint8_t UndCards, std::uint8_t BusCards>\nFORCEINLINE unsigned get_distance(unsigned from, unsigned to, unsigned taxCards);\n\n";
			for (std::size_t undCards{ 0 }; undCards < dists.m_dists.size(); ++undCards) {
				const auto& perUndList{ *std::next(dists.m_dists.begin(), undCards) };
				for (std::size_t busCards{ 0 }; busCards < perUndList.size(); ++busCards) {
					const auto& perBusList{ *std::next(perUndList.begin(), busCards) };
					const bool forceAddTaxCard{ undCards == 0 && busCards == 0 };

					os << "template <>\nstd::uint8_t get_distance<" << undCards << ", " << busCards << ">(std::uint8_t from, std::uint8_t to, std::uint8_t taxCards) {\n\t";
					//os << "template <>\nFORCEINLINE unsigned get_distance<" << undCards << ", " << busCards << ">(unsigned from, unsigned to, unsigned taxCards) {\n\t";
					os << "const unsigned usedTaxCards{ umin<" << ((forceAddTaxCard ? perBusList.size() + 1 : perBusList.size()) - 1) << ">(taxCards) };\n\t";
					os << "switch (usedTaxCards) {\n\t";

					for (std::size_t taxCards{ 0 }; taxCards < perBusList.size(); ++taxCards) {
						const std::size_t actualTaxcards{ forceAddTaxCard ? taxCards + 1 : taxCards };

						os << "case " << actualTaxcards << ":\n\t\t";
						os << "return get_distance<" << undCards << ", " << busCards << ", " << actualTaxcards << ">(from, to);\n\t";
					}

					os << "default:\n\t\treturn std::numeric_limits<std::uint8_t>::max();\n\t}\n}\n\n";
					//os << "default:\n\t\tUNREACHABLE;\n\t}\n}\n\n";
				}
			}

			os << "template <std::uint8_t UndCard>\nstd::uint8_t get_distance(std::uint8_t from, std::uint8_t to, std::uint8_t taxCards, std::uint8_t busCards);\n\n";
			//os << "template <std::uint8_t UndCard>\nFORCEINLINE unsigned get_distance(unsigned from, unsigned to, unsigned taxCards, unsigned busCards);\n\n";
			for (std::size_t undCards{ 0 }; undCards < dists.m_dists.size(); ++undCards) {
				const auto& perUndList{ *std::next(dists.m_dists.begin(), undCards) };

				os << "template <>\nstd::uint8_t get_distance<" << undCards << ">(std::uint8_t from, std::uint8_t to, std::uint8_t taxCards, std::uint8_t busCards) {\n\t";
				//os << "template <>\nFORCEINLINE unsigned get_distance<" << undCards << ">(unsigned from, unsigned to, unsigned taxCards, unsigned busCards) {\n\t";
				os << "const unsigned usedBusCards{ umin<" << (perUndList.size() - 1) << ">(busCards) };\n\t";
				os << "switch (usedBusCards) {\n\t";

				for (std::size_t busCards{ 0 }; busCards < perUndList.size(); ++busCards) {
					os << "case " << busCards << ":\n\t\t";
					os << "return get_distance<" << undCards << ", " << busCards << ">(from, to, taxCards);\n\t";
				}

				os << "default:\n\t\treturn std::numeric_limits<std::uint8_t>::max();\n\t}\n}\n\n";
				//os << "default:\n\t\tUNREACHABLE;\n\t}\n}\n\n";
			}

			os << "\nstd::uint8_t get_distance(std::uint8_t from, std::uint8_t to, std::uint8_t taxCards, std::uint8_t busCards, std::uint8_t undCards) {\n\t";
			//os << "\nNOINLINE unsigned get_distance(unsigned from, unsigned to, unsigned taxCards, unsigned busCards, unsigned undCards) {\n\t";
			os << "if (from == to) [[unlikely]] {\n\t\treturn 0;\n\t}\n\tif ((taxCards + busCards + undCards) == 0) [[unlikely]] {\n\t\treturn std::numeric_limits<unsigned>::max();\n\t}\n\t";
			os << "const unsigned usedUndCards{ umin<" << (dists.m_dists.size() - 1) << ">(undCards) };\n\t";
			os << "switch (usedUndCards) {\n\t";
			for (std::size_t undCards{ 0 }; undCards < dists.m_dists.size(); ++undCards) {
				os << "case " << undCards << ":\n\t\t";
				os << "return get_distance<" << undCards << ">(from, to, taxCards, busCards);\n\t";
			}
			os << "default:\n\t\treturn std::numeric_limits<std::uint8_t>::max();\n\t}\n}\n\n";
			//os << "default:\n\t\tUNREACHABLE;\n\t}\n}\n\n";
		}

		void write_data_array(std::ostream& os, const Distances& dists) {
			std::size_t amountDistArrs{ 0 };
			for (const auto& a : dists.m_dists) {
				for (const auto& b : a) {
					amountDistArrs += b.size();
				}
			}
			const std::size_t neededBytes{ amountDistArrs * 19701 };

			os << "\t\tconst std::array<std::uint8_t, " << neededBytes << "> DataArray{ {\n\t\t\t";
			std::size_t writtenThisLine{ 0 };
			for (const auto& a : dists.m_dists) {
				for (const auto& b : a) {
					for (const auto& c : b) {
						if (c.size() != 19701) {
							std::abort();
						}
						for (const std::uint8_t dist : c) {
							os << "0x" << std::setw(2) << std::setfill('0') << std::hex << +dist << ',';
							++writtenThisLine;
							if (writtenThisLine == 10000) {
								os << "\n\t\t\t";
								writtenThisLine = 0;
							}
						}
					}
				}
			}
			os << std::dec << "\n\t\t} };\n\t\t\n\t\t";

			os << "const std::span<const std::array<std::uint8_t, 19701>, " << amountDistArrs
				<< "> DistMats{ reinterpret_cast<const std::array<std::uint8_t, 19701>*>(DataArray.data()), "
				<< amountDistArrs << " };\n\t\t\n";
		}

		void write_spans(std::ostream& os, const Distances& dists) {
			os << Dists::OutputPreamble;

			write_data_array(os, dists);

			const auto map1{ dists.get_map_indir1() };
			os << "\t\tconstr std::array<std::span<const std::array<std::uint8_t, 19701>>, " << map1.size() << "> FirstIndirection{ {\n\t\t\t";
			std::for_each_n(map1.begin(), map1.size() - 1, [&] (const decltype(map1)::value_type& pair) { os << "{ DistMats.data() + " << pair.second.first << ", " << pair.second.second << " },\n\t\t\t"; });
			os << "{ DistMats.data() + " << std::prev(map1.end())->second.first << ", " << std::prev(map1.end())->second.second << " }";
			os << "\n\t\t} };\n\n";

			const auto map2{ dists.get_map_indir2() };
			os << "\t\tconst std::array<std::span<const std::span<const std::array<std::uint8_t, 19701>>>, " << map2.size() << "> SecondIndirection{ {\n\t\t\t";
			std::for_each_n(map2.begin(), map2.size() - 1, [&] (const decltype(map2)::value_type& pair) { os << "{ FirstIndirection.data() + " << pair.second.first << ", " << pair.second.second << " },\n\t\t\t"; });
			os << "{ FirstIndirection.data() + " << std::prev(map2.end())->second.first << ", " << std::prev(map2.end())->second.second << " }";
			os << "\n\t\t} };\n\n";

			os << "\t\tconst std::span<const std::span<const std::span<const std::array<std::uint8_t, 19701>>>, " << map2.size() << "> ThirdIndirection{ SecondIndirection.data(), SecondIndirection.size() };\n\t}\n\t\n\t";

			os << R"%(std::uint8_t get_distance(std::uint8_t from, std::uint8_t to, std::uint8_t taxCards, std::uint8_t busCards, std::uint8_t undCards) {
		if (from == to) [[unlikely]] {
			return 0;
		}

		if ((taxCards + busCards + undCards) == 0) [[unlikely]] {
			return std::numeric_limits<std::uint8_t>::max();
		}
		
		if ((busCards + undCards) == 0) [[unlikely]] {
			taxCards -= 1;
		}

		const auto usedUndCards{ undCards >= ThirdIndirection.size() ? ThirdIndirection.size() - 1 : undCards };

		const std::span<const std::span<const std::array<std::uint8_t, 19701>>> firstSpan{ ThirdIndirection[usedUndCards] };
		const auto usedBusCards{ busCards >= firstSpan.size() ? firstSpan.size() - 1 : busCards };

		const std::span<const std::array<std::uint8_t, 19701>> secondSpan{ firstSpan[usedBusCards] };
		const auto usedTaxCards{ taxCards >= secondSpan.size() ? secondSpan.size() - 1 : taxCards };

		const std::array<std::uint8_t, 19701>& tdm{ secondSpan[usedTaxCards] };
		
		return get_dist(tdm.data(), from, to);
	}
)%";

			os << Dists::OutputPost;
		}
	}
}

Distances::Distances(const OptimizedGraph& graph) :
	m_dists{ Dists::build_und_vec(graph) },
	m_quickDists{ Dists::build_quick_dist(graph) },
	m_compressionData{ m_dists }
{}

std::map<std::size_t, TriDistMatrix> Distances::get_map() const {
	std::map<std::size_t, TriDistMatrix> result{};
	std::size_t idx{ 0 };
	for (const auto& a : m_dists) {
		for (const auto& b : a) {
			for (const auto& c : b) {
				result.emplace(idx++, c);
			}
		}
	}
	return result;
}

std::map<std::size_t, std::pair<std::size_t, std::size_t>> Distances::get_map_indir1() const {
	std::map<std::size_t, std::pair<std::size_t, std::size_t>> result{};
	std::size_t idx{ 0 };
	std::size_t offset{ 0 };
	for (const auto& a : m_dists) {
		for (const auto& b : a) {
			result.emplace(idx++, std::pair<std::size_t, std::size_t>(offset, b.size()));
			offset += b.size();
		}
	}
	return result;
}

std::map<std::size_t, std::pair<std::size_t, std::size_t>> Distances::get_map_indir2() const {
	std::map<std::size_t, std::pair<std::size_t, std::size_t>> result{};
	std::size_t idx{ 0 };
	std::size_t offset{ 0 };
	for (const auto& a : m_dists) {
		result.emplace(idx++, std::pair<std::size_t, std::size_t>(offset, a.size()));
		offset += a.size();
	}
	return result;
}

constexpr bool operator==(Distances::CompressionData::OldIndex l, Distances::CompressionData::OldIndex r) noexcept {
	return l.und == r.und and l.bus == r.bus and l.tax == r.tax;
}

constexpr bool operator<(Distances::CompressionData::OldIndex l, Distances::CompressionData::OldIndex r) noexcept {
	if (l.und != r.und) {
		return l.und < r.und;
	}
	if (l.bus != r.bus) {
		return l.bus < r.bus;
	}
	return l.tax < r.tax;
}

std::ostream& operator<<(std::ostream& os, const Distances& dists) {
	Dists::write_spans(os, dists);

	return os;
}

void write(std::ostream& os, const Distances& dists) {
	for (const auto& a : dists.m_dists) {
		for (const auto& b : a) {
			for (const auto& c : b) {
				if (c.size() != 19701) {
					std::abort();
				}
				for (const std::uint8_t dist : c) {
					os.write(reinterpret_cast<const char*>(&dist), 1);
				}
			}
		}
	}
}

void write_quickdist(std::ostream& os, const Distances& dists) {
	if (dists.m_quickDists.size() != 19701) {
		std::abort();
	}
	unsigned counter{ 0 };
	for (const std::uint8_t dist : dists.m_quickDists) {
		os << +dist << ',';
		++counter;
		if (counter == 75) {
			counter = 0;
			os << '\n';
		}
	}
}

void write_compressed(std::ostream& os, const Distances& dists) {
	const std::vector<Distances::CompressionData::CompressedIndexData>& data{ dists.m_compressionData.compressedData };

	os << "constexpr std::array<TriDistMatrix, " << data.size() << "> dataArray{ {\n";
	for (const Distances::CompressionData::CompressedIndexData& dataPair : data) {
		os << "\tTriDistMatrix{ { ";
		for (const std::uint8_t val : *dataPair.dataPtr) {
			os << +val << ',';
		}
		os << "} },\n";
	}
	os << "} };\n\n";

	const std::vector<Distances::CompressionData::IndexDataPair>& rawData{ dists.m_compressionData.rawData };
	os << "constexpr std::array<std::uint16_t, " << rawData.size() << "> indices{ {\n\t";
	unsigned written{ 0 };
	for (unsigned und{ 0 }; und < dists.m_dists.size(); ++und) {
		const Dists::PerBusVec& perBus{ *std::next(dists.m_dists.begin(), und) };
		for (unsigned bus{ 0 }; bus < perBus.size(); ++bus) {
			const Dists::PerTaxVec& perTax{ *std::next(perBus.begin(), bus) };
			for (unsigned tax{ 0 }; tax < perTax.size(); ++tax) {
				const Distances::CompressionData::OldIndex oldIndex{ und, bus, tax };
				const unsigned idx{ static_cast<unsigned>(std::distance(data.begin(), std::find_if(data.begin(), data.end(), [&] (const Distances::CompressionData::CompressedIndexData& val) {
					return std::find(val.oldIndices.begin(), val.oldIndices.end(), oldIndex) != val.oldIndices.end();
				}))) };
				os << idx << ',';
				if (++written == 50) {
					os << "\n\t";
					written = 0;
				}
			}
		}
	}
	os << "\n} };\n\n";

	os << "constexpr std::array<std::uint16_t, "
		<< [&] () { std::size_t result{ 0 }; for (const Dists::PerBusVec& perBus : dists.m_dists) { result += perBus.size(); } return result; }()
		<< "> firstIndirectionOffsets{ {\n\t";
	std::size_t acc{ 0 };
	for (const Dists::PerBusVec& perBus : dists.m_dists) {
		for (const Dists::PerTaxVec& perTax : perBus) {
			os << acc << ',';
			acc += perTax.size();
		}
	}
	os << "\n} };\n\n";

	os << "constexpr std::array<std::uint8_t, firstIndirectionOffsets.size()> firstIndirectionSizes{ {\n\t";
	for (const Dists::PerBusVec& perBus : dists.m_dists) {
		for (const Dists::PerTaxVec& perTax : perBus) {
			os << perTax.size() << ',';
		}
	}
	os << "\n} };\n\n";

	os << "constexpr std::array<std::uint8_t, "
		<< dists.m_dists.size()
		<< "> secondIndirectionOffsets{ {\n\t";
	acc = 0;
	for (const Dists::PerBusVec& perBus : dists.m_dists) {
		os << acc << ',';
		acc += perBus.size();
	}
	os << "\n} };\n\n";

	os << "constexpr std::array<std::uint8_t, secondIndirectionOffsets.size()> secondIndirectionSizes{ {\n\t";
	for (const Dists::PerBusVec& perBus : dists.m_dists) {
		os << perBus.size() << ',';
	}
	os << "\n} };\n\n";
}

void write_compressed_bin(std::ostream& os, const Distances& dists) {
	const std::vector<Distances::CompressionData::CompressedIndexData>& data{ dists.m_compressionData.compressedData };

	for (const Distances::CompressionData::CompressedIndexData& dataPair : data) {
		for (const std::uint8_t val : *dataPair.dataPtr) {
			os.write(reinterpret_cast<const char*>(&val), 1);
		}
	}
}

Distances::CompressionData::CompressionData(const PerUndVec& m_dists) :
	rawData{ Dists::build_rawdata_vector(m_dists) },
	compressedData{ Dists::compress_data(rawData) }
{}
