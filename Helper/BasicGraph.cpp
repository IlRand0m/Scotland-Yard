#include "pch.h"
#include "BasicGraph.h"

#include <array>
#include <ranges>
#include <algorithm>
#include <numeric>
#include <functional>

#include "util.h"

namespace Graph {
	constexpr std::array<std::array<std::array<std::uint8_t, 7>, 4>, 200> Board = {
		{                                                               //1-indexed kind of, entry 1 is square 1, for better readability
			{{{}, {}, {}, {}}},
			{{{8, 9}, {46, 58}, {46}, {}}},                                                                               //1
			{{{10, 20}, {}, {}, {}}},
			{{{11, 12, 4}, {22, 23}, {}, {}}},
			{{{3, 13}, {}, {}, {}}},
			{{{15, 16}, {}, {}, {}}},
			{{{7, 29}, {}, {}, {}}},
			{{{6, 17}, {42}, {}, {}}},
			{{{1, 18, 19}, {}, {}, {}}},
			{{{1, 19, 20}, {}, {}, {}}},
			{{{2, 11, 21, 34}, {}, {}, {}}},                                                                              //10
			{{{3, 10, 22}, {}, {}, {}}},
			{{{3, 23}, {}, {}, {}}},
			{{{4, 23, 24}, {23, 14, 52}, {46, 67, 89}, {}}},
			{{{15, 25}, {13, 15}, {}, {}}},
			{{{5, 14, 16, 26, 28}, {14, 29, 41}, {}, {}}},
			{{{5, 15, 28, 29}, {}, {}, {}}},
			{{{7, 29, 30}, {}, {}, {}}},
			{{{8, 31, 43}, {}, {}, {}}},
			{{{8, 9, 32}, {}, {}, {}}},
			{{{2, 9, 33}, {}, {}, {}}},                                                                                   //20
			{{{10, 33}, {}, {}, {}}},
			{{{11, 23, 34, 35}, {3, 23, 34, 65}, {}, {}}},
			{{{12, 13, 22, 37}, {3, 13, 22, 67}, {}, {}}},
			{{{13, 37, 38}, {}, {}, {}}},
			{{{14, 38, 39}, {}, {}, {}}},
			{{{15, 27, 39}, {}, {}, {}}},
			{{{26, 28, 40}, {}, {}, {}}},
			{{{15, 16, 27, 41}, {}, {}, {}}},
			{{{6, 16, 17, 41, 42}, {15, 41, 42, 55}, {}, {}}},
			{{{17, 42}, {}, {}, {}}},                                                                                     //30
			{{{18, 43, 44}, {}, {}, {}}},
			{{{19, 33, 44, 45}, {}, {}, {}}},
			{{{20, 21, 32, 46}, {}, {}, {}}},
			{{{10, 22, 47, 48}, {22, 46, 63}, {}, {}}},
			{{{22, 36, 48, 65}, {}, {}, {}}},
			{{{35, 37, 49}, {}, {}, {}}},
			{{{23, 24, 36, 50}, {}, {}, {}}},
			{{{24, 25, 50, 51}, {}, {}, {}}},
			{{{25, 26, 51, 52}, {}, {}, {}}},
			{{{27, 41, 52, 53}, {}, {}, {}}},                                                                             //40
			{{{28, 29, 40, 54}, {15, 29, 52, 87}, {}, {}}},
			{{{29, 30, 56, 72}, {7, 29, 72}, {}, {}}},
			{{{18, 31, 57}, {}, {}, {}}},
			{{{31, 32, 58}, {}, {}, {}}},
			{{{32, 46, 58, 59, 60}, {}, {}, {}}},
			{{{33, 45, 47, 61}, {1, 34, 58, 78}, {1, 13, 74, 79}, {}}},
			{{{34, 46, 62}, {}, {}, {}}},
			{{{34, 35, 62, 63}, {}, {}, {}}},
			{{{36, 50, 66}, {}, {}, {}}},
			{{{37, 38, 49}, {}, {}, {}}},                                                                                 //50
			{{{38, 39, 52, 67, 68}, {}, {}, {}}},
			{{{39, 40, 51, 69}, {13, 41, 67, 86}, {}, {}}},
			{{{40, 54, 69}, {}, {}, {}}},
			{{{41, 53, 55, 70}, {}, {}, {}}},
			{{{54, 71}, {29, 89}, {}, {}}},
			{{{42, 91}, {}, {}, {}}},
			{{{43, 58, 73}, {}, {}, {}}},
			{{{44, 45, 57, 59, 74, 75}, {1, 46, 74, 77}, {}, {}}},
			{{{45, 58, 75, 76}, {}, {}, {}}},
			{{{45, 76, 61}, {}, {}, {}}},                                                                                 //60
			{{{46, 60, 62, 76, 78}, {}, {}, {}}},
			{{{47, 48, 61, 79}, {}, {}, {}}},
			{{{48, 64, 79, 80}, {34, 65, 79, 100}, {}, {}}},
			{{{63, 65, 81}, {}, {}, {}}},
			{{{35, 64, 66, 82}, {22, 63, 67, 82}, {}, {}}},
			{{{49, 65, 67, 82}, {}, {}, {}}},
			{{{51, 66, 68, 84}, {23, 52, 65, 82, 102}, {13, 79, 89, 111}, {}}},
			{{{51, 67, 69, 85}, {}, {}, {}}},
			{{{52, 53, 68, 86}, {}, {}, {}}},
			{{{54, 71, 87}, {}, {}, {}}},                                                                                 //70
			{{{55, 70, 72, 89}, {}, {}, {}}},
			{{{42, 71, 90, 91}, {42, 105, 107}, {}, {}}},
			{{{57, 74, 92}, {}, {}, {}}},
			{{{58, 73, 75, 92}, {58, 94}, {46}, {}}},
			{{{58, 59, 74, 94}, {}, {}, {}}},
			{{{59, 60, 61, 77}, {}, {}, {}}},
			{{{76, 78, 95, 96}, {58, 78, 94, 124}, {}, {}}},
			{{{61, 79, 77, 97}, {46, 79, 77}, {}, {}}},
			{{{62, 63, 78, 98}, {78, 63}, {46, 93, 67, 111}, {}}},
			{{{63, 99, 100}, {}, {}, {}}},                                                                                //80
			{{{64, 82, 100}, {}, {}, {}}},
			{{{65, 66, 81, 101}, {65, 67, 100, 140}, {}, {}}},
			{{{101, 102}, {}, {}, {}}},
			{{{67, 85}, {}, {}, {}}},
			{{{68, 84, 103}, {}, {}, {}}},
			{{{69, 103, 104}, {52, 87, 102, 116}, {}, {}}},
			{{{70, 88}, {41, 86, 105}, {}, {}}},
			{{{87, 89, 117}, {}, {}, {}}},
			{{{71, 88, 105}, {55, 105}, {13, 67, 128, 140}, {}}},
			{{{72, 91, 105}, {}, {}, {}}},                                                                                //90
			{{{56, 72, 90, 105, 107}, {}, {}, {}}},
			{{{73, 74, 93}, {}, {}, {}}},
			{{{92, 94}, {94}, {79}, {}}},
			{{{75, 93, 95}, {74, 77, 93}, {}, {}}},
			{{{77, 94, 122}, {}, {}, {}}},
			{{{77, 97, 109}, {}, {}, {}}},
			{{{78, 96, 98, 109}, {}, {}, {}}},
			{{{79, 97, 99, 110}, {}, {}, {}}},
			{{{80, 98, 110}, {}, {}, {}}},
			{{{80, 81, 101, 112, 113}, {63, 82, 111}, {}, {}}},                                                           //100
			{{{82, 83, 100, 114}, {}, {}, {}}},
			{{{83, 103, 115}, {67, 86, 127}, {}, {}}},
			{{{85, 86, 102}, {}, {}, {}}},
			{{{86, 116}, {}, {}, {}}},
			{{{89, 90, 91, 106, 108}, {72, 87, 89, 107, 108}, {}, {}}},
			{{{105, 107}, {}, {}, {}}},
			{{{91, 106, 119}, {72, 105, 161}, {}, {}}},
			{{{105, 117, 119}, {105, 116, 135}, {}, {115}}},
			{{{96, 97, 110, 124}, {}, {}, {}}},
			{{{98, 99, 109, 111}, {}, {}, {}}},                                                                           //110
			{{{110, 112, 124}, {100, 124}, {67, 79, 153, 163}, {}}},
			{{{100, 111, 125}, {}, {}, {}}},
			{{{100, 114, 125}, {}, {}, {}}},
			{{{101, 113, 115, 126, 131, 132}, {}, {}, {}}},
			{{{102, 114, 126, 127}, {}, {}, {108, 157}}},
			{{{104, 117, 127, 118}, {86, 108, 127, 142}, {}, {}}},
			{{{88, 108, 116, 129}, {}, {}, {}}},
			{{{116, 129, 134, 142}, {}, {}, {}}},
			{{{107, 108, 136}, {}, {}, {}}},
			{{{121, 144}, {}, {}, {}}},                                                                                   //120
			{{{120, 122, 145}, {}, {}, {}}},
			{{{95, 121, 123, 146}, {123, 144}, {}, {}}},
			{{{122, 124, 137, 148, 149}, {122, 124, 144, 165}, {}, {}}},
			{{{109, 111, 123, 130, 138}, {77, 111, 123, 153}, {}, {}}},
			{{{112, 113, 131}, {}, {}, {}}},
			{{{114, 115, 127, 140}, {}, {}, {}}},
			{{{115, 116, 126, 133, 134}, {102, 116, 133}, {}, {}}},
			{{{142, 143, 160, 172, 188}, {135, 142, 161, 187, 199}, {89, 140, 185}, {}}},
			{{{117, 118, 135, 142, 143}, {}, {}, {}}},
			{{{124, 131, 139}, {}, {}, {}}},                                                                              //130
			{{{114, 125, 130}, {}, {}, {}}},
			{{{114, 140}, {}, {}, {}}},
			{{{127, 140, 141}, {127, 140, 157}, {}, {}}},
			{{{118, 127, 141, 142}, {}, {}, {}}},
			{{{129, 136, 143, 161}, {108, 128, 161}, {}, {}}},
			{{{119, 135, 162}, {}, {}, {}}},
			{{{123, 147}, {}, {}, {}}},
			{{{124, 150, 152}, {}, {}, {}}},
			{{{130, 140, 153, 154}, {}, {}, {}}},
			{{{126, 132, 133, 139, 154, 156}, {82, 133, 154, 156}, {89, 153, 128}, {}}},                                  //140
			{{{133, 134, 142, 158}, {}, {}, {}}},
			{{{118,128,129,134,141,143,158}, {116, 128, 157}, {}, {}}},
			{{{128, 129, 135, 142, 160}, {}, {}, {}}},
			{{{120, 145, 177}, {122, 123, 163}, {}, {}}},
			{{{121, 144, 146}, {}, {}, {}}},
			{{{122, 145, 147, 163}, {}, {}, {}}},
			{{{137, 146, 164}, {}, {}, {}}},
			{{{123, 149, 164}, {}, {}, {}}},
			{{{123, 148, 150, 165}, {}, {}, {}}},
			{{{138, 149, 151}, {}, {}, {}}},                                                                              //150
			{{{150, 152, 165, 166}, {}, {}, {}}},
			{{{138, 151, 153}, {}, {}, {}}},
			{{{139, 152, 154, 166, 167}, {124, 154, 180, 184}, {111, 140, 163, 185}, {}}},
			{{{139, 140, 153, 155}, {140, 153, 156}, {}, {}}},
			{{{154, 156, 167, 168}, {}, {}, {}}},
			{{{140, 155, 157, 169}, {140, 154, 157, 184}, {}, {}}},
			{{{156, 158, 170}, {133, 142, 156, 185}, {}, {115, 194}}},
			{{{141, 142, 157, 159}, {}, {}, {}}},
			{{{158, 170, 172, 186}, {}, {}, {}}},
			{{{128, 143, 161, 173}, {}, {}, {}}},																			//160
			{{{135, 160, 174}, {107, 128, 135, 199}, {}, {}}},
			{{{136, 175}, {}, {}, {}}},
			{{{146, 177}, {144, 176, 191}, {111, 153}, {}}},
			{{{147, 148, 178, 179}, {}, {}, {}}},
			{{{149, 151, 179, 180}, {123, 180, 191}, {}, {}}},
			{{{151, 153, 183, 181}, {}, {}, {}}},
			{{{153, 155, 168, 183}, {}, {}, {}}},
			{{{155,167,184}, {}, {}, {}}},
			{{{156, 184}, {}, {}, {}}},
			{{{157, 159, 185}, {}, {}, {}}},                                                                              //170
			{{{173, 175, 199}, {}, {}, {}}},
			{{{128, 159, 187}, {}, {}, {}}},
			{{{160, 171, 174, 188}, {}, {}, {}}},
			{{{161, 173, 175}, {}, {}, {}}},
			{{{162, 171, 174}, {}, {}, {}}},
			{{{177, 189}, {163, 190}, {}, {}}},
			{{{144, 163, 176}, {}, {}, {}}},
			{{{164, 189, 191}, {}, {}, {}}},
			{{{164, 165, 191}, {}, {}, {}}},
			{{{165, 181, 193}, {153, 165, 184, 190}, {}, {}}},                                                            //180
			{{{166, 180, 182, 193}, {}, {}, {}}},
			{{{181, 183, 195}, {}, {}, {}}},
			{{{166, 167, 182, 196}, {}, {}, {}}},
			{{{168, 169, 185, 196, 197}, {153, 156, 180, 185}, {}, {}}},
			{{{170, 184, 186}, {157,184,187}, {128,153}, {}}},
			{{{159, 185, 198}, {}, {}, {}}},
			{{{172, 188, 198}, {128, 185}, {}, {}}},
			{{{128, 173, 187, 199}, {}, {}, {}}},
			{{{176, 178, 190}, {}, {}, {}}},
			{{{189, 191, 192}, {176, 180, 191}, {}, {}}},                                                                 //190
			{{{178, 179, 190, 192}, {163, 165, 190}, {}, {}}},
			{{{190, 191, 194}, {}, {}, {}}},
			{{{180, 181, 194}, {}, {}, {}}},
			{{{192, 193, 195}, {}, {}, {157}}},
			{{{182, 194, 197}, {}, {}, {}}},
			{{{183, 184, 197}, {}, {}, {}}},
			{{{184, 195, 196}, {}, {}, {}}},
			{{{186, 187, 199}, {}, {}, {}}},
			{{{171, 188, 198}, {128, 161}, {}, {}}}																						//199
		}
	};

