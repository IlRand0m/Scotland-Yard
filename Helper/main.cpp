#include "pch.h"

#include <exception>
#include <fstream>
#include <iosfwd>
#include <iostream>
#include <sstream>
#include <string_view>
#include <utility>

#include "BasicGraph.h"
#include "Cards.h"
#include "Distances.h"
#include "EvaluationWork.h"
#include "HelperMove.h"
#include "OptimizedGraph.h"
#include "PSQT.h"


namespace {
	void work_board() {
		const BasicGraph bGraph{};
		const OptimizedGraph oGraph{ bGraph };
		std::ofstream file{ "graph.txt" };
		file << oGraph;
	}

	void work_distances() {
		const OptimizedGraph graph{ BasicGraph{} };
		const Distances dists{ graph };
		{
			std::ofstream file{ "dists.txt" };
			file << dists;
		}
		{
			std::ofstream file{ "dists.bin", std::ios::binary };
			write(file, dists);
		}
		{
			std::ofstream file{ "quickdists.txt" };
			write_quickdist(file, dists);
		}
		{
			std::ofstream file{ "compressed.txt" };
			write_compressed(file, dists);
		}
		{
			std::ofstream file{ "compressed.bin", std::ios::binary };
			write_compressed_bin(file, dists);
		}
	}

	void work_cards() {
		Cards::print_f_cards_arr();
		Cards::print_d_cards_arr();
	}

	void work_psqt() {
		PSQT::print_psqt();
	}

	void work_uci() {
		//constexpr std::string_view testmoves{ "Tax->150 (Tax->111,Tax->38,Bus->46,{},{}) Tax->149 (Tax->111,Tax->52,Und->13,{},{}) Tax->150 (Tax->111,Tax->40,Und->67,{},{}) Tax->149 (Tax->111,Bus->52,Und->79,{},{}) Tax->165 (Tax->111,Tax->40,Tax->78,{},{})" };

		constexpr std::string_view bettermov{ "f0Tax150 dTax111Tax38Bus46Non0Non0 f0Tax149 dTax111Tax52Und13Non0Non0 f0Tax150 dTax111Tax40Und67Non0Non0 f0Tax149 dTax111Bus52Und79Non0Non0 f0Tax165 dTax111Tax40Tax78Non0Non0" };

		std::cout << "test string\n" << bettermov << '\n';

		std::cout << "Engine moves\n";
		std::stringstream ss1{};
		ss1 << bettermov;
		EngineMove m1{};
		while (ss1 >> m1) {
			std::cout << m1 << ' ';
		}
		std::cout << std::endl;

		std::cout << "Arena moves\n";
		std::stringstream ss2{};
		ss2 << bettermov;
		ArenaMove m2{};
		while (ss2 >> m2) {
			std::cout << m2 << ' ';
		}
		std::cout << std::endl;
	}

	void work_eval() {
		Eval::print_comparison();
	}

	void work_eval_coefficients() {
		Eval::calculate_coefficients();
	}

	void work_eval_both() {
		Eval::print_comparison();
		Eval::calculate_coefficients();
	}

	void no_work() {
		std::ignore = work_board;
		std::ignore = work_distances;
		std::ignore = work_cards;
		std::ignore = work_psqt;
		std::ignore = work_uci;
		std::ignore = no_work;
	}

	using WorkType = decltype(&no_work);
	constexpr WorkType work_default = work_distances;
}

int main(int argc, char* argv[]) try {
	if (argc < 2) {
		work_default();
	} else {
		const std::string_view arg{ argv[1] };
		WorkType func{ nullptr };
		if (arg == "b") {
			func = work_board;
		} else if (arg == "d") {
			func = work_distances;
		} else if (arg == "c") {
			func = work_cards;
		} else if (arg == "p") {
			func = work_psqt;
		} else if (arg == "u") {
			func = work_uci;
		} else if (arg == "n") {
			func = no_work;
		}
		if (func == nullptr) {
			return -1;
		}
		func();
	}
	return 0;
} catch (const std::exception& e) {
	std::cout << e.what() << '\n';
	return -1;
} catch (...) {
	std::cout << "Non-std::exception thrown\n";
	return -1;
}
