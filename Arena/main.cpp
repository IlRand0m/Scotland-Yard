#include "pch.h"

#include <cmath>
#include <cstdlib>

#include <array>
#include <atomic>
#include <chrono>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "CheckedPosition.h"
#include "CompetitionState.h"
#include "Competitor.h"
#include "MatchResult.h"
#include "Move.h"


using namespace std;
using namespace filesystem;


namespace {
	set<path> find_programs() {
		set<path> foundPrograms{};
		for (const directory_entry& file : directory_iterator{ path{"./engines"} }) {
			if (!file.is_regular_file()) {
				continue;
			}
			const path& filePath{ file.path() };
			const path fileExtension{ filePath.extension() };
			const string fileExtensionStr{ fileExtension.string() };
			if (fileExtensionStr.ends_with(".exe")) {
				foundPrograms.insert(filePath);
			}
		}
		return foundPrograms;
	}

	MatchResult match(CheckedPosition pos, Competitor& a, Competitor& b) {
		using namespace chrono_literals;
		const CheckedPosition startPos{ pos };
		a.uci_new_game();
		b.uci_new_game();
		Competitor* ptrs[2]{ &a, &b };
		std::vector<Move> moves{};
		do {
			ptrs[0]->position(startPos, moves);
			Move m{ ptrs[0]->go(1000ms) };
			moves.push_back(m);
			pos.do_move(m);
			swap(ptrs[0], ptrs[1]);
		} while (pos);
		return pos.result();
	}

	static inline constexpr bool DoSPRT{ true };
	static inline constexpr int MinSamples{ 5 };
	static inline constexpr int MaxSamples{ 100 };
	//expected amount of wins is at a winrate of 50%, so  wins = 2 * Samples * 50%
	//which is equal to the amount of current samples
	//the actual winrate is targeted, it is 2 * Samples * x = wins <-> x = wins/(2 * Samples)
	//the difference in wins is dwins = 2 * Samples * x - 2 * Samples * 50%  <->  dwins = actual - expected
	//i want to stop when that difference is 2 or greater
	//this however doesn't do SPRT, which is what i wanted to do
	//small change, interpret match outcome as random walk
	//divide by sqrt(matches) to get normal distribution with mu=0,sigma=1
	//then cut when value is bigger then 95% mark
	static inline constexpr double A = -1.3859038243496779452779737236901775216912369580866617252821387082;
	static inline constexpr double B = 1.3859038243496779452779737236901775216912369580866617252821387082;
	static inline constexpr int RegularSamples{ 50 };

	CompetitionState compete(const path& a, const path& b) {
		CompetitionState result{};
		Competitor cA{ a };
		Competitor cB{ b };
		cout << "New match\n";
		if constexpr (DoSPRT) {
			for (int i{ 0 }; i < MaxSamples; ++i) {
				const CheckedPosition samplePosition{ CheckedPosition::RandomTag{} };
				result.update_pos(match(samplePosition, cA, cB));
				result.update_neg(match(samplePosition, cB, cA));
				if (i < MinSamples) {
					continue;
				}
				const double c = (result.wins - result.matches / 2.0) / sqrt(result.matches);
				if (c < A) {
					cout << "Break: c too low (" << c << " < " << A << ")\n";
					break;
				}
				if (B < c) {
					cout << "Break: c too high (" << c << " > " << B << ")\n";
					break;
				}
				cout << A << " <= " << c << " <= " << B << '\n';
			}
		} else {
			for (int i{ 0 }; i < RegularSamples; ++i) {
				const CheckedPosition samplePosition{ CheckedPosition::RandomTag{} };
				result.update_pos(match(samplePosition, cA, cB));
				result.update_neg(match(samplePosition, cB, cA));
				const double c = (result.wins - result.matches / 2.0) / sqrt(result.matches);
				cout << A << " <= " << c << " <= " << B << '\n';
			}
		}
		return result;
	}

	struct EvaluationInfo {
	public:
		path aPath;
		path bPath;
	};

	map<path, map<path, CompetitionState>> evaluate(const set<path>& programs) {
		vector<EvaluationInfo> infos{};
		for (auto aiter{ programs.begin() }, end{ programs.end() }; aiter != end; ++aiter) {
			{
				const path& a{ *aiter };
				infos.emplace_back(a, a);
			}
			for (auto biter{ next(aiter) }; biter != end; ++biter) {
				const path& a{ *aiter };
				const path& b{ *biter };
				infos.emplace_back(a, b);
			}
		}

		std::mutex mutex{};
		map<path, map<path, CompetitionState>> results{};
		atomic_size_t errorIndex{ infos.size() };

		{
			atomic_size_t infoIdx{ 0 };
			array<jthread, 5> threads{};
			for (jthread& thread : threads) {
				thread = jthread{ [&]() {
					std::size_t index{};
					while ((index = infoIdx.fetch_add(1, std::memory_order::relaxed)) < infos.size() and errorIndex.load(std::memory_order::acquire) == infos.size()) {
						const EvaluationInfo& info{ infos.at(index) };
						try {
							if (info.aPath == info.bPath) {
								const CompetitionState state{ compete(info.aPath, info.aPath) };
								std::lock_guard lock{ mutex };
								results[info.aPath][info.aPath] = state;
							} else {
								const CompetitionState state{ compete(info.aPath, info.bPath) };
								std::lock_guard lock{ mutex };
								results[info.aPath][info.bPath] = state;
								results[info.bPath][info.aPath] = -state;
							}
						} catch (const std::exception& exc) {
							errorIndex.store(index, std::memory_order::release);
							std::cout << exc.what() << '\n';
							return;
						}
					}
				} };
			}
		}

		if (errorIndex != infos.size()) {
			__debugbreak();
			std::exit(EXIT_FAILURE);
		}

		return results;
	}

	string extract_filename(const path& path) {
		return path.filename().replace_extension().string();
	}

	void print_results(const set<path>& programs, const map<path, map<path, CompetitionState>>& results) {
		path oPath{ "result.txt" };
		ofstream o{ oPath };

		for (const path& a : programs) {
			o << '\t' << extract_filename(a);
		}
		o << '\n';
		for (const path& a : programs) {
			double acc{ 0 };
			o << extract_filename(a) << '\t';
			for (const path& b : programs) {
				stringstream ss{};
				ss << results.at(a).at(b);
				double val{};
				ss >> val;
				acc += val;
				o << val << '\t';
			}
			o << acc << '\n';
		}

		o << "\n\nAs Mister X\n";
		for (const path& a : programs) {
			o << '\t' << extract_filename(a);
		}
		o << '\n';
		for (const path& a : programs) {
			double acc{ 0 };
			o << extract_filename(a) << '\t';
			for (const path& b : programs) {
				const CompetitionState& r = results.at(a).at(b);
				double val{ static_cast<double>(r.winsAsFug) / (r.winsAsFug + r.lossesAsFug) };
				acc += val;
				o << val << '\t';
			}
			o << acc << '\n';
		}

		o << "\n\nAs Detectives\n";
		for (const path& a : programs) {
			o << '\t' << extract_filename(a);
		}
		o << '\n';
		for (const path& a : programs) {
			double acc{ 0 };
			o << extract_filename(a) << '\t';
			for (const path& b : programs) {
				const CompetitionState& r = results.at(a).at(b);
				double val{ static_cast<double>(r.winsAsDet) / (r.winsAsDet + r.lossesAsDet) };
				acc += val;
				o << val << '\t';
			}
			o << acc << '\n';
		}
	}
}

int main() {
	const set programs{ find_programs() };
	const map results{ evaluate(programs) };
	print_results(programs, results);
	return 0;
}