	void check_consistency_list(const std::vector<std::list<std::uint8_t>>& list) {
		for (std::size_t fromIdx{ 0 }; fromIdx < list.size(); ++fromIdx) {
			const auto& toList{ list.at(fromIdx) };
			for (const std::uint8_t toIdx : toList) {
				const auto& reverseList{ list.at(toIdx) };
				if (std::ranges::find(reverseList, fromIdx) == reverseList.end()) {
					throw std::exception{ "reverse edge was not in graph" };
				}
			}
		}
	}

	struct GetSize {
	public:
		std::size_t operator()(const std::list<std::uint8_t>& list) const noexcept {
			return list.size();
		}
	};
}

BasicGraph::BasicGraph() noexcept(false) {
	m_taxList.resize(Graph::Board.size() - 1);
	m_busList.resize(Graph::Board.size() - 1);
	m_undList.resize(Graph::Board.size() - 1);
	m_blaList.resize(Graph::Board.size() - 1);
	for (std::uint8_t oldNodeIdx{ 1 }; oldNodeIdx < Graph::Board.size(); ++oldNodeIdx) {
		const auto& BoardSub{ Graph::Board.at(oldNodeIdx) };
		const std::uint8_t newNodeIdx{ util::narrow<std::uint8_t>(oldNodeIdx - 1) };
		auto& blaList{ m_blaList.at(newNodeIdx) };
		{
			const auto& taxConns{ BoardSub.at(0) };
			auto& taxList{ m_taxList.at(newNodeIdx) };
			for (std::size_t subIdx{ 0 }; subIdx < taxConns.size(); ++subIdx) {
				std::uint8_t toIdx{ taxConns.at(subIdx) };
				if (toIdx == 0) {
					break;
				}
				--toIdx;
				const auto taxPos{ std::ranges::find(taxList, toIdx) };
				if (taxPos == taxList.end()) {
					taxList.push_back(toIdx);
				} else {
					throw std::exception{ "node had double connection to same node with same card" };
				}
				const auto blaPos{ std::ranges::find(blaList, toIdx) };
				if (blaPos == blaList.end()) {
					blaList.push_back(toIdx);
				}
			}
			taxList.sort();
		}
		{
			const auto& busConns{ BoardSub.at(1) };
			auto& busList{ m_busList.at(newNodeIdx) };
			for (std::size_t subIdx{ 0 }; subIdx < busConns.size(); ++subIdx) {
				std::uint8_t toIdx{ busConns.at(subIdx) };
				if (toIdx == 0) {
					break;
				}
				--toIdx;
				const auto busPos{ std::ranges::find(busList, toIdx) };
				if (busPos == busList.end()) {
					busList.push_back(toIdx);
				} else {
					throw std::exception{ "node had double connection to same node with same card" };
				}
				const auto blaPos{ std::ranges::find(blaList, toIdx) };
				if (blaPos == blaList.end()) {
					blaList.push_back(toIdx);
				}
			}
			busList.sort();
		}
		{
			const auto& undConns{ BoardSub.at(2) };
			auto& undList{ m_undList.at(newNodeIdx) };
			for (std::size_t subIdx{ 0 }; subIdx < undConns.size(); ++subIdx) {
				std::uint8_t toIdx{ undConns.at(subIdx) };
				if (toIdx == 0) {
					break;
				}
				--toIdx;
				const auto undPos{ std::ranges::find(undList, toIdx) };
				if (undPos == undList.end()) {
					undList.push_back(toIdx);
				} else {
					throw std::exception{ "node had double connection to same node with same card" };
				}
				const auto blaPos{ std::ranges::find(blaList, toIdx) };
				if (blaPos == blaList.end()) {
					blaList.push_back(toIdx);
				}
			}
			undList.sort();
		}
		{
			const auto& blaConns{ BoardSub.at(3) };
			for (std::size_t subIdx{ 0 }; subIdx < blaConns.size(); ++subIdx) {
				std::uint8_t toIdx{ blaConns.at(subIdx) };
				if (toIdx == 0) {
					break;
				}
				--toIdx;
				const auto blaPos{ std::ranges::find(blaList, toIdx) };
				if (blaPos == blaList.end()) {
					blaList.push_back(toIdx);
				} else {
					throw std::exception{ "node had double connection to same node with same card" };
				}
			}
			blaList.sort();
		}
	}
	check_consistency();
}

