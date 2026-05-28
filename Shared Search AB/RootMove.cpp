#include "pch.h"

#include "RootMove.h"

#include <cstdint>

#include <vector>

#include <gsl/span>

#include "Move.h"
#include "MoveGen.h"
#include "PVArr.h"
#include "Position.h"
#include "ProbeResult.h"
#include "TranspositionTable.h"
#include "Value.h"


namespace Search {
	RootMove::RootMove() noexcept = default;
	RootMove::RootMove(const RootMove&) noexcept = default;
	RootMove::RootMove(RootMove&&) noexcept = default;
	RootMove& RootMove::operator=(const RootMove&) noexcept = default;
	RootMove& RootMove::operator=(RootMove&&) noexcept = default;
	RootMove::~RootMove() noexcept = default;


	RootMove::RootMove(Move m) : m_pv{ m } {}

	gsl::span<const Move> RootMove::pv() const noexcept {
		return m_pv;
	}

	Value RootMove::value() const noexcept {
		return m_value;
	}

	Value RootMove::prevValue() const noexcept {
		return m_prevValue;
	}

	int RootMove::selDepth() const noexcept {
		return m_selDepth;
	}

	void RootMove::set_value(Value value) noexcept {
		m_value = value;
	}

	void RootMove::set_selDepth(int selDepth) noexcept {
		m_selDepth = selDepth;
	}

	void RootMove::write_pv(PVIter begin) {
		m_pv.resize(1);
		while (begin->not_null()) {
			m_pv.push_back(*begin++);
		}
	}

	void RootMove::set_pv(gsl::span<const Move> moves) {
		m_pv.assign_range(moves);
	}

	bool RootMove::extract_ponder_from_tt(const Position& pos, const TranspositionTable& tt) {
		if (!m_pv.front().not_null()) {
			return false;
		}
		const Position childNode{ pos.do_move(m_pv.front()) };
		const ProbeResult pr{ tt.probe(childNode) };
		if (pr.data.has_value()) {
			const Move ttMove{ pr.data->m_move };
			const std::vector<Move> moves{ MoveGen::moves(childNode) };
			const auto iter{ std::find(moves.begin(), moves.end(), ttMove) };
			if (iter != moves.end()) {
				m_pv.push_back(ttMove);
			}
		}
		return m_pv.size() > 1;
	}

	void RootMove::update_prev_value() noexcept {
		m_prevValue = m_value;
	}

	void RootMove::update(Value value, int sd, PVIter pv) {
		m_value = value;
		m_selDepth = sd;
		m_pv.resize(1);
		while (pv->not_null()) {
			m_pv.push_back(*pv++);
		}
	}

	void RootMove::update_stats(std::uint64_t nodes, Value value) noexcept {
		m_effort += nodes;

		m_avgValue = m_avgValue != -Values::Infinite ? (value + m_avgValue) / 2 : value;

		m_meanSqrValue = m_meanSqrValue != -Values::Infinite
			? (value * abs(value) + m_meanSqrValue) / 2
			: value * abs(value);
	}

	Value RootMove::syi_value() const noexcept {
		return m_syiValue;
	}

	Value RootMove::average_value() const noexcept {
		return m_avgValue == -Values::Infinite ? Values::Zero : m_avgValue;
	}

	Value RootMove::mean_squared_value() const noexcept {
		return m_meanSqrValue == -Values::Infinite ? Values::Zero : m_meanSqrValue;
	}

	void RootMove::set_syi_value(Value val) noexcept {
		m_syiValue = val;
	}

	bool RootMove::is_lowerBound() const noexcept {
		return scoreLowerbound;
	}

	bool RootMove::is_upperBound() const noexcept {
		return scoreUpperbound;
	}

	bool RootMove::operator<(const RootMove& o) const noexcept {
		if (m_value != -Values::Infinite) {
			if (o.m_value != -Values::Infinite) {
				return m_value > o.m_value;
			} else {
				return true;
			}
		} else {
			if (o.m_value != -Values::Infinite) {
				return false;
			} else {
				return m_prevValue > o.m_prevValue;
			}
		}
	}

	bool RootMove::operator==(const Move& o) const noexcept {
		return m_pv.front() == o;
	}
}
