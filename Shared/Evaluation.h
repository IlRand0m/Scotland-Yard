#pragma once
#if !defined(POSITION_ALTERNATIVES) && !defined(POSITION_OMNISCIENT)
#error "Position type was not defined"
#endif

#include <cstdint>

#include <array>
#include <iosfwd>
#include <random>


enum class Player : std::uint8_t;
class Board;
class Value;
class Position;
class Move;


struct DetTrace;
template <Player Det>
struct DetIndex;

class EvaluationAuxiliary {
public:
	EvaluationAuxiliary() noexcept(false);

	std::size_t choose_from_size(std::size_t size);//used by Position during posask

	friend class Evaluation;

	std::mt19937_64 re;
};

class Evaluation {
public:
	static float value_to_winprobability(Value value) noexcept;

	struct Trace {
	public:
		float distRealSum = 0;
		float distRealMin = 0;
		float distAvgSum = 0;
		float distAvgMin = 0;
		std::array<std::uint8_t, 5> detStandingDist = {};
		std::array<bool, 5> detCanReach = {};
		std::array<std::uint8_t, 5> detCardDist = {};

		std::uint8_t sumDetDetDist = 0;
		std::uint8_t minDetDetDist = 0;

		std::uint8_t fugTaxCards = 0;
		std::uint8_t fugBusCards = 0;
		std::uint8_t fugUndCards = 0;
		std::uint8_t fugBlaCards = 0;
		std::uint8_t fugDouCards = 0;

		std::array<std::uint8_t, 5> detTaxCards = {};
		std::array<std::uint8_t, 5> detBusCards = {};
		std::array<std::uint8_t, 5> detUndCards = {};

		std::array<bool, 5> detHasMoves = {};

#ifdef POSITION_ALTERNATIVES
		std::uint8_t amountAltFugPos = 0;
#endif

		std::uint8_t ply = 0;

		std::uint8_t psqtFug = 0;
		std::uint8_t psqtFugTax = 0;
		std::uint8_t psqtFugBus = 0;
		std::uint8_t psqtFugUnd = 0;

		std::array<std::uint8_t, 5> psqtDet = {};
		std::array<std::uint8_t, 5> psqtDetTax = {};
		std::array<std::uint8_t, 5> psqtDetBus = {};
		std::array<std::uint8_t, 5> psqtDetUnd = {};
	};

	Evaluation(const Board& board) noexcept;

	Value evaluate_random_walk(EvaluationAuxiliary& aux, const Position& pos) const;
	Value eval_random_walk_f(EvaluationAuxiliary& aux, const Position& pos) const;
	Value eval_random_walk_d(EvaluationAuxiliary& aux, const Position& pos) const;

	Value evaluate_targeted_walk(EvaluationAuxiliary& aux, const Position& pos) const;
	Value eval_targeted_walk_f(EvaluationAuxiliary& aux, const Position& pos) const;
	Value eval_targeted_walk_d(EvaluationAuxiliary& aux, const Position& pos) const;

	Value evaluate_random(EvaluationAuxiliary& aux, const Position& pos) const;
	Value eval_random_f(EvaluationAuxiliary& aux, const Position& pos) const;
	Value eval_random_d(EvaluationAuxiliary& aux, const Position& pos) const;

	Value evaluate_avg_dist(EvaluationAuxiliary& aux, const Position& pos) const;
	Value eval_avg_dist_f(EvaluationAuxiliary& aux, const Position& pos) const;
	Value eval_avg_dist_d(EvaluationAuxiliary& aux, const Position& pos) const;

	unsigned current_dist(const Position& pos) const noexcept;
	unsigned dist_after(const Position& pos, Move m) const noexcept;
	unsigned dist_under_fpos(const Position& pos, std::uint8_t fPos) const noexcept;

	unsigned current_min_dist(const Position& pos) const noexcept;
	unsigned min_dist_after(const Position& pos, Move m) const noexcept;
	unsigned min_dist_under_fpos(const Position& pos, std::uint8_t fPos) const noexcept;

	unsigned fast_dist_after(const Position& pos, Move m) const noexcept;
	unsigned fast_min_dist_after(const Position& pos, Move m) const;

	struct DistInfo {
	public:
		unsigned minimum;
		unsigned sum;
	};

	DistInfo exact_dist_info_after(const Position& pos, Move m) const;
#ifdef POSITION_ALTERNATIVES
	DistInfo altpos_dist_info_after(const Position& pos, Move m) const;
#endif

	Trace trace_full(const Position& pos) const;

private:
	template <Player Det>
	std::uint8_t get_dist(const Position& pos) const noexcept;

	template <Player Det>
	std::uint8_t get_dist(const Position& pos, Move m) const;

	template <Player Det>
	std::uint8_t get_dist(const Position& pos, std::uint8_t fPos) const noexcept;

	template <Player Det>
	std::uint8_t get_fast_dist(const Position& pos) const noexcept;

	template <Player Det>
	std::uint8_t get_fast_dist(const Position& pos, Move m) const noexcept;

	template <Player Det>
	std::uint8_t get_fast_dist(const Position& pos, std::uint8_t fPos) const noexcept;

	template <Player Det>
	DetTrace get_single_det_trace(const Position& pos) const;

	std::array<DetTrace, 5> get_det_trace(const Position& pos) const;

	std::array<float, 4> get_dist_trace(const Position& pos) const;

	const Board& board;
};

std::ostream& operator<<(std::ostream& os, const Evaluation::Trace& trace);
std::istream& operator>>(std::istream& is, Evaluation::Trace& trace);