std::size_t BasicGraph::amount_nodes() const noexcept {
	return m_taxList.size();
}

std::size_t BasicGraph::amount_edges() const noexcept {
	const std::size_t taxLen{ std::transform_reduce(m_taxList.begin(), m_taxList.end(), std::size_t{0}, std::plus<>{}, Graph::GetSize{}) };
	const std::size_t busLen{ std::transform_reduce(m_busList.begin(), m_busList.end(), std::size_t{0}, std::plus<>{}, Graph::GetSize{}) };
	const std::size_t undLen{ std::transform_reduce(m_undList.begin(), m_undList.end(), std::size_t{0}, std::plus<>{}, Graph::GetSize{}) };
	const std::size_t blaLen{ std::transform_reduce(m_blaList.begin(), m_blaList.end(), std::size_t{0}, std::plus<>{}, Graph::GetSize{}) };
	const std::size_t result{ taxLen + busLen + undLen + blaLen };
	return result;
}

const std::list<std::uint8_t>& BasicGraph::conns(std::uint8_t fromIdx, std::uint8_t cardType) const {
	switch (cardType) {
	case 0:
		return m_taxList.at(fromIdx);
	case 1:
		return m_busList.at(fromIdx);
	case 2:
		return m_undList.at(fromIdx);
	case 3:
		return m_blaList.at(fromIdx);
	default:
		throw std::exception{ "wrong card type value" };
	}
}

void BasicGraph::check_consistency() const {
	Graph::check_consistency_list(m_taxList);
	Graph::check_consistency_list(m_busList);
	Graph::check_consistency_list(m_undList);
	Graph::check_consistency_list(m_blaList);
}
