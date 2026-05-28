#include "pch.h"

#include "EvaluationWork.h"

#include <immintrin.h>
#include <intrin.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>

#include <algorithm>
#include <array>
#include <atomic>
#include <execution>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iosfwd>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "AltPosHelper.h"
#include "AltPosIterator.h"
#include "Board.h"
#include "Card.h"
#include "ConditionCheck.h"
#include "Evaluation.h"
#include "Exceptions.h"
#include "Move.h"
#include "MoveGen.h"
#include "OmegaException.h"
#include "Player.h"
#include "Position.h"
#include "State.h"
#include "Value.h"


namespace {
	/// create large amount of grouped positions and evaluation to use as a database for learning an evaluation function

	/// @brief amount of position per ply of the game to analyze at most per amount of detectives
	static inline constexpr std::size_t SamplesPerPly{ 10'000 };

	/// @brief amount of randomly played sequences per position to evaluate winning chances
	static inline constexpr int SamplesPerPos{ 1000 };

	static inline constexpr unsigned MinPly{ 0 };
	static inline constexpr unsigned MaxPly{ 46 };//exclusive

	static inline constexpr std::array<std::uint8_t, 18> StartLocations{ { 13, 26, 29, 34, 50, 53, 91, 94, 103, 112, 117, 132, 138, 141, 155, 174, 197, 198 } };


	class SyncRE {
	public:
		using result_type = unsigned long long;

		[[nodiscard]] static constexpr result_type min() noexcept {
			return std::numeric_limits<unsigned long long>::min();
		}

		[[nodiscard]] static constexpr result_type max() noexcept {
			return std::numeric_limits<unsigned long long>::max();
		}

		[[nodiscard]] double entropy() const noexcept {
			return 64.0;
		}

		[[nodiscard]] result_type operator()() {
			unsigned long long result;
#if UINT64_MAX == SIZE_MAX
			_rdseed64_step(&result);
#elif UINT32_MAX == SIZE_MAX
			unsigned int tmp;
			_rdseed32_step(&tmp);
			result = tmp;
			result <<= 32;
			_rdseed32_step(&tmp);
			result |= tmp;
#else
#error "Must be either 32 or 64 bit"
#endif
			return result;
		}

	private:
	};

	SyncRE re{};


	std::vector<Position> get_3_det_starts() {
		std::vector<Position> positions{};
		for (const std::uint8_t fPos : StartLocations) {
			for (const std::uint8_t d1Pos : StartLocations) {
				if (d1Pos == fPos) {
					continue;
				}
				for (const std::uint8_t d2Pos : StartLocations) {
					if (d2Pos == fPos || d2Pos <= d1Pos) {
						continue;
					}
					for (const std::uint8_t d3Pos : StartLocations) {
						if (d3Pos == fPos || d3Pos <= d1Pos || d3Pos <= d2Pos) {
							continue;
						}
						positions.emplace_back(Position::InitPosOnlyTag{}, fPos, d1Pos, d2Pos, d3Pos);
					}
				}
			}
		}
		std::sort(positions.begin(), positions.end());
		if (auto it = std::adjacent_find(positions.begin(), positions.end()); it != positions.end()) {
			std::cout << "Position generation has created a duplicate start position!\n";
			Exceptions::logic_error();
		}
		return positions;
	}

	std::vector<Position> get_4_det_starts() {
		std::vector<Position> positions{};
		for (const std::uint8_t fPos : StartLocations) {
			for (const std::uint8_t d1Pos : StartLocations) {
				if (d1Pos == fPos) {
					continue;
				}
				for (const std::uint8_t d2Pos : StartLocations) {
					if (d2Pos == fPos || d2Pos <= d1Pos) {
						continue;
					}
					for (const std::uint8_t d3Pos : StartLocations) {
						if (d3Pos == fPos || d3Pos <= d1Pos || d3Pos <= d2Pos) {
							continue;
						}
						for (const std::uint8_t d4Pos : StartLocations) {
							if (d4Pos == fPos || d4Pos <= d1Pos || d4Pos <= d2Pos || d4Pos <= d3Pos) {
								continue;
							}
							positions.emplace_back(Position::InitPosOnlyTag{}, fPos, d1Pos, d2Pos, d3Pos, d4Pos);
						}
					}
				}
			}
		}
		std::sort(positions.begin(), positions.end());
		if (auto it = std::adjacent_find(positions.begin(), positions.end()); it != positions.end()) {
			std::cout << "Position generation has created a duplicate start position!\n";
			Exceptions::logic_error();
		}
		return positions;
	}

	std::vector<Position> get_5_det_starts() {
		std::vector<Position> positions{};
		for (const std::uint8_t fPos : StartLocations) {
			for (const std::uint8_t d1Pos : StartLocations) {
				if (d1Pos == fPos) {
					continue;
				}
				for (const std::uint8_t d2Pos : StartLocations) {
					if (d2Pos == fPos || d2Pos <= d1Pos) {
						continue;
					}
					for (const std::uint8_t d3Pos : StartLocations) {
						if (d3Pos == fPos || d3Pos <= d1Pos || d3Pos <= d2Pos) {
							continue;
						}
						for (const std::uint8_t d4Pos : StartLocations) {
							if (d4Pos == fPos || d4Pos <= d1Pos || d4Pos <= d2Pos || d4Pos <= d3Pos) {
								continue;
							}
							for (const std::uint8_t d5Pos : StartLocations) {
								if (d5Pos == fPos || d5Pos <= d1Pos || d5Pos <= d2Pos || d5Pos <= d3Pos || d5Pos <= d4Pos) {
									continue;
								}
								positions.emplace_back(Position::InitPosOnlyTag{}, fPos, d1Pos, d2Pos, d3Pos, d4Pos, d5Pos);
							}
						}
					}
				}
			}
		}
		std::sort(positions.begin(), positions.end());
		if (auto it = std::adjacent_find(positions.begin(), positions.end()); it != positions.end()) {
			std::cout << "Position generation has created a duplicate start position!\n";
			Exceptions::logic_error();
		}
		return positions;
	}


	std::set<Position> sanitize_starts(std::vector<Position> positions) {
		std::shuffle(positions.begin(), positions.end(), re);
		if (positions.size() > SamplesPerPly) {
			positions.resize(SamplesPerPly);
		}
		return { positions.begin(), positions.end() };
	}


	const Position& get_random_pos(const std::set<Position>& set) {
		std::uniform_int_distribution<std::size_t> distr{ 0, set.size() - 1 };
		return *std::next(set.begin(), distr(re));
	}

	void remove_random_pos(std::set<Position>& set) {
		std::vector<Position> vec{ set.begin(), set.end() };
		std::shuffle(vec.begin(), vec.end(), re);
		vec.resize(SamplesPerPly / 2);
		set.clear();
		set.insert_range(vec);
	}

	void clamp_next_set(std::set<Position>& set, const std::set<Position>& oldSet) {
		std::vector<Position> positions{ set.begin(), set.end() };
		std::shuffle(positions.begin(), positions.end(), re);
		set.clear();
		set.insert(oldSet.begin(), oldSet.end());
		for (const Position& pos : positions) {
			set.insert(pos);
			if (set.size() >= SamplesPerPly) {
				break;
			}
		}
	}

	void clamp_afternext_set(std::set<Position>& set) {
		std::vector<Position> positions{ set.begin(), set.end() };
		std::shuffle(positions.begin(), positions.end(), re);
		if (positions.size() > SamplesPerPly / 2) {
			positions.resize(SamplesPerPly / 2);
		}
		set.clear();
		set.insert(positions.begin(), positions.end());
	}

	std::set<Position> build_deep_set(std::set<Position> startPositions) {
		std::array<std::set<Position>, 47> positionsPerPly{};
		positionsPerPly.at(0) = std::move(startPositions);

		for (unsigned ply{ 0 }; ply < 46; ++ply) {
			const std::set<Position>& current{ positionsPerPly.at(ply) };
			std::set<Position>& next{ positionsPerPly.at(static_cast<std::size_t>(ply) + 1) };
			std::set<Position>* maybeAfterNext{ ply + 3 < 47 ? &positionsPerPly.at(static_cast<std::size_t>(ply) + 3) : nullptr };

			const std::set<Position> oldNext{ next };
			next.clear();
			//fill up next ply
			for (const Position& pos : current) {
				//get all moves
				std::vector<Move> moves{ MoveGen::moves(pos) };

				//remove fug double moves
				moves.erase(std::remove_if(moves.begin(), moves.end(), [] (const Move& move) { return move.is_fug_move() and move.fug_is_double(); }), moves.end());

				//remove moves that end the game
				moves.erase(std::remove_if(moves.begin(), moves.end(), [&] (const Move& move) { return pos.do_move(move).is_finished(); }), moves.end());

				//insert children
				for (const Move& move : moves) {
					//created child
					const Position child{ pos.do_move(move) };

					//insert child to next group
					next.insert(child);
				}
			}
			//remove extraneous positions
			clamp_next_set(next, oldNext);

			//maybe look at double moves
			if (ply % 2 == 0 and maybeAfterNext != nullptr) {
				std::set<Position>& afterNext{ *maybeAfterNext };

				for (const Position& pos : current) {
					if (pos.card<Player::F, Card::Double>() == 0) {
						continue;
					}

					//get all moves
					std::vector<Move> moves{ MoveGen::moves(pos) };

					//remove fug double moves
					moves.erase(std::remove_if(moves.begin(), moves.end(), [] (const Move& move) { return not move.is_fug_move() or not move.fug_is_double(); }), moves.end());

					//remove moves that end the game
					moves.erase(std::remove_if(moves.begin(), moves.end(), [&] (const Move& move) { return pos.do_move(move).is_finished(); }), moves.end());

					for (const Move& move : moves) {
						//created child
						const Position child{ pos.do_move(move) };

						//insert child to next group
						afterNext.insert(child);
					}
				}
				//remove extraneous positions
				clamp_afternext_set(afterNext);
			}
		}

		std::set<Position> result{};
		for (unsigned ply{ MinPly }; ply < MaxPly; ++ply) {
			result.merge(std::move(positionsPerPly.at(ply)));
		}
		//check(result.size() == (std::size_t{ MaxPly } - MinPly) * SamplesPerPly);

		return result;
	}


	std::set<Position> build_complete_set() {
		std::set<Position> result{};

		result.merge(build_deep_set(sanitize_starts(get_3_det_starts())));
		result.merge(build_deep_set(sanitize_starts(get_4_det_starts())));
		result.merge(build_deep_set(sanitize_starts(get_5_det_starts())));

		return result;
	}


	bool random_walk_result_fug(const Position& pos);
	bool random_walk_result_det(const Position& pos);
	bool random_walk_result_altpos(const Position& pos);

	bool random_walk_result_fug(const Position& pos) {
		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				return true;
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				return false;
			default:
				Exceptions::logic_error();
			}
		}
		Position child{};
		{
			std::vector<Move> moves{ MoveGen::moves(pos) };
			check(not moves.empty(), __FILE__, __LINE__);
			std::uniform_int_distribution<std::size_t> distr{ 0, moves.size() - 1 };
			const Move move{ moves.at(distr(re)) };
			child = pos.do_move(move);
		}
		return not random_walk_result_det(child);
	}

	bool random_walk_result_det(const Position& pos) {
		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				return false;
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				return true;
			default:
				Exceptions::logic_error();
			}
		}
		Position child{};
		{
			std::vector<Move> moves{ MoveGen::moves(pos) };
			check(not moves.empty(), __FILE__, __LINE__);
			std::uniform_int_distribution<std::size_t> distr{ 0, moves.size() - 1 };
			const Move move{ moves.at(distr(re)) };
			child = pos.do_move(move);
		}
		return not random_walk_result_altpos(child);
	}

	bool random_walk_result_altpos(const Position& pos) {
		Position child{};
		{
			std::vector<std::uint8_t> altPositions{};
			for (const std::uint8_t altPosition : pos.alt_pos()) {
				altPositions.push_back(altPosition);
			}
			std::uniform_int_distribution<std::size_t> distr{ 0, altPositions.size() - 1 };
			const std::uint8_t chosenAltPos{ altPositions.at(distr(re)) };
			child = pos;
			child.clear_alt_pos();
			child.assume_f_pos(chosenAltPos);
		}
		return random_walk_result_fug(child);
	}


	/*std::int64_t eval_from_score(double score) {
		if (score <= 0.0) {
			return -std::numeric_limits<long long>::max();
		}
		if (score >= 1.0) {
			return std::numeric_limits<long long>::max();
		}
		return std::llround(1000000 * std::log(score / (1 - score)));
	}*/


	void explore_positions(std::ostream& ps, std::ostream& ts, const Evaluation& eval, const std::set<Position> positions) {
		const std::size_t amountPositions{ positions.size() };
		std::unique_ptr<std::atomic_bool[]> doneFlags{ std::make_unique<std::atomic_bool[]>(amountPositions) };
		std::unique_ptr<unsigned[]> scores{ std::make_unique<unsigned[]>(amountPositions) };
		std::atomic_size_t workIdx{ 0 };
		std::array<std::jthread, 11> threads{};
		for (std::jthread& thr : threads) {
			thr = std::jthread{ [&]() {
				const std::size_t endIdx{ amountPositions };
				while (true) {
					const std::size_t idx{ workIdx.fetch_add(1, std::memory_order::relaxed) };
					if (idx >= endIdx) {
						break;
					}
					if (idx % (endIdx / 20) == 0) {
						std::cout << idx << '\n';
					}
					const Position& pos{ *std::next(positions.begin(), idx) };
					unsigned& score{ scores[idx] };
					for (unsigned i{ 0 }; i < SamplesPerPos; ++i) {
						score += (pos.is_tf() ? random_walk_result_fug(pos) : not random_walk_result_det(pos)) ? 1 : 0;
					}
					std::atomic_bool& doneFlag{ doneFlags[idx] };
					doneFlag.store(true, std::memory_order::relaxed);
					doneFlag.notify_one();
				}
			} };
		}
		for (std::size_t i{ 0 }; i < amountPositions; ++i) {
			std::atomic_bool& doneFlag{ doneFlags[i] };
			while (not doneFlag.load(std::memory_order::relaxed)) {
				doneFlag.wait(false, std::memory_order::relaxed);
			}
			const Position& position{ *std::next(positions.begin(), i) };
			const double score{ static_cast<double>(scores[i]) / SamplesPerPos };
			ps << position << '\t' << std::setprecision(17) << score << std::endl;
			ts << eval.trace_full(position) << '\t' << std::setprecision(17) << score << std::endl;
		}
	}


	struct DataPoint {
	public:
		DataPoint(Evaluation::Trace trace, float y) : point{} {
			point.at(0) = trace.distRealSum;
			point.at(1) = trace.distRealMin;
			point.at(2) = trace.distAvgSum;
			point.at(3) = trace.distAvgMin;
			point.at(4) = trace.detStandingDist.at(0);
			point.at(5) = trace.detStandingDist.at(1);
			point.at(6) = trace.detStandingDist.at(2);
			point.at(7) = trace.detStandingDist.at(3);
			point.at(8) = trace.detStandingDist.at(4);
			point.at(9) = trace.detCanReach.at(0) ? 1.0f : 0.0f;
			point.at(10) = trace.detCanReach.at(1) ? 1.0f : 0.0f;
			point.at(11) = trace.detCanReach.at(2) ? 1.0f : 0.0f;
			point.at(12) = trace.detCanReach.at(3) ? 1.0f : 0.0f;
			point.at(13) = trace.detCanReach.at(4) ? 1.0f : 0.0f;
			point.at(14) = trace.detCardDist.at(0);
			point.at(15) = trace.detCardDist.at(1);
			point.at(16) = trace.detCardDist.at(2);
			point.at(17) = trace.detCardDist.at(3);
			point.at(18) = trace.detCardDist.at(4);
			point.at(19) = trace.sumDetDetDist;
			point.at(20) = trace.minDetDetDist;
			point.at(21) = trace.fugTaxCards;
			point.at(22) = trace.fugBusCards;
			point.at(23) = trace.fugUndCards;
			point.at(24) = trace.fugBlaCards;
			point.at(25) = trace.fugDouCards;
			point.at(26) = trace.detTaxCards.at(0);
			point.at(27) = trace.detTaxCards.at(1);
			point.at(28) = trace.detTaxCards.at(2);
			point.at(29) = trace.detTaxCards.at(3);
			point.at(30) = trace.detTaxCards.at(4);
			point.at(31) = trace.detBusCards.at(0);
			point.at(32) = trace.detBusCards.at(1);
			point.at(33) = trace.detBusCards.at(2);
			point.at(34) = trace.detBusCards.at(3);
			point.at(35) = trace.detBusCards.at(4);
			point.at(36) = trace.detUndCards.at(0);
			point.at(37) = trace.detUndCards.at(1);
			point.at(38) = trace.detUndCards.at(2);
			point.at(39) = trace.detUndCards.at(3);
			point.at(40) = trace.detUndCards.at(4);
			point.at(41) = trace.detHasMoves.at(0);
			point.at(42) = trace.detHasMoves.at(1);
			point.at(43) = trace.detHasMoves.at(2);
			point.at(44) = trace.detHasMoves.at(3);
			point.at(45) = trace.detHasMoves.at(4);
			point.at(46) = trace.amountAltFugPos;
			point.at(47) = trace.ply;
			point.at(48) = trace.psqtFug;
			point.at(49) = trace.psqtFugTax;
			point.at(50) = trace.psqtFugBus;
			point.at(51) = trace.psqtFugUnd;
			point.at(52) = trace.psqtDet.at(0);
			point.at(53) = trace.psqtDet.at(1);
			point.at(54) = trace.psqtDet.at(2);
			point.at(55) = trace.psqtDet.at(3);
			point.at(56) = trace.psqtDet.at(4);
			point.at(57) = trace.psqtDetTax.at(0);
			point.at(58) = trace.psqtDetTax.at(1);
			point.at(59) = trace.psqtDetTax.at(2);
			point.at(60) = trace.psqtDetTax.at(3);
			point.at(61) = trace.psqtDetTax.at(4);
			point.at(62) = trace.psqtDetBus.at(0);
			point.at(63) = trace.psqtDetBus.at(1);
			point.at(64) = trace.psqtDetBus.at(2);
			point.at(65) = trace.psqtDetBus.at(3);
			point.at(66) = trace.psqtDetBus.at(4);
			point.at(67) = trace.psqtDetUnd.at(0);
			point.at(68) = trace.psqtDetUnd.at(1);
			point.at(69) = trace.psqtDetUnd.at(2);
			point.at(70) = trace.psqtDetUnd.at(3);
			point.at(71) = trace.psqtDetUnd.at(4);

			point.at(72) = y;
		}

		std::array<float, 73> point;

		auto operator<=>(const DataPoint&) const noexcept = default;
	};

	struct Scaling {
	public:
		double mult = 1;
		double add = 0;
	};

	std::tuple<double, double, std::size_t> get_statistics(const std::vector<double>& data) {
		double avg{ 0 };
		for (std::size_t i{ 0 }; i < data.size(); ++i) {
			avg += data.at(i);
		}
		avg /= data.size();
		double var{ 0 };
		for (std::size_t i{ 0 }; i < data.size(); ++i) {
			const double v{ data.at(i) - avg };
			var += v * v;
		}
		var /= data.size();
		var = std::sqrt(var);
		return { avg, var, data.size() };
	}

	class Matrix {
	public:
		Matrix(const Matrix& o) : data{ std::make_unique<double[]>(o.width * o.height) }, width{ o.width }, height{ o.height } {
			std::copy_n(o.data.get(), o.width * o.height, data.get());
		}

		constexpr Matrix(Matrix&&) noexcept = default;
		constexpr Matrix& operator=(Matrix&&) noexcept = default;

		Matrix(std::size_t width, std::size_t height) : data{ std::make_unique<double[]>(width * height) }, width{ width }, height{ height } {}

		std::span<double> at(std::size_t row) {
			if (height <= row) {
				Exceptions::logic_error();
			}
			return std::span{ data.get() + row * width, width };
		}

		std::span<const double> at(std::size_t row) const {
			if (height <= row) {
				Exceptions::logic_error();
			}
			return std::span{ data.get() + row * width, width };
		}

		Matrix transposed() const {
			Matrix result{ height, width };
			for (std::size_t row{ 0 }; row < height; ++row) {
				for (std::size_t col{ 0 }; col < width; ++col) {
					result.at(col)[row] = at(row)[col];
				}
			}
			return result;
		}

		Matrix inverted() const {
			if (width != height) {
				Exceptions::logic_error();
			}

			const std::size_t size{ width };

			Matrix I{ size, size };
			for (std::size_t i{ 0 }; i < size; ++i) {
				I.at(i)[i] = 1;
			}
			Matrix v0{ I };
			Matrix t{ *this };

			//std::cout << t << '\n';

			for (std::size_t row{ 0 }; row < size; ++row) {
				for (int repeat{ 0 }; repeat < 2; ++repeat) {
					//normalize current row
					{
						if (t.at(row)[row] == 0) {
							__debugbreak();
						}
						const double mult{ 1 / t.at(row)[row] };//this always works because no entry in the input matrix is ever 0 (i hope!)
						for (std::size_t col{ 0 }; col < size; ++col) {
							t.at(row)[col] *= mult;
							v0.at(row)[col] *= mult;
						}
					}

					//zero out other rows
					for (std::size_t orow{ 0 }; orow < size; ++orow) {
						if (orow == row) {
							continue;
						}
						const double mult{ t.at(orow)[row] };
						for (std::size_t col{ 0 }; col < size; ++col) {
							t.at(orow)[col] -= mult * t.at(row)[col];
							v0.at(orow)[col] -= mult * v0.at(row)[col];
						}
					}
				}

				//std::cout << t << '\n';
			}

			//std::cout << t << '\n';
			//std::cout << v0 << '\n';
			for (int i{ 0 }; i < 5; ++i) {
				const Matrix E{ I - *this * v0 };
				const double n{ norm(E) };
				if (n >= 1) {
					std::cout << "Guess for the inverse was not well behaved, refining may lead to even higher error! n=" << n << '\n';
					return v0;
				}
				v0 = v0 * (I + E * (I + E));
			}

			//std::cout << v2 << '\n';

			return v0;



			/*double det{ determinant() };
			if (det == 0) {
				Exceptions::logic_error();
			}
			det = 1 / det;

			Matrix result{ cofactor() };
			result.transpose();

			for (std::uint64_t row{ 0 }; row < height; ++row) {
				for (std::uint64_t col{ 0 }; col < width; ++col) {
					result.at(col)[row] *= det;
				}
			}

			return result;*/
		}

		friend Matrix operator*(const Matrix& l, const Matrix& r) {
			if (l.width != r.height) {
				Exceptions::logic_error();
			}
			Matrix result{ r.width, l.height };
			for (std::size_t row{ 0 }; row < l.height; ++row) {
				for (std::size_t col{ 0 }; col < r.width; ++col) {
					double acc{ 0 };
					for (std::size_t i{ 0 }; i < l.width; ++i) {
						acc += l.at(row)[i] * r.at(i)[col];
					}
					result.at(row)[col] = acc;
				}
			}
			return result;
		}

		friend Matrix operator-(const Matrix& l, const Matrix& r) {
			if (l.width != r.width or l.height != r.height) {
				Exceptions::logic_error();
			}
			Matrix result{ l.width, l.height };
			for (std::size_t row{ 0 }; row < l.height; ++row) {
				for (std::size_t col{ 0 }; col < r.width; ++col) {
					result.at(row)[col] = l.at(row)[col] - r.at(row)[col];
				}
			}
			return result;
		}

		friend Matrix operator+(const Matrix& l, const Matrix& r) {
			if (l.width != r.width or l.height != r.height) {
				Exceptions::logic_error();
			}
			Matrix result{ l.width, l.height };
			for (std::size_t row{ 0 }; row < l.height; ++row) {
				for (std::size_t col{ 0 }; col < r.width; ++col) {
					result.at(row)[col] = l.at(row)[col] + r.at(row)[col];
				}
			}
			return result;
		}

		/// @brief specifically the frobenius norm
		/// @param m 
		/// @return 
		friend double norm(const Matrix& m) {
			double result{ 0 };
			for (std::size_t row{ 0 }; row < m.height; ++row) {
				for (std::size_t col{ 0 }; col < m.width; ++col) {
					result += m.at(row)[col] * m.at(row)[col];
				}
			}
			result = std::sqrt(result);
			return result;
		}

		friend std::ostream& operator<<(std::ostream& os, const Matrix& mat) {
			for (std::size_t row{ 0 }; row < mat.height; ++row) {
				for (std::size_t col{ 0 }; col < mat.width; ++col) {
					os << mat.at(row)[col] << ' ';
				}
				os << '\n';
			}
			return os;
		}

		friend std::pair<double, double> get_statistics(const Matrix& m) {
			double avg{ 0 };
			for (std::size_t row{ 0 }; row < m.height; ++row) {
				for (std::size_t col{ 0 }; col < m.width; ++col) {
					avg += m.at(row)[col];
				}
			}
			avg /= m.height * m.width;
			double var{ 0 };
			for (std::size_t row{ 0 }; row < m.height; ++row) {
				for (std::size_t col{ 0 }; col < m.width; ++col) {
					const double v{ m.at(row)[col] - avg };
					var += v * v;
				}
			}
			var /= m.height * m.width;
			var = std::sqrt(var);
			return { avg, var };
		}

		friend std::pair<double, double> get_abs_statistics(const Matrix& m) {
			double avg{ 0 };
			for (std::size_t row{ 0 }; row < m.height; ++row) {
				for (std::size_t col{ 0 }; col < m.width; ++col) {
					avg += std::abs(m.at(row)[col]);
				}
			}
			avg /= m.height * m.width;
			double var{ 0 };
			for (std::size_t row{ 0 }; row < m.height; ++row) {
				for (std::size_t col{ 0 }; col < m.width; ++col) {
					const double v{ std::abs(m.at(row)[col]) - avg };
					var += v * v;
				}
			}
			var /= m.height * m.width;
			var = std::sqrt(var);
			return { avg, var };
		}

		friend void print_grouped_stats(const char* filename, const Matrix& X, const Matrix& e) {
			std::ofstream os{ filename };
			const std::size_t amountVars{ X.width };

			for (std::size_t varIdx{ 0 }; varIdx < amountVars; ++varIdx) {
				std::map<double, std::vector<double>> errorBins{};
				for (std::size_t sampleIdx{ 0 }; sampleIdx < X.height; ++sampleIdx) {
					errorBins[X.at(sampleIdx)[varIdx]].emplace_back(e.at(sampleIdx)[0]);
				}
				os << "Errors for variable " << varIdx + 1 << '\n';
				for (const auto& [key, errors] : errorBins) {
					const auto [avg, var, size] = get_statistics(errors);
					os << key << '\t' << avg << '\t' << var << '\t' << size << '\n';
				}
				os << '\n';
			}
		}

		friend void print_grouped_data(std::filesystem::path basePath, const Matrix& X, const Matrix& e) {
			std::filesystem::create_directory(basePath.parent_path());
			const std::size_t amountVars{ X.width };

			for (std::size_t varIdx{ 0 }; varIdx < amountVars; ++varIdx) {
				std::ofstream os{ basePath.string() + std::to_string(varIdx) + ".txt" };
				std::map<double, std::vector<double>> errorBins{};
				for (std::size_t sampleIdx{ 0 }; sampleIdx < X.height; ++sampleIdx) {
					errorBins[X.at(sampleIdx)[varIdx]].emplace_back(e.at(sampleIdx)[0]);
				}
				for (const auto& [key, errors] : errorBins) {
					for (const double error : errors) {
						os << key << '\t' << error << '\n';
					}
				}
			}
		}

	private:
		void transpose() {
			*this = transposed();
		}

		std::unique_ptr<double[]> data = nullptr;
		std::size_t width = 0;
		std::size_t height = 0;
	};

	struct Data {
	public:
		std::vector<Scaling> scalings;
		Matrix X;
		Matrix y;
	};

	float convert_eval_to_training(std::int64_t x) {
		return static_cast<float>((std::tanh(x / 1000000.0 / 2.0) + 1) / 2);
	}

	void parse(const Evaluation& eval, std::vector<DataPoint>& data, const std::filesystem::path& posStatsPath, const std::filesystem::path& evalStatsReconstructedPath) {
		std::ifstream ifs{ posStatsPath };
		std::ofstream ts{ evalStatsReconstructedPath };
		std::string line{};
		while (std::getline(ifs, line)) {
			std::stringstream ss{};
			ss << line;

			Position pos{};
			std::int64_t y{};
			ss >> pos >> y;
			const Evaluation::Trace fullTrace{ eval.trace_full(pos) };
			ts << fullTrace << ' ' << y << '\n';

			data.emplace_back(fullTrace, convert_eval_to_training(y));

			/*
			Position pos{};
			double y{};
			ss >> pos >> y;
			const eval::Trace fullTrace{ eval::trace_full(pos) };
			ts << fullTrace << ' ' << std::setprecision(17) << y << '\n';

			data.emplace_back(fullTrace, static_cast<float>(y));
			*/
		}
	}

	void unique(std::vector<DataPoint>& data) {
		std::sort(data.begin(), data.end());
		data.erase(std::unique(data.begin(), data.end()), data.end());
	}

	/*std::vector<Scaling> scale(std::vector<DataPoint>& data) {
		check(not data.empty());

		const std::size_t dataSize{ data.size() };
		const double dataSizeD{ static_cast<double>(dataSize) };
		const std::size_t pointSize{ data.front().point.size() };
		std::vector<Scaling> scalings{ pointSize };
		for (std::size_t i{ 0 }; i < pointSize; ++i) {
			if (i == pointSize - 2 or i == pointSize - 3) {
				scalings.at(i).mult = 1;
				scalings.at(i).add = 0;
				continue;
			}
			double avg{ 0 };
			for (const DataPoint& dp : data) {
				avg += dp.point.at(i) / dataSizeD;
			}
			double var{ 0 };
			for (DataPoint& dp : data) {
				dp.point.at(i) -= avg;
				var += dp.point.at(i) * dp.point.at(i) / dataSizeD;
			}
			var = std::sqrt(var);
			for (DataPoint& dp : data) {
				dp.point.at(i) /= var;
			}
			scalings.at(i).mult = var;
			scalings.at(i).add = avg;
		}
		return scalings;
	}*/

	Matrix build_X(const std::vector<DataPoint>& data) {
		Matrix result{ data.front().point.size() - 1, data.size() };
		for (std::size_t row{ 0 }; row < data.size(); ++row) {
			for (std::size_t col{ 0 }; col < data.front().point.size() - 1; ++col) {
				result.at(row)[col] = data.at(row).point.at(col);
			}
		}
		return result;
	}

	Matrix build_y(const std::vector<DataPoint>& data) {
		Matrix result{ 1, data.size() };
		for (std::size_t row{ 0 }; row < data.size(); ++row) {
			result.at(row)[0] = data.at(row).point.back();
		}
		return result;
	}

	Data get_data(const Evaluation& eval, const std::filesystem::path& posStatsPath, const std::filesystem::path& evalStatsReconstructedPath) {
		std::vector<DataPoint> rawData{};
		parse(eval, rawData, posStatsPath, evalStatsReconstructedPath);
		unique(rawData);
		//std::vector<Scaling> scalings{ scale(rawData) };
		return { std::vector<Scaling>{}, build_X(rawData), build_y(rawData) };
	}


	void print_b(const Matrix& b, const std::vector<Scaling>& scalings) {
		for (std::size_t i{ 0 }; i < scalings.size() - 1; ++i) {
			std::cout << b.at(i)[0] << "\t* ((x -\t" << scalings.at(i).add << "\t) /\t" << scalings.at(i).mult << "\t)\n";
		}
		std::cout << "(r *\t" << scalings.back().mult << "\t) +\t" << scalings.back().add << "\n\n";
	}


	void fit_leastsquare(const Evaluation& eval) {
		const Data data{ get_data(eval, "posstats.tsv", "evalstats_r.tsv") };
		print_grouped_data("groups/var", data.X, data.y);
		print_grouped_stats("datastats.txt", data.X, data.y);

		const Matrix XT{ data.X.transposed() };
		const Matrix XTX{ XT * data.X };
		const Matrix XTXinv{ XTX.inverted() };
		const Matrix XTXinvXT{ XTXinv * XT };
		const Matrix b{ XTXinvXT * data.y };
		print_b(b, data.scalings);
		const Matrix ydash{ data.X * b };
		const Matrix e{ ydash - data.y };
		for (std::size_t i{ 0 }; i < 10; ++i) {
			std::cout << data.y.at(i)[0] << '\t' << ydash.at(i)[0] << '\t' << e.at(i)[0] << '\n';
		}
		auto [avg, var] = get_statistics(e);
		auto [absavg, absvar] = get_abs_statistics(e);
		std::cout << "avg:\t" << avg << "\tvar:\t" << var << '\n'
			<< "absavg:\t" << absavg << "\tabsvar:\t" << absvar << "\n\n";
		print_grouped_stats("errorstats.txt", data.X, e);
	}


	struct NNDataPoint {
	public:
		std::array<float, 72> input;
		std::array<float, 1> output;
	};

	std::vector<NNDataPoint> build_nndatapoints(const std::vector<DataPoint>& data) {
		std::vector<NNDataPoint> result{};
		result.resize(data.size());
		std::transform(data.begin(), data.end(), result.begin(), [] (const DataPoint& dataPoint) {
			NNDataPoint tresult{};
			for (std::size_t i{ 0 }; i < 72; ++i) {
				tresult.input.at(i) = dataPoint.point.at(i);
			}
			tresult.output.at(0) = dataPoint.point.at(72);
			return tresult;
		});
		return result;
	}

	struct NNData {
	public:
		std::vector<Scaling> scalings;
		std::vector<NNDataPoint> datapoints;
	};

	NNData get_nndata(const Evaluation& eval, const std::filesystem::path& posStatsPath, const std::filesystem::path& evalStatsReconstructedPath) {
		std::vector<DataPoint> rawData{};
		parse(eval, rawData, posStatsPath, evalStatsReconstructedPath);
		unique(rawData);
		//std::vector<Scaling> scalings{ scale(rawData) };
		return { std::vector<Scaling>{}, build_nndatapoints(rawData) };
	}

	float derivate(float activatedAcc) {
		activatedAcc = std::tan(activatedAcc);
		return 1 / (activatedAcc * activatedAcc + 1);
	}

	class NN {
	public:
		NN(const NNData& data) {
			const std::size_t inSize{ data.datapoints.front().input.size() };

			m0.resize(inSize - 1);
			for (std::vector<float>& row : m0) {
				row.resize(inSize);
			}
			l1.resize(inSize);
			l1.back() = 1;
			d1.resize(inSize);

			m1.resize(inSize - 1);
			for (std::vector<float>& row : m1) {
				row.resize(inSize);
			}
			l2.resize(inSize);
			l2.back() = 1;
			d2.resize(inSize);

			m2.resize(inSize - 1);
			for (std::vector<float>& row : m2) {
				row.resize(inSize);
			}
			l3.resize(inSize);
			l3.back() = 1;
			d3.resize(inSize);

			m3.resize(inSize - 1);
			for (std::vector<float>& row : m3) {
				row.resize(inSize);
			}
			l4.resize(inSize);
			l4.back() = 1;
			d4.resize(inSize);

			m4.resize(1);
			for (std::vector<float>& row : m4) {
				row.resize(inSize);
			}
			l5.resize(1);
			d5.resize(1);

			std::normal_distribution<float> distr{};
			for (std::vector<float>& row : m0) {
				for (float& v : row) {
					v = distr(re);
				}
			}
			for (std::vector<float>& row : m1) {
				for (float& v : row) {
					v = distr(re);
				}
			}
			for (std::vector<float>& row : m2) {
				for (float& v : row) {
					v = distr(re);
				}
			}
			for (std::vector<float>& row : m3) {
				for (float& v : row) {
					v = distr(re);
				}
			}
			for (std::vector<float>& row : m4) {
				for (float& v : row) {
					v = distr(re);
				}
			}
		}

		void train(const NNData& data) {
			std::cout << "loss:\t" << loss(data.datapoints) << '\n';
			do {
				for (int i{ 0 }; i < 100; ++i) {
					for (const NNDataPoint& dp : data.datapoints) {
						train_point(dp);
					}
					std::cout << "loss:\t" << loss(data.datapoints) << '\n';
				}

				std::cout << "continue? (y/n): ";
				std::string response{};
				std::cin >> response;
				if (response != "y") {
					std::cout << "stopping\n";
					break;
				} else {
					std::cout << "next round...\n";
				}
			} while (true);
		}

		void write(const std::filesystem::path& path) const {
			std::ofstream ofs{ path };
			for (const std::vector<float>& row : m0) {
				for (const float& v : row) {
					ofs << v << '\t';
				}
				ofs << '\n';
			}
			ofs << '\n';
			for (const std::vector<float>& row : m1) {
				for (const float& v : row) {
					ofs << v << '\t';
				}
				ofs << '\n';
			}
			ofs << '\n';
			for (const std::vector<float>& row : m2) {
				for (const float& v : row) {
					ofs << v << '\t';
				}
				ofs << '\n';
			}
			ofs << '\n';
			for (const std::vector<float>& row : m3) {
				for (const float& v : row) {
					ofs << v << '\t';
				}
				ofs << '\n';
			}
			ofs << '\n';
			for (const std::vector<float>& row : m4) {
				for (const float& v : row) {
					ofs << v << '\t';
				}
				ofs << '\n';
			}
		}

	private:
		void eval(std::span<const float, 72> input) const {
			for (std::size_t row{ 0 }; row < m0.size(); ++row) {
				float acc{ 0.0 };
				for (std::size_t col{ 0 }; col < m0.at(row).size(); ++col) {
					acc += input[col] * m0.at(row).at(col);
				}
				l1.at(row) = std::atan(acc);
			}
			l1.back() = 1.0;
			for (std::size_t row{ 0 }; row < m1.size(); ++row) {
				float acc{ 0.0 };
				for (std::size_t col{ 0 }; col < m1.at(row).size(); ++col) {
					acc += l1.at(col) * m1.at(row).at(col);
				}
				l2.at(row) = std::atan(acc);
			}
			l2.back() = 1.0;
			for (std::size_t row{ 0 }; row < m2.size(); ++row) {
				float acc{ 0.0 };
				for (std::size_t col{ 0 }; col < m2.at(row).size(); ++col) {
					acc += l2.at(col) * m2.at(row).at(col);
				}
				l3.at(row) = std::atan(acc);
			}
			l3.back() = 1.0;
			for (std::size_t row{ 0 }; row < m3.size(); ++row) {
				float acc{ 0.0 };
				for (std::size_t col{ 0 }; col < m3.at(row).size(); ++col) {
					//acc += l2.at(col) * m3.at(row).at(col);
					acc += l3.at(col) * m3.at(row).at(col);
				}
				l4.at(row) = std::atan(acc);
			}
			l4.back() = 1.0;
			for (std::size_t row{ 0 }; row < m4.size(); ++row) {
				float acc{ 0.0 };
				for (std::size_t col{ 0 }; col < m4.at(row).size(); ++col) {
					acc += l4.at(col) * m4.at(row).at(col);
				}
				l5.at(row) = std::atan(acc);
			}
		}

		float loss(const std::vector<NNDataPoint>& datapoints) const {
			const std::size_t amountPoints{ datapoints.size() };
			std::mutex m{};
			float err{ 0.0 };
			std::for_each(std::execution::par, datapoints.begin(), datapoints.end(), [&] (const NNDataPoint& dp) {
				eval(dp.input);
				float error{ 0.0 };
				for (std::size_t i{ 0 }; i < dp.output.size(); ++i) {
					const float verr{ (l5.at(i) - dp.output.at(i)) / 2 };
					error += verr * verr;
				}
				std::unique_lock l{ m };
				err += error / amountPoints;
			});
			return std::log10(err);
		}

		void backprop(std::span<const float, 72> input) {
			constexpr float LearnRate{ 0.001f };

			std::fill(d4.begin(), d4.end(), 0.0f);
			for (std::size_t row{ 0 }; row < m4.size(); ++row) {
				const float deriv{ d5.at(row) * derivate(l5.at(row)) };
				const float derivlr{ deriv * LearnRate };
				for (std::size_t col{ 0 }; col < m4.at(row).size(); ++col) {
					float& w{ m4.at(row).at(col) };
					d4.at(col) += w * deriv;
					w -= derivlr * l4.at(col);
				}
			}
			d4.back() = 0;

			std::fill(d3.begin(), d3.end(), 0.0f);
			for (std::size_t row{ 0 }; row < m3.size(); ++row) {
				const float deriv{ d4.at(row) * derivate(l4.at(row)) };
				const float derivlr{ deriv * LearnRate };
				for (std::size_t col{ 0 }; col < m3.at(row).size(); ++col) {
					float& w{ m3.at(row).at(col) };
					d3.at(col) += w * deriv;
					w -= derivlr * l3.at(col);
				}
			}
			d3.back() = 0;

			std::fill(d2.begin(), d2.end(), 0.0f);
			for (std::size_t row{ 0 }; row < m2.size(); ++row) {
				const float deriv{ d3.at(row) * derivate(l3.at(row)) };
				const float derivlr{ deriv * LearnRate };
				for (std::size_t col{ 0 }; col < m2.at(row).size(); ++col) {
					float& w{ m2.at(row).at(col) };
					d2.at(col) += w * deriv;
					w -= derivlr * l2.at(col);
				}
			}
			d2.back() = 0;

			std::fill(d2.begin(), d2.end(), 0.0f);
			for (std::size_t row{ 0 }; row < m3.size(); ++row) {
				const float deriv{ d4.at(row) * derivate(l4.at(row)) };
				const float derivlr{ deriv * LearnRate };
				for (std::size_t col{ 0 }; col < m3.at(row).size(); ++col) {
					float& w{ m3.at(row).at(col) };
					d2.at(col) += w * deriv;
					w -= derivlr * l2.at(col);
				}
			}
			d2.back() = 0;

			std::fill(d1.begin(), d1.end(), 0.0f);
			for (std::size_t row{ 0 }; row < m1.size(); ++row) {
				const float deriv{ d2.at(row) * derivate(l2.at(row)) };
				const float derivlr{ deriv * LearnRate };
				for (std::size_t col{ 0 }; col < m1.at(row).size(); ++col) {
					float& w{ m1.at(row).at(col) };
					d1.at(col) += w * deriv;
					w -= derivlr * l1.at(col);
				}
			}
			d1.back() = 0;

			for (std::size_t row{ 0 }; row < m0.size(); ++row) {
				const float deriv{ d1.at(row) * derivate(l1.at(row)) };
				const float derivlr{ deriv * LearnRate };
				for (std::size_t col{ 0 }; col < m0.at(row).size(); ++col) {
					m0.at(row).at(col) -= derivlr * input[col];
				}
			}
		}

		void train_point(const NNDataPoint& point) {
			eval(point.input);
			for (std::size_t i{ 0 }; i < point.output.size(); ++i) {
				d5.at(i) = (l5.at(i) - point.output.at(i)) / 2;
			}
			backprop(point.input);
		}

		std::vector<std::vector<float>> m0;
		mutable std::vector<float> l1;
		std::vector<float> d1;
		std::vector<std::vector<float>> m1;
		mutable std::vector<float> l2;
		std::vector<float> d2;
		std::vector<std::vector<float>> m2;
		mutable std::vector<float> l3;
		std::vector<float> d3;
		std::vector<std::vector<float>> m3;
		mutable std::vector<float> l4;
		std::vector<float> d4;
		std::vector<std::vector<float>> m4;
		mutable std::vector<float> l5;
		std::vector<float> d5;
	};

	void fit_nn(const Evaluation& eval) {
		const NNData data{ get_nndata(eval, "posstats.tsv", "evalstats_r.tsv") };
		NN net{ data };

		net.train(data);
		net.write("netweights.tsv");
	}

	using FitFuncType = decltype(&fit_leastsquare);
}

namespace Eval {
	void print_comparison() {
		Board board{};
		Evaluation eval{ board };

		std::ofstream ps{ "posstats.tsv" };
		std::ofstream ts{ "evalstats.tsv" };

		explore_positions(ps, ts, eval, build_complete_set());
	}

	void calculate_coefficients() {
		Board board{};
		Evaluation eval{ board };
		
		constexpr FitFuncType func{ fit_nn };
		func(eval);
	}
}
