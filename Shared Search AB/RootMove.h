#pragma once
#include <cstdint>

#include <vector>

#include <gsl/span>

#include "Move.h"
#include "PVArr.h"
#include "Value.h"


class Position;
class TranspositionTable;


namespace Search {
	class Worker;


	class RootMove {
	public:
		RootMove() noexcept;
		RootMove(const RootMove&) noexcept;
		RootMove(RootMove&&) noexcept;
		RootMove& operator=(const RootMove&) noexcept;
		RootMove& operator=(RootMove&&) noexcept;
		~RootMove() noexcept;

		explicit RootMove(Move m);

		gsl::span<const Move> pv() const noexcept;
		Value value() const noexcept;
		Value prevValue() const noexcept;
		int selDepth() const noexcept;

		void set_value(Value value) noexcept;
		void set_selDepth(int selDepth) noexcept;
		void write_pv(PVIter begin);
		void set_pv(gsl::span<const Move> moves);

		bool extract_ponder_from_tt(const Position& pos, const TranspositionTable& tt);

		void update_prev_value() noexcept;
		void update(Value value, int sd, PVIter pv);
		void update_stats(std::uint64_t nodes, Value value) noexcept;

		Value syi_value() const noexcept;
		Value average_value() const noexcept;
		Value mean_squared_value() const noexcept;

		void set_syi_value(Value val) noexcept;

		bool is_lowerBound() const noexcept;
		bool is_upperBound() const noexcept;

		bool operator<(const RootMove& o) const noexcept;
		bool operator==(const Move& o) const noexcept;

		friend class Search::Worker;

	private:
		std::vector<Move> m_pv{};
		std::uint64_t m_effort = 0;
		Value m_value{ -Values::Infinite };
		Value m_prevValue{ -Values::Infinite };
		Value m_syiValue{ -Values::Infinite };
		Value m_avgValue{ -Values::Infinite };
		Value m_meanSqrValue{ -Values::Infinite };
		int m_selDepth = 0;
		bool scoreLowerbound = false;
		bool scoreUpperbound = false;
	};

	using RootMoves = std::vector<RootMove>;
}
