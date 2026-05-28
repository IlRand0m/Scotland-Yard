#pragma once
#include <cstdint>

#include <array>
#include <optional>

#include "ContinuationHistory.h"
#include "Move.h"
#include "PVArr.h"
#include "Value.h"


namespace Search {
	class Stack {
	public:
		Stack() noexcept;
		Stack(const Stack&) noexcept;
		Stack(Stack&&) noexcept;
		Stack& operator=(const Stack&) noexcept;
		Stack& operator=(Stack&&) noexcept;
		~Stack() noexcept;

		std::optional<PVIter> pv{ std::nullopt };
		ContinuationSubHistory* contHist{ nullptr };
		Move currentMove{ Move::NoneTag{} };
		Value staticEval{ Values::None };
		std::int64_t statScore{ 0 };
		int moveCount{ 0 };
		int ply{ 0 };
		int cutoffCnt{ 0 };
		int reduction{ 0 };
		bool ttPV{ false };
		bool ttHit{ false };
		bool isTTMove{ false };
		bool isPvNode{ false };
	};

	using StackArr = std::array<Stack, 64>;
	using StackIter = StackArr::iterator;
}
