#pragma once
#include <cstdint>

#include <array>
#include <vector>

#include "ButterflyHistory.h"
#include "ContinuationHistory.h"
#include "LowPlyHistory.h"
#include "Move.h"


class Evaluation;
class Position;


namespace MovePick {


	struct MoveEval {
	public:
		MoveEval() noexcept;
		MoveEval(const MoveEval&) noexcept;
		MoveEval(MoveEval&&) noexcept;
		MoveEval& operator=(const MoveEval&) noexcept;
		MoveEval& operator=(MoveEval&&) noexcept;
		~MoveEval() noexcept;

		MoveEval(Move move, std::int64_t ev) noexcept;

		Move m;
		std::int64_t eval;
	};

	class Regular {
	public:
		Regular() = delete;
		Regular(const Evaluation& eval, const Position& pos, const Move* ttMove,
				const ButterflyHistory* bh,
				const LowPlyHistory* lph,
				const std::array<const ContinuationSubHistory*, 6>* ch,
				const Move* counterMove,
				int ply,
				bool isTF);
		Regular(const Regular&) = delete;
		Regular(Regular&&) = delete;
		Regular& operator=(const Regular&) = delete;
		Regular& operator=(Regular&&) = delete;
		~Regular() noexcept;

		Move next_move(bool skipQuiets);

	private:
		std::int64_t score(const Move& m, int ply) const;

		std::vector<MoveEval> moves{};
		const Evaluation& eval;
		const Position& pos;
		const ButterflyHistory* bh{ nullptr };
		const LowPlyHistory* lph{ nullptr };
		const std::array<const ContinuationSubHistory*, 6>* ch{ nullptr };
		Move ttMove{  };
		Move counterMove{  };
		int ply{ 0 };
		unsigned currentSumDist{ 0 };
		unsigned currentMinDist{ 0 };
		bool isTF{ false };
		bool hasTTMove{ false };
		bool hasCounterMove{ false };
		bool doneTTMove{ false };
		bool doneCounterMove{ false };
		bool doneMoveGen{ false };
		bool doneCurrentDist{ false };
	};

	class Quiet {
	public:
		Quiet() = delete;
		Quiet(const Evaluation& eval, const Position& pos, const Move* ttMove,
				const ButterflyHistory* bh,
				const LowPlyHistory* lph,
				const std::array<const ContinuationSubHistory*, 6>* ch,
				const Move* counterMove,
				int ply,
				bool isTF);
		Quiet(const Quiet&) = delete;
		Quiet(Quiet&&) = delete;
		Quiet& operator=(const Quiet&) = delete;
		Quiet& operator=(Quiet&&) = delete;
		~Quiet() noexcept;

		Move next_move();

	private:
		std::int64_t score(const Move& m) const;
		bool improves_dist(Move m) const;

		std::vector<MoveEval> moves{};
		const Evaluation& eval;
		const Position& pos;
		const ButterflyHistory* bh{ nullptr };
		const LowPlyHistory* lph{ nullptr };
		const std::array<const ContinuationSubHistory*, 6>* ch{ nullptr };
		Move ttMove{  };
		Move counterMove{  };
		int ply{ 0 };
		bool isTF{ false };
		bool hasTTMove{ false };
		bool hasCounterMove{ false };
		bool doneTTMove{ false };
		bool doneCounterMove{ false };
		bool doneMoveGen{ false };
	};
}
