#include "pch.h"

#include "Evaluation.h"

#include <cmath>
#include <cstdint>

#include <algorithm>
#include <array>
#include <iosfwd>
#include <istream>
#include <ostream>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

#include "Board.h"
#include "Card.h"
#include "ConditionCheck.h"
#include "DetPSQT.h"
#include "Exceptions.h"
#include "FugPSQT.h"
#include "Move.h"
#include "MoveGen.h"
#include "MoveGenDet.h"
#include "OmegaException.h"
#include "Player.h"
#include "Position.h"
#include "State.h"
#include "Value.h"
#include "util.h"

#ifdef POSITION_ALTERNATIVES
#include "AltPosHelper.h"
#include "AltPosIterator.h"
#endif


/*
namespace {
	/// Static Evaluation of a Position
	/// 
	/// The search already splits up over possible alternative positions of fug. This means we can
	/// mostly ignore the location of individual detectives in relation to any particular alternative.
	/// Instead, this function focuses only on the amount of possible alternative positions and the
	/// actual location of fug.
	/// This function also imparts an arbitrary ordering on the detectives: in order of static distance,
	/// ascending.
	/// Dets not in the game are stored as having 0 distance but ordered last anyway.
	/// This is possible because this function cannot be called on Positions that are finished.
	/// Ties are simply resolved by regular numbering of dets.
	/// 
	/// 
	/// For now, no adequate evaluation function exists. As a replacement, we just simulate 1000
	/// randomly played games. From the resulting percentage of wins we can create a synthetic evaluation.
	/// This is not deterministic (and slow), but at least it is the most accurate to the position.
	/// 



	static inline constexpr std::array<float, 6> SumDistRealFugDetMults = { { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f } };
	static inline constexpr std::array<float, 6> SumDistRealFugDetConsts = { { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } };
	static inline constexpr std::array<float, 2> MinDistRealFugDetMults = { { 1.0f, 0.0f } };
	static inline constexpr std::array<float, 2> MinDistRealFugDetConsts = { { 1.0f, 1.0f } };
	static inline constexpr float SumDistFugDetMult{ 1.0f };
	static inline constexpr float MinDistFugDetMult{ 1.0f };
	static inline constexpr float SumDistDetDetMult{ 1.0f };
	static inline constexpr float MinDistDetDetMult{ 1.0f };
	static inline constexpr float CardTaxFugMult{ 1.0f };
	static inline constexpr float CardBusFugMult{ 2.0f };
	static inline constexpr float CardUndFugMult{ 3.0f };
	static inline constexpr float CardBlaFugMult{ 4.0f };
	static inline constexpr float CardDouFugMult{ 5.0f };
	static inline constexpr float CardTaxDetMult{ -1.0f };
	static inline constexpr float CardBusDetMult{ -2.0f };
	static inline constexpr float CardUndDetMult{ -3.0f };
	static inline constexpr float DetNoMovesMult{ 1.0f };
	static inline constexpr float PsqtFugMult{ 1.0f };
	static inline constexpr float PsqtDetMult{ -1.0f };
	static inline constexpr std::int64_t AmountDetMult{ 1 };
	static inline constexpr float PhaseMult{ 1.0f };
	static inline constexpr float PossibilityMult{ 1.0f };
	static inline constexpr std::int64_t CurrentTurnMult{ 1 };
	static inline constexpr std::int64_t ConstantOffset{ 1 };


	//split real fug-det-dist into mod 255 brackets
	//use sums instead of average for altpot dists and try again	NOPE do avg again!

	//keep det-det-dist as is
	//min dist seems really linear

	//fug tax: less than 4 is real bad, 4-44 roughly constant, 45 real good
	//fug bus: roughly linear 0-23, after that spiky, 31 real good
	//fug und: constant 0-8, then big bump (gets more linear with higher exponent, maybe do ^6?)
	//fug bla: inconclusive, somehow negative correlation
	//fug dou: inconclusive, somehow v-shaped (maybe only having 1 means already being in a tough spot?)

	//det tax: inconclusive, too much noise. slightly negative though, which is good
	//det bus: mostly constant with bump at lower numbers, but dip at very low
	//det und: downward pretty linear

	//det no move: weirdly w-shaped? no need to square!

	//psqt fug: very constant with many (negative) outliers
	//psqt det: also very constant, small spike at low values
	//-> either drop or really change psqt!

	//amount dets: nicely linear IGNORE WHEN SPLITTING THE FUNCTION

	//phase: somewhat increasing correlation BUT SIGN CHANGES EVERY TURN at least, but keep squared

	//altpos: inconclusive, mostly constant. remove negative offset, maybe square

	//turn: only 2 states, must be linear (and it is!)


	float fake_sqrt(float x) noexcept {
		return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x)));
	}


	/// @brief This evaluates distance between fugitive and chasing detectives.
	/// A large distance is good for the fugitive, as it represents more time
	/// until caught.
	/// This also averages the distances over all possible fugitive positions.
	/// @param pos Position to evaluate
	/// @return Evaluation of the position
	std::int64_t dist_fug_dets(const Position& pos) {
		std::int32_t realSum{ 0 };
		std::int32_t realMin{ 0 };

		{
			const std::int32_t d1{ get_dist<Player::D1>(pos) };
			realSum = d1;
			realMin = d1;

			const std::int32_t d2{ get_dist<Player::D2>(pos) };
			realSum += d2;
			realMin = std::min(realMin, d2);

			const std::int32_t d3{ get_dist<Player::D3>(pos) };
			realSum += d3;
			realMin = std::min(realMin, d3);

			if (pos.det_amount() > 3) {
				const std::int32_t d4{ get_dist<Player::D4>(pos) };
				realSum += d4;
				realMin = std::min(realMin, d4);

				if (pos.det_amount() > 4) {
					const std::int32_t d5{ get_dist<Player::D5>(pos) };
					realSum += d5;
					realMin = std::min(realMin, d5);
				}
			}
		}

		std::int32_t accSum{ 0 };
		std::int32_t accMin{ 0 };

		for (const std::uint8_t altPos : pos.alt_pos()) {
			std::int32_t sum{ 0 };
			std::int32_t min{ 0 };

			const std::int32_t d1{ get_dist<Player::D1>(pos, altPos) };
			sum = d1;
			min = d1;

			const std::int32_t d2{ get_dist<Player::D2>(pos, altPos) };
			sum += d2;
			min = std::min(min, d2);

			const std::int32_t d3{ get_dist<Player::D3>(pos, altPos) };
			sum += d3;
			min = std::min(min, d3);

			if (pos.det_amount() > 3) {
				const std::int32_t d4{ get_dist<Player::D4>(pos, altPos) };
				sum += d4;
				min = std::min(min, d4);

				if (pos.det_amount() > 4) {
					const std::int32_t d5{ get_dist<Player::D5>(pos, altPos) };
					sum += d5;
					min = std::min(min, d5);
				}
			}

			accSum += sum;
			accMin += min;
		}

		float acc{ 0.0f };

		const std::int32_t realSumBucket{ realSum / 255 };
		acc += SumDistRealFugDetMults.at(realSumBucket) * (realSum % 255) + SumDistRealFugDetConsts.at(realSumBucket);

		const std::int32_t realMinBucket{ realMin / 255 };
		acc += MinDistRealFugDetMults.at(realMinBucket) * (realSum % 255) + MinDistRealFugDetConsts.at(realMinBucket);

		return intrinsic::llround(acc + SumDistFugDetMult * accSum + MinDistFugDetMult * accMin);
	}

	/// trace evaluation of distance between fugitive and detectives
	void trace_dist_fug_dets(std::ostream& os, const Position& pos) {
		std::int32_t realSum{ 0 };
		std::int32_t realMin{ 0 };

		{
			const std::int32_t d1{ get_dist<Player::D1>(pos) };
			realSum = d1;
			realMin = d1;

			const std::int32_t d2{ get_dist<Player::D2>(pos) };
			realSum += d2;
			realMin = std::min(realMin, d2);

			const std::int32_t d3{ get_dist<Player::D3>(pos) };
			realSum += d3;
			realMin = std::min(realMin, d3);

			if (pos.det_amount() > 3) {
				const std::int32_t d4{ get_dist<Player::D4>(pos) };
				realSum += d4;
				realMin = std::min(realMin, d4);

				if (pos.det_amount() > 4) {
					const std::int32_t d5{ get_dist<Player::D5>(pos) };
					realSum += d5;
					realMin = std::min(realMin, d5);
				}
			}
		}

		std::int64_t accSum{ 0 };
		std::int64_t accMin{ 0 };

		for (const std::uint8_t altPos : pos.alt_pos()) {
			std::int32_t sum{ 0 };
			std::int32_t min{ 0 };

			const std::int32_t d1{ get_dist<Player::D1>(pos, altPos) };
			sum = d1;
			min = d1;

			const std::int32_t d2{ get_dist<Player::D2>(pos, altPos) };
			sum += d2;
			min = std::min(min, d2);

			const std::int32_t d3{ get_dist<Player::D3>(pos, altPos) };
			sum += d3;
			min = std::min(min, d3);

			if (pos.det_amount() > 3) {
				const std::int32_t d4{ get_dist<Player::D4>(pos, altPos) };
				sum += d4;
				min = std::min(min, d4);

				if (pos.det_amount() > 4) {
					const std::int32_t d5{ get_dist<Player::D5>(pos, altPos) };
					sum += d5;
					min = std::min(min, d5);
				}
			}

			accSum += sum;
			accMin += min;
		}

		os << (realSum < 1 * 255 ? realSum : 0)
			<< '\t' << (1 * 255 <= realSum && realSum < 2 * 255 ? realSum - 1 * 255 : 0)
			<< '\t' << (2 * 255 <= realSum && realSum < 3 * 255 ? realSum - 2 * 255 : 0)
			<< '\t' << (3 * 255 <= realSum && realSum < 4 * 255 ? realSum - 3 * 255 : 0)
			<< '\t' << (4 * 255 <= realSum && realSum < 5 * 255 ? realSum - 4 * 255 : 0)
			<< '\t' << (realSum < 1 * 255 ? 1 : 0)
			<< '\t' << (1 * 255 <= realSum && realSum < 2 * 255 ? 1 : 0)
			<< '\t' << (2 * 255 <= realSum && realSum < 3 * 255 ? 1 : 0)
			<< '\t' << (3 * 255 <= realSum && realSum < 4 * 255 ? 1 : 0)
			<< '\t' << (4 * 255 <= realSum && realSum < 5 * 255 ? 1 : 0)
			<< '\t' << (5 * 255 <= realSum && realSum < 6 * 255 ? 1 : 0)
			<< '\t' << (realMin < 1 * 255 ? realMin : 0)
			<< '\t' << (realMin < 1 * 255 ? 1 : 0)
			<< '\t' << (1 * 255 <= realMin && realMin < 2 * 255 ? 1 : 0)
			<< '\t' << accSum
			<< '\t' << accMin
			<< '\t';
	}


	// this evaluates distance between every detective
	// a large distance is bad for fugitive
	// as it represents detectives being spread out over the board and not clumped up
	std::int64_t dist_dets_dets(const Position& pos) {
		std::int32_t sum{ 0 };
		std::int32_t min{ 0 };

		const std::int32_t d12{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D2>()) };
		const std::int32_t d13{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D3>()) };
		const std::int32_t d23{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D3>()) };
		sum = d12;
		min = d12;
		sum += d13;
		min = std::min(min, d13);
		sum += d23;
		min = std::min(min, d23);

		if (pos.det_amount() > 3) {
			const std::int32_t d14{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D4>()) };
			const std::int32_t d24{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D4>()) };
			const std::int32_t d34{ Board::get_distance(pos.pos<Player::D3>(), pos.pos<Player::D4>()) };
			sum += d14;
			min = std::min(min, d14);
			sum += d24;
			min = std::min(min, d24);
			sum += d34;
			min = std::min(min, d34);

			if (pos.det_amount() > 4) {
				const std::int32_t d15{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D5>()) };
				const std::int32_t d25{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D5>()) };
				const std::int32_t d35{ Board::get_distance(pos.pos<Player::D3>(), pos.pos<Player::D5>()) };
				const std::int32_t d45{ Board::get_distance(pos.pos<Player::D4>(), pos.pos<Player::D5>()) };
				sum += d15;
				min = std::min(min, d15);
				sum += d25;
				min = std::min(min, d25);
				sum += d35;
				min = std::min(min, d35);
				sum += d45;
				min = std::min(min, d45);
			}
		}

		return intrinsic::llround(SumDistDetDetMult * sum + MinDistDetDetMult * min);

		//float acc{ 0.0f };

		//const std::int32_t d12{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D2>()) };
		//const std::int32_t d13{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D3>()) };
		//const std::int32_t d23{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D3>()) };
		//acc += fake_sqrt(static_cast<float>(16 * d12)) - 8;
		//acc += fake_sqrt(static_cast<float>(16 * d13)) - 8;
		//acc += fake_sqrt(static_cast<float>(16 * d23)) - 8;

		//if (pos.det_amount() > 3) {
		//	const std::int32_t d14{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D4>()) };
		//	const std::int32_t d24{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D4>()) };
		//	const std::int32_t d34{ Board::get_distance(pos.pos<Player::D3>(), pos.pos<Player::D4>()) };
		//	acc += fake_sqrt(static_cast<float>(16 * d14)) - 8;
		//	acc += fake_sqrt(static_cast<float>(16 * d24)) - 8;
		//	acc += fake_sqrt(static_cast<float>(16 * d34)) - 8;

		//	if (pos.det_amount() > 4) {
		//		const std::int32_t d15{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D5>()) };
		//		const std::int32_t d25{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D5>()) };
		//		const std::int32_t d35{ Board::get_distance(pos.pos<Player::D3>(), pos.pos<Player::D5>()) };
		//		const std::int32_t d45{ Board::get_distance(pos.pos<Player::D4>(), pos.pos<Player::D5>()) };
		//		acc += fake_sqrt(static_cast<float>(16 * d15)) - 8;
		//		acc += fake_sqrt(static_cast<float>(16 * d25)) - 8;
		//		acc += fake_sqrt(static_cast<float>(16 * d35)) - 8;
		//		acc += fake_sqrt(static_cast<float>(16 * d45)) - 8;
		//	}
		//}

		//return intrinsic::llround(DistDetDetMult * acc);
	}

	/// trace evaluation of distance between detectives
	void trace_dist_dets_dets(std::ostream& os, const Position& pos) {
		std::int32_t sum{ 0 };
		std::int32_t min{ 0 };

		const std::int32_t d12{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D2>()) };
		const std::int32_t d13{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D3>()) };
		const std::int32_t d23{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D3>()) };
		sum = d12;
		min = d12;
		sum += d13;
		min = std::min(min, d13);
		sum += d23;
		min = std::min(min, d23);

		if (pos.det_amount() > 3) {
			const std::int32_t d14{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D4>()) };
			const std::int32_t d24{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D4>()) };
			const std::int32_t d34{ Board::get_distance(pos.pos<Player::D3>(), pos.pos<Player::D4>()) };
			sum += d14;
			min = std::min(min, d14);
			sum += d24;
			min = std::min(min, d24);
			sum += d34;
			min = std::min(min, d34);

			if (pos.det_amount() > 4) {
				const std::int32_t d15{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D5>()) };
				const std::int32_t d25{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D5>()) };
				const std::int32_t d35{ Board::get_distance(pos.pos<Player::D3>(), pos.pos<Player::D5>()) };
				const std::int32_t d45{ Board::get_distance(pos.pos<Player::D4>(), pos.pos<Player::D5>()) };
				sum += d15;
				min = std::min(min, d15);
				sum += d25;
				min = std::min(min, d25);
				sum += d35;
				min = std::min(min, d35);
				sum += d45;
				min = std::min(min, d45);
			}
		}

		os << sum << '\t' << min << '\t';
	}


	// this evaluates currently held cards of each player
	// having many cards is good for each player
	// as it means more ways to move
	std::int64_t card(const Position& pos) {
		const std::int32_t fTax{ pos.card<Player::F, Card::Taxi>() };
		const std::int32_t fBus{ pos.card<Player::F, Card::Bus>() };
		const std::int32_t fUnd{ pos.card<Player::F, Card::Underground>() };
		const std::int32_t fBla{ pos.card<Player::F, Card::Black>() };
		const std::int32_t fDou{ pos.card<Player::F, Card::Double>() };

		std::int32_t dTax{ pos.card<Player::D1, Card::Taxi>() };
		std::int32_t dBus{ pos.card<Player::D1, Card::Bus>() };
		std::int32_t dUnd{ pos.card<Player::D1, Card::Underground>() };
		dTax += pos.card<Player::D2, Card::Taxi>();
		dBus += pos.card<Player::D2, Card::Bus>();
		dUnd += pos.card<Player::D2, Card::Underground>();
		dTax += pos.card<Player::D3, Card::Taxi>();
		dBus += pos.card<Player::D3, Card::Bus>();
		dUnd += pos.card<Player::D3, Card::Underground>();

		if (pos.det_amount() > 3) {
			dTax += pos.card<Player::D4, Card::Taxi>();
			dBus += pos.card<Player::D4, Card::Bus>();
			dUnd += pos.card<Player::D4, Card::Underground>();
			if (pos.det_amount() > 4) {
				dTax += pos.card<Player::D5, Card::Taxi>();
				dBus += pos.card<Player::D5, Card::Bus>();
				dUnd += pos.card<Player::D5, Card::Underground>();
			}
		}

		return intrinsic::llround(CardTaxFugMult * fTax +
									CardBusFugMult * fBus +
									CardUndFugMult * fUnd +
									CardBlaFugMult * fBla +
									CardDouFugMult * fDou +
									CardTaxDetMult * dTax +
									CardBusDetMult * dBus +
									CardUndDetMult * dUnd);


		//int accFug{ 0 };

		//accFug += f_cards_val(pos.card<Player::F, Card::Taxi>(), pos.card<Player::F, Card::Bus>(),
		//					  pos.card<Player::F, Card::Underground>(), pos.card<Player::F, Card::Black>(),
		//					  pos.card<Player::F, Card::Double>());

		//int accDet{ 0 };

		//accDet += d_cards_val(pos.card<Player::D1, Card::Taxi>(), pos.card<Player::D1, Card::Bus>(), pos.card<Player::D1, Card::Underground>());
		//accDet += d_cards_val(pos.card<Player::D2, Card::Taxi>(), pos.card<Player::D2, Card::Bus>(), pos.card<Player::D2, Card::Underground>());
		//accDet += d_cards_val(pos.card<Player::D3, Card::Taxi>(), pos.card<Player::D3, Card::Bus>(), pos.card<Player::D3, Card::Underground>());
		//if (pos.det_amount() > 3) {
		//	accDet += d_cards_val(pos.card<Player::D4, Card::Taxi>(), pos.card<Player::D4, Card::Bus>(), pos.card<Player::D4, Card::Underground>());
		//	if (pos.det_amount() > 4) {
		//		accDet += d_cards_val(pos.card<Player::D5, Card::Taxi>(), pos.card<Player::D5, Card::Bus>(), pos.card<Player::D5, Card::Underground>());
		//	}
		//}

		//return intrinsic::llround(CardFugMult * accFug + CardDetMult * accDet);
	}

	/// trace evaluation of cards
	void trace_card(std::ostream& os, const Position& pos) {
		const std::int32_t fTax{ pos.card<Player::F, Card::Taxi>() };
		const std::int32_t fBus{ pos.card<Player::F, Card::Bus>() };
		const std::int32_t fUnd{ pos.card<Player::F, Card::Underground>() };
		const std::int32_t fBla{ pos.card<Player::F, Card::Black>() };
		const std::int32_t fDou{ pos.card<Player::F, Card::Double>() };

		std::int32_t dTax{ pos.card<Player::D1, Card::Taxi>() };
		std::int32_t dBus{ pos.card<Player::D1, Card::Bus>() };
		std::int32_t dUnd{ pos.card<Player::D1, Card::Underground>() };
		dTax += pos.card<Player::D2, Card::Taxi>();
		dBus += pos.card<Player::D2, Card::Bus>();
		dUnd += pos.card<Player::D2, Card::Underground>();
		dTax += pos.card<Player::D3, Card::Taxi>();
		dBus += pos.card<Player::D3, Card::Bus>();
		dUnd += pos.card<Player::D3, Card::Underground>();

		if (pos.det_amount() > 3) {
			dTax += pos.card<Player::D4, Card::Taxi>();
			dBus += pos.card<Player::D4, Card::Bus>();
			dUnd += pos.card<Player::D4, Card::Underground>();
			if (pos.det_amount() > 4) {
				dTax += pos.card<Player::D5, Card::Taxi>();
				dBus += pos.card<Player::D5, Card::Bus>();
				dUnd += pos.card<Player::D5, Card::Underground>();
			}
		}

		os << fTax << '\t' << fBus << '\t' << fUnd << '\t' << fBla << '\t' << fDou << '\t' << dTax << '\t' << dBus << '\t' << dUnd << '\t';
	}


	// this evaluates how many detectives can move at all
	// a high number is bad for fugitive
	// as it means more people who could block the way
	std::int64_t detMovesVal(const Position& pos) {
		const int detsWithoutMoves{ static_cast<int>(pos.det_amount()) - static_cast<int>(MoveGen::Det::amount_dets_with_moves(pos)) };
		return intrinsic::llround(DetNoMovesMult * detsWithoutMoves * detsWithoutMoves);
	}

	/// trace evaluation of detectives with no moves
	void trace_detMovesVal(std::ostream& os, const Position& pos) {
		const int detsWithoutMoves{ static_cast<int>(pos.det_amount()) - static_cast<int>(MoveGen::Det::amount_dets_with_moves(pos)) };

		os << (detsWithoutMoves * detsWithoutMoves) << '\t';
	}


	// this evaluates currently held position of each player
	// having a position with many possible moves is good for each player
	// as it means more ways to move
	std::int64_t psqt(const Position& pos) {
		int accFug{ 0 };

		accFug += f_psqt_val(pos.pos<Player::F>(), pos.card<Player::F, Card::Taxi>(),
							 pos.card<Player::F, Card::Bus>(), pos.card<Player::F, Card::Underground>(),
							 pos.card<Player::F, Card::Black>(), pos.card<Player::F, Card::Double>());

		int accDet{ 0 };

		accDet += d_psqt_val(pos.pos<Player::D1>(), pos.card<Player::D1, Card::Taxi>(), pos.card<Player::D1, Card::Bus>(), pos.card<Player::D1, Card::Underground>());
		accDet += d_psqt_val(pos.pos<Player::D2>(), pos.card<Player::D2, Card::Taxi>(), pos.card<Player::D2, Card::Bus>(), pos.card<Player::D2, Card::Underground>());
		accDet += d_psqt_val(pos.pos<Player::D3>(), pos.card<Player::D3, Card::Taxi>(), pos.card<Player::D3, Card::Bus>(), pos.card<Player::D3, Card::Underground>());
		if (pos.det_amount() > 3) {
			accDet += d_psqt_val(pos.pos<Player::D4>(), pos.card<Player::D4, Card::Taxi>(), pos.card<Player::D4, Card::Bus>(), pos.card<Player::D4, Card::Underground>());
			if (pos.det_amount() > 4) {
				accDet += d_psqt_val(pos.pos<Player::D5>(), pos.card<Player::D5, Card::Taxi>(), pos.card<Player::D5, Card::Bus>(), pos.card<Player::D5, Card::Underground>());
			}
		}

		return intrinsic::llround(PsqtFugMult * accFug + PsqtDetMult * accDet);
	}

	/// trace evaluation of position of players
	void trace_psqt(std::ostream& os, const Position& pos) {
		int accFug{ 0 };

		accFug += f_psqt_val(pos.pos<Player::F>(), pos.card<Player::F, Card::Taxi>(),
							 pos.card<Player::F, Card::Bus>(), pos.card<Player::F, Card::Underground>(),
							 pos.card<Player::F, Card::Black>(), pos.card<Player::F, Card::Double>());

		int accDet{ 0 };

		accDet += d_psqt_val(pos.pos<Player::D1>(), pos.card<Player::D1, Card::Taxi>(), pos.card<Player::D1, Card::Bus>(), pos.card<Player::D1, Card::Underground>());
		accDet += d_psqt_val(pos.pos<Player::D2>(), pos.card<Player::D2, Card::Taxi>(), pos.card<Player::D2, Card::Bus>(), pos.card<Player::D2, Card::Underground>());
		accDet += d_psqt_val(pos.pos<Player::D3>(), pos.card<Player::D3, Card::Taxi>(), pos.card<Player::D3, Card::Bus>(), pos.card<Player::D3, Card::Underground>());
		if (pos.det_amount() > 3) {
			accDet += d_psqt_val(pos.pos<Player::D4>(), pos.card<Player::D4, Card::Taxi>(), pos.card<Player::D4, Card::Bus>(), pos.card<Player::D4, Card::Underground>());
			if (pos.det_amount() > 4) {
				accDet += d_psqt_val(pos.pos<Player::D5>(), pos.card<Player::D5, Card::Taxi>(), pos.card<Player::D5, Card::Bus>(), pos.card<Player::D5, Card::Underground>());
			}
		}

		os << accFug << '\t' << accDet << '\t';
	}


	// this evaluates how far the game has progressed
	// high progression is good for fugitive
	// as fugitive escapes automatically after fixed number of moves
	std::int64_t phase(const Position& pos) {
		const int p{ pos.get_ply() };
		return intrinsic::llround(PhaseMult * (p * p));
	}

	/// trace evaluation of phase
	void trace_phase(std::ostream& os, const Position& pos) {
		const int p{ pos.get_ply() };

		os << (p * p) << '\t';
	}


	// this evaluates the amount of possible alternate fugitive locations
	// a large value is good for fugitive
	// as it represents more things detectives need to check
	std::int64_t possible_fug_locations(const Position& pos) noexcept {
		const int val{ static_cast<int>(pos.amount_possible_flocations()) - 75 };
		return intrinsic::llround(PossibilityMult * val);
	}

	/// trace evaluation of possibilities
	void trace_possible_fug_locations(std::ostream& os, const Position& pos) {
		const int val{ static_cast<int>(pos.amount_possible_flocations()) - 75 };

		os << val << '\t';
	}


	// plain offset based on whos turn it is
	// used to even out evaluation between turns
	std::int64_t offset(const Position& pos) noexcept {
		return pos.is_tf() ? CurrentTurnMult : -CurrentTurnMult;
	}

	/// trace evaluation of offset
	void trace_offset(std::ostream& os, const Position& pos) {
		os << (pos.is_tf() ? 1 : -1) << '\t';
	}


	// constant offset to balance out other offsets and get better fitting evaluations
	std::int64_t constant() noexcept {
		return ConstantOffset;
	}

	/// trace evaluation of constant offset
	void trace_constant(std::ostream& os) {
		os << 1;
	}


	/// @brief aggregate evaluation function of a position
	/// @param pos Position to evaluate
	/// @return Evaluation of Position, high numbers are good for fugitive, low good for detectives
	Value evaluate_for_fug(const Position& pos) noexcept {
		Value result{ Values::Zero };
		result += dist_fug_dets(pos);
		result += dist_dets_dets(pos);
		result += card(pos);
		result += detMovesVal(pos);
		result += psqt(pos);
		result += phase(pos);
		result += possible_fug_locations(pos);
		result += offset(pos);
		result += constant();
		return result;
	}


	/// @brief This evaluates distance between fugitive and chasing detectives.
	/// A large distance is good for the fugitive, as it represents more time
	/// until caught.
	/// This also averages the distances over all possible fugitive positions.
	/// @tparam AmountDets amount of detectives, in {3, 4, 5}
	/// @tparam Phase phase of the position, in [0, 4]
	/// @param pos Position to evaluate
	/// @return Evaluation of the position
	template <int AmountDets, int Phase>
	std::int64_t dist_fug_dets(const Position& pos);

	template <int AmountDets, int Phase>
	std::int64_t trace_dist_fug_dets(std::ostream& os, const Position& pos);


	template <int AmountDets, int Phase>
	std::int64_t dist_dets_dets(const Position& pos);

	template <int AmountDets, int Phase>
	std::int64_t trace_dist_dets_dets(std::ostream& os, const Position& pos);


	template <int AmountDets, int Phase>
	std::int64_t card(const Position& pos);

	template <int AmountDets, int Phase>
	std::int64_t trace_card(std::ostream& os, const Position& pos);


	template <int AmountDets, int Phase>
	std::int64_t detMovesVal(const Position& pos);

	template <int AmountDets, int Phase>
	std::int64_t trace_detMovesVal(std::ostream& os, const Position& pos);


	template <int AmountDets, int Phase>
	std::int64_t psqt(const Position& pos);

	template <int AmountDets, int Phase>
	std::int64_t trace_psqt(std::ostream& os, const Position& pos);


	template <int AmountDets, int Phase>
	std::int64_t phase(const Position& pos);

	template <int AmountDets, int Phase>
	std::int64_t trace_phase(std::ostream& os, const Position& pos);


	template <int AmountDets, int Phase>
	std::int64_t possible_fug_locations(const Position& pos);

	template <int AmountDets, int Phase>
	std::int64_t trace_possible_fug_locations(std::ostream& os, const Position& pos);


	template <int AmountDets, int Phase>
	std::int64_t offset(const Position& pos);

	template <int AmountDets, int Phase>
	std::int64_t trace_offset(std::ostream& os, const Position& pos);


	template <int AmountDets, int Phase>
	std::int64_t constant();

	template <int AmountDets, int Phase>
	std::int64_t trace_constant(std::ostream& os);


	/// @brief aggregate evaluation function of a position
	/// @tparam AmountDets amount of detectives, in {3, 4, 5}
	/// @tparam Phase phase of the position, in [0, 4]
	/// @param pos Position to evaluate
	/// @return Evaluation of Position, high numbers are good for fugitive, low good for detectives
	template <int AmountDets, int Phase>
	Value evaluate_for_fug(const Position& pos) {
		Value result{ Values::Zero };
		result += dist_fug_dets<AmountDets, Phase>(pos);
		result += dist_dets_dets<AmountDets, Phase>(pos);
		result += card<AmountDets, Phase>(pos);
		result += detMovesVal<AmountDets, Phase>(pos);
		result += psqt<AmountDets, Phase>(pos);
		result += phase<AmountDets, Phase>(pos);
		result += possible_fug_locations<AmountDets, Phase>(pos);
		result += offset<AmountDets, Phase>(pos);
		result += constant<AmountDets, Phase>();
		return result;
	}

	/// Aggregate struct containing all data needed to evaluate a
	/// detective amount/phase pair specific position
	template <int AmountDets, int Phase>
	struct SpecificEval {
	public:
		~SpecificEval() = delete;

		static Value evaluate(const Position& pos);
		static std::string trace(const Position& pos);
	};

	template <>
	struct SpecificEval<3, 0> {
	public:
		~SpecificEval() = delete;

		static Value evaluate(const Position& pos) {
			Value result{ Values::Zero };
			result += dist_fug_dets(pos);
			result += dist_dets_dets(pos);
			result += card(pos);
			result += detMovesVal(pos);
			result += psqt(pos);
			result += phase(pos);
			result += possible_fug_locations(pos);
			result += offset(pos);
			result += constant();
			return result;
		}

		static std::string trace(const Position& pos) {
			std::stringstream ss{};
			trace_dist_fug_dets(ss, pos);
			trace_dist_dets_dets(ss, pos);
			trace_card(ss, pos);
			trace_detMovesVal(ss, pos);
			trace_psqt(ss, pos);
			trace_phase(ss, pos);
			trace_possible_fug_locations(ss, pos);
			trace_offset(ss, pos);
			trace_constant(ss);
			return ss.str();
		}

	private:
		static inline constexpr float DistFugDetRealSum{ 0 };
		static inline constexpr float DistFugDetRealMin{ 0 };
		static inline constexpr float DistFugDetAvgSum{ 0 };
		static inline constexpr float DistFugDetAvgMin{ 0 };
		static inline constexpr float SumDistDetDetMult{ 1.0f };
		static inline constexpr float MinDistDetDetMult{ 1.0f };
		static inline constexpr float CardTaxFugMult{ 1.0f };
		static inline constexpr float CardBusFugMult{ 2.0f };
		static inline constexpr float CardUndFugMult{ 3.0f };
		static inline constexpr float CardBlaFugMult{ 4.0f };
		static inline constexpr float CardDouFugMult{ 5.0f };
		static inline constexpr float CardTaxDetMult{ -1.0f };
		static inline constexpr float CardBusDetMult{ -2.0f };
		static inline constexpr float CardUndDetMult{ -3.0f };
		static inline constexpr float DetNoMovesMult{ 1.0f };
		static inline constexpr float PsqtFugMult{ 1.0f };
		static inline constexpr float PsqtDetMult{ -1.0f };
		static inline constexpr float PhaseMult{ 1.0f };
		static inline constexpr float PossibilityMult{ 1.0f };
		static inline constexpr std::int64_t CurrentTurnMult{ 1 };
		static inline constexpr std::int64_t ConstantOffset{ 1 };


		static std::int64_t dist_fug_dets(const Position& pos) {
			std::int32_t realSum{ 0 };
			std::int32_t realMin{ 0 };

			{
				const std::int32_t d1{ get_dist<Player::D1>(pos) };
				realSum = d1;
				realMin = d1;

				const std::int32_t d2{ get_dist<Player::D2>(pos) };
				realSum += d2;
				realMin = std::min(realMin, d2);

				const std::int32_t d3{ get_dist<Player::D3>(pos) };
				realSum += d3;
				realMin = std::min(realMin, d3);
			}

			std::int32_t accSum{ 0 };
			std::int32_t accMin{ 0 };
			std::int32_t cnt{ 0 };

			for (const std::uint8_t altPos : pos.alt_pos()) {
				std::int32_t sum{ 0 };
				std::int32_t min{ 0 };

				const std::int32_t d1{ get_dist<Player::D1>(pos, altPos) };
				sum = d1;
				min = d1;

				const std::int32_t d2{ get_dist<Player::D2>(pos, altPos) };
				sum += d2;
				min = std::min(min, d2);

				const std::int32_t d3{ get_dist<Player::D3>(pos, altPos) };
				sum += d3;
				min = std::min(min, d3);

				accSum += sum;
				accMin += min;
				++cnt;
			}

			float acc{ 0.0f };
			acc += DistFugDetRealSum * realSum;
			acc += DistFugDetRealMin * realMin;
			acc += DistFugDetAvgSum * accSum / cnt;
			acc += DistFugDetAvgMin * accMin / cnt;

			return intrinsic::llround(acc);
		}

		// 12
		static void trace_dist_fug_dets(std::ostream& os, const Position& pos) {
			std::array<std::int32_t, 3> realDists{};

			{
				const std::int32_t d1{ get_dist<Player::D1>(pos) };
				realDists.at(0) = d1;

				const std::int32_t d2{ get_dist<Player::D2>(pos) };
				realDists.at(1) = d2;

				const std::int32_t d3{ get_dist<Player::D3>(pos) };
				realDists.at(2) = d3;
			}

			const float realAvg{ (realDists.at(0) + realDists.at(1) + realDists.at(2)) / 3.0f };
			std::sort(realDists.begin(), realDists.end());

			std::array<float, 3> altDists{};
			float altAvg{};
			std::int32_t cnt{ 0 };

			std::int32_t minmin{ 0 };
			std::int32_t maxmin{ 0 };
			std::int32_t minmax{ 0 };
			std::int32_t maxmax{ 0 };

			for (const std::uint8_t altPos : pos.alt_pos()) {
				std::array<std::int32_t, 3> dists{};

				const std::int32_t d1{ get_dist<Player::D1>(pos, altPos) };
				dists.at(0) = d1;

				const std::int32_t d2{ get_dist<Player::D2>(pos, altPos) };
				dists.at(1) = d2;

				const std::int32_t d3{ get_dist<Player::D3>(pos, altPos) };
				dists.at(2) = d3;

				const float avg{ (dists.at(0) + dists.at(1) + dists.at(2)) / 3.0f };
				std::sort(dists.begin(), dists.end());

				altDists.at(0) += dists.at(0);
				altDists.at(1) += dists.at(1);
				altDists.at(2) += dists.at(2);
				altAvg += avg;

				if (cnt == 0) {
					maxmin = minmin = dists.at(0);
					maxmax = minmax = dists.at(2);
				} else {
					minmin = std::min(minmin, dists.at(0));
					maxmin = std::max(maxmin, dists.at(0));
					minmax = std::min(minmax, dists.at(2));
					maxmax = std::max(maxmax, dists.at(2));
				}

				++cnt;
			}

			altDists.at(0) /= cnt;
			altDists.at(1) /= cnt;
			altDists.at(2) /= cnt;
			altAvg /= cnt;

			os << realDists.at(0) << '\t'
				<< realDists.at(1) << '\t'
				<< realDists.at(2) << '\t'
				<< realAvg << '\t'
				<< altDists.at(0) << '\t'
				<< altDists.at(1) << '\t'
				<< altDists.at(2) << '\t'
				<< altAvg << '\t'
				<< minmin << '\t'
				<< maxmin << '\t'
				<< minmax << '\t'
				<< maxmax << '\t';
		}


		static std::int64_t dist_dets_dets(const Position& pos) {
			std::ignore = pos;

			std::int32_t sum{ 0 };
			std::int32_t min{ 0 };

			const std::int32_t d12{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D2>()) };
			const std::int32_t d13{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D3>()) };
			const std::int32_t d23{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D3>()) };
			sum = d12;
			min = d12;
			sum += d13;
			min = std::min(min, d13);
			sum += d23;
			min = std::min(min, d23);

			return intrinsic::llround(SumDistDetDetMult * sum + MinDistDetDetMult * min);
		}

		// 4
		static void trace_dist_dets_dets(std::ostream& os, const Position& pos) {
			std::ignore = pos;

			std::array<std::int32_t, 3> dists{};

			const std::int32_t d12{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D2>()) };
			const std::int32_t d13{ Board::get_distance(pos.pos<Player::D1>(), pos.pos<Player::D3>()) };
			const std::int32_t d23{ Board::get_distance(pos.pos<Player::D2>(), pos.pos<Player::D3>()) };
			dists.at(0) = d12;
			dists.at(1) = d13;
			dists.at(2) = d23;

			const float avg{ (dists.at(0) + dists.at(1) + dists.at(2)) / 3.0f };
			std::sort(dists.begin(), dists.end());

			os << dists.at(0) << '\t'
				<< dists.at(1) << '\t'
				<< dists.at(2) << '\t'
				<< avg << '\t';
		}


		static std::int64_t card(const Position& pos) {
			const std::int32_t fTax{ pos.card<Player::F, Card::Taxi>() };
			const std::int32_t fBus{ pos.card<Player::F, Card::Bus>() };
			const std::int32_t fUnd{ pos.card<Player::F, Card::Underground>() };
			const std::int32_t fBla{ pos.card<Player::F, Card::Black>() };
			const std::int32_t fDou{ pos.card<Player::F, Card::Double>() };

			std::int32_t dTax{ pos.card<Player::D1, Card::Taxi>() };
			std::int32_t dBus{ pos.card<Player::D1, Card::Bus>() };
			std::int32_t dUnd{ pos.card<Player::D1, Card::Underground>() };
			dTax += pos.card<Player::D2, Card::Taxi>();
			dBus += pos.card<Player::D2, Card::Bus>();
			dUnd += pos.card<Player::D2, Card::Underground>();
			dTax += pos.card<Player::D3, Card::Taxi>();
			dBus += pos.card<Player::D3, Card::Bus>();
			dUnd += pos.card<Player::D3, Card::Underground>();

			return intrinsic::llround(CardTaxFugMult * fTax +
									  CardBusFugMult * fBus +
									  CardUndFugMult * fUnd +
									  CardBlaFugMult * fBla +
									  CardDouFugMult * fDou +
									  CardTaxDetMult * dTax +
									  CardBusDetMult * dBus +
									  CardUndDetMult * dUnd);
		}

		// 17
		static void trace_card(std::ostream& os, const Position& pos) {
			const std::int32_t fTax{ pos.card<Player::F, Card::Taxi>() };
			const std::int32_t fBus{ pos.card<Player::F, Card::Bus>() };
			const std::int32_t fUnd{ pos.card<Player::F, Card::Underground>() };
			const std::int32_t fBla{ pos.card<Player::F, Card::Black>() };
			const std::int32_t fDou{ pos.card<Player::F, Card::Double>() };

			std::array<std::int32_t, 3> dTax{};
			dTax.at(0) = pos.card<Player::D1, Card::Taxi>();
			dTax.at(1) = pos.card<Player::D2, Card::Taxi>();
			dTax.at(2) = pos.card<Player::D3, Card::Taxi>();

			std::array<std::int32_t, 3> dBus{};
			dBus.at(0) = pos.card<Player::D1, Card::Bus>();
			dBus.at(1) = pos.card<Player::D2, Card::Bus>();
			dBus.at(2) = pos.card<Player::D3, Card::Bus>();

			std::array<std::int32_t, 3> dUnd{};
			dUnd.at(0) = pos.card<Player::D1, Card::Underground>();
			dUnd.at(1) = pos.card<Player::D2, Card::Underground>();
			dUnd.at(2) = pos.card<Player::D3, Card::Underground>();

			const float taxAvg{ (dTax.at(0) + dTax.at(1) + dTax.at(2)) / 3.0f };
			const float busAvg{ (dBus.at(0) + dBus.at(1) + dBus.at(2)) / 3.0f };
			const float undAvg{ (dUnd.at(0) + dUnd.at(1) + dUnd.at(2)) / 3.0f };

			std::sort(dTax.begin(), dTax.end());
			std::sort(dBus.begin(), dBus.end());
			std::sort(dUnd.begin(), dUnd.end());

			os << fTax << '\t'
				<< fBus << '\t'
				<< fUnd << '\t'
				<< fBla << '\t'
				<< fDou << '\t'
				<< dTax.at(0) << '\t'
				<< dTax.at(1) << '\t'
				<< dTax.at(2) << '\t'
				<< taxAvg << '\t'
				<< dBus.at(0) << '\t'
				<< dBus.at(1) << '\t'
				<< dBus.at(2) << '\t'
				<< busAvg << '\t'
				<< dUnd.at(0) << '\t'
				//<< dUnd.at(1) << '\t'			//at this phase this is always a constant 4
				//<< dUnd.at(2) << '\t'			//at this phase this is always the same as the previous variable
				<< undAvg << '\t';
		}


		static std::int64_t detMovesVal(const Position& pos) {
			const int detsWithoutMoves{ static_cast<int>(pos.det_amount()) - static_cast<int>(MoveGen::Det::amount_dets_with_moves(pos)) };
			return intrinsic::llround(DetNoMovesMult * detsWithoutMoves);
		}

		static void trace_detMovesVal(std::ostream& os, const Position& pos) {
			std::ignore = os;
			std::ignore = pos;
			//const int detsWithoutMoves{ static_cast<int>(pos.det_amount()) - static_cast<int>(MoveGen::Det::amount_dets_with_moves(pos)) };

			//os << detsWithoutMoves << '\t';
		}


		static std::int64_t psqt(const Position& pos) {
			int accFug{ 0 };

			accFug += f_psqt_val(pos.pos<Player::F>(), pos.card<Player::F, Card::Taxi>(),
								 pos.card<Player::F, Card::Bus>(), pos.card<Player::F, Card::Underground>(),
								 pos.card<Player::F, Card::Black>(), pos.card<Player::F, Card::Double>());

			int accDet{ 0 };

			accDet += d_psqt_val(pos.pos<Player::D1>(), pos.card<Player::D1, Card::Taxi>(), pos.card<Player::D1, Card::Bus>(), pos.card<Player::D1, Card::Underground>());
			accDet += d_psqt_val(pos.pos<Player::D2>(), pos.card<Player::D2, Card::Taxi>(), pos.card<Player::D2, Card::Bus>(), pos.card<Player::D2, Card::Underground>());
			accDet += d_psqt_val(pos.pos<Player::D3>(), pos.card<Player::D3, Card::Taxi>(), pos.card<Player::D3, Card::Bus>(), pos.card<Player::D3, Card::Underground>());

			return intrinsic::llround(PsqtFugMult * accFug + PsqtDetMult * accDet);
		}

		static void trace_psqt(std::ostream& os, const Position& pos) {
			int accFug{ 0 };

			accFug += f_psqt_val(pos.pos<Player::F>(), pos.card<Player::F, Card::Taxi>(),
								 pos.card<Player::F, Card::Bus>(), pos.card<Player::F, Card::Underground>(),
								 pos.card<Player::F, Card::Black>(), pos.card<Player::F, Card::Double>());

			int accDet{ 0 };

			accDet += d_psqt_val(pos.pos<Player::D1>(), pos.card<Player::D1, Card::Taxi>(), pos.card<Player::D1, Card::Bus>(), pos.card<Player::D1, Card::Underground>());
			accDet += d_psqt_val(pos.pos<Player::D2>(), pos.card<Player::D2, Card::Taxi>(), pos.card<Player::D2, Card::Bus>(), pos.card<Player::D2, Card::Underground>());
			accDet += d_psqt_val(pos.pos<Player::D3>(), pos.card<Player::D3, Card::Taxi>(), pos.card<Player::D3, Card::Bus>(), pos.card<Player::D3, Card::Underground>());

			os << accFug << '\t'
				<< accDet << '\t'
				<< accFug * accDet << '\t';
		}


		static std::int64_t phase(const Position& pos) {
			const int p{ pos.get_ply() };
			return intrinsic::llround(PhaseMult * (p * p));
		}

		static void trace_phase(std::ostream& os, const Position& pos) {
			const int p{ pos.get_ply() };

			os << p << '\t';
		}


		static std::int64_t possible_fug_locations(const Position& pos) noexcept {
			return intrinsic::llround(PossibilityMult * pos.amount_possible_flocations());
		}

		static void trace_possible_fug_locations(std::ostream& os, const Position& pos) {
			os << pos.amount_possible_flocations() << '\t';
		}


		static std::int64_t offset(const Position& pos) noexcept {
			return pos.is_tf() ? CurrentTurnMult : -CurrentTurnMult;
		}

		static void trace_offset(std::ostream& os, const Position& pos) {
			os << (pos.is_tf() ? 1 : -1) << '\t';
		}


		static std::int64_t constant() noexcept {
			return ConstantOffset;
		}

		static void trace_constant(std::ostream& os) {
			os << 1;
		}
	};

	/// @brief helper fuction matching position ply to game phase
	/// @param ply ply of the position
	/// @return game phase, in [0, 4]
	std::size_t map_ply_to_phase(int ply) {
		ply -= 3;
		ply = std::max(ply, 0);
		ply /= 10;
		ply = std::min(ply, 4);
		return static_cast<std::size_t>(ply);
	}

	/// @brief dispatch evaluation of a position to responsible subfunction
	/// @param pos Position to evaluate
	/// @return Evaluation of pos, high is good for fugitive, low good for dets
	Value evaluate_dispatch(const Position& pos) {
		check(pos.det_amount() == 3 and map_ply_to_phase(pos.get_ply()) == 0);
		using EvalFuncT = Value(*)(const Position&);
		constexpr std::array<std::array<EvalFuncT, 5>, 3> EvalFuncs{ {
			{ SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate },
			{ SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate },
			{ SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate, SpecificEval<3, 0>::evaluate }
			} };
		return EvalFuncs.at(std::size_t{ pos.det_amount() } - 3).at(map_ply_to_phase(pos.get_ply()))(pos);
	}


	template <int AmountDets, int Phase>
	std::string trace_impl(const Position& pos) {
		std::stringstream ss{};
		trace_dist_fug_dets<AmountDets, Phase>(ss, pos);
		trace_dist_dets_dets<AmountDets, Phase>(ss, pos);
		trace_card<AmountDets, Phase>(ss, pos);
		trace_detMovesVal<AmountDets, Phase>(ss, pos);
		trace_psqt<AmountDets, Phase>(ss, pos);
		trace_phase<AmountDets, Phase>(ss, pos);
		trace_possible_fug_locations<AmountDets, Phase>(ss, pos);
		trace_offset<AmountDets, Phase>(ss, pos);
		trace_constant<AmountDets, Phase>(ss);
		return ss.str();
	}





	struct DetTrace {
	public:
		bool exists = false;

		std::uint8_t staticDist = 0;
		bool canReach = false;
		std::uint8_t cardDist = 0;

		std::uint8_t taxCards = 0;
		std::uint8_t busCards = 0;
		std::uint8_t undCards = 0;

		bool hasMoves = false;

		std::uint8_t psqt = 0;
		std::uint8_t psqtTax = 0;
		std::uint8_t psqtBus = 0;
		std::uint8_t psqtUnd = 0;
	};

	constexpr bool operator<(const DetTrace& left, const DetTrace& right) noexcept {
		if (left.exists and right.exists) {
			return left.staticDist < right.staticDist;
		}
		return left.exists;
	}

	template <Player Det>
	struct DetIndex;

	template <>
	struct DetIndex <Player::D1> {
	public:
		static constexpr std::size_t value = 0;
	};

	template <>
	struct DetIndex <Player::D2> {
	public:
		static constexpr std::size_t value = 1;
	};

	template <>
	struct DetIndex <Player::D3> {
	public:
		static constexpr std::size_t value = 2;
	};

	template <>
	struct DetIndex <Player::D4> {
	public:
		static constexpr std::size_t value = 3;
	};

	template <>
	struct DetIndex <Player::D5> {
	public:
		static constexpr std::size_t value = 4;
	};

	template <Player Det>
	DetTrace get_single_det_trace(const Position& pos) {
		DetTrace result{};

		result.exists = DetIndex<Det>::value < pos.det_amount();

		if (result.exists) {
			result.staticDist = Board::get_distance(pos.pos<Player::F>(), pos.pos<Det>());
			const std::uint8_t cardDist{ Board::get_distance(pos.pos<Player::F>(), pos.pos<Det>(), pos.card<Det, Card::Taxi>(), pos.card<Det, Card::Bus>(), pos.card<Det, Card::Underground>()) };
			result.canReach = cardDist != 255;
			result.cardDist = cardDist % 255;

			result.taxCards = pos.card<Det, Card::Taxi>();
			result.busCards = pos.card<Det, Card::Bus>();
			result.undCards = pos.card<Det, Card::Underground>();

			result.hasMoves = MoveGen::Det::has_moves(pos, DetIndex<Det>::value);

			result.psqt = util::narrow<std::uint8_t>(d_psqt_val(pos.pos<Player::D1>(), pos.card<Player::D1, Card::Taxi>(), pos.card<Player::D1, Card::Bus>(), pos.card<Player::D1, Card::Underground>()));
			result.psqtTax = util::narrow<std::uint8_t>(d_psqt_val(pos.pos<Player::D1>(), pos.card<Player::D1, Card::Taxi>(), 0, 0));
			result.psqtBus = util::narrow<std::uint8_t>(d_psqt_val(pos.pos<Player::D1>(), 0, pos.card<Player::D1, Card::Bus>(), 0));
			result.psqtUnd = util::narrow<std::uint8_t>(d_psqt_val(pos.pos<Player::D1>(), 0, 0, pos.card<Player::D1, Card::Underground>()));
		} else {
			result.staticDist = 0;
			result.canReach = false;
			result.cardDist = 0;

			result.taxCards = 0;
			result.busCards = 0;
			result.undCards = 0;

			result.hasMoves = false;

			result.psqt = 0;
			result.psqtTax = 0;
			result.psqtBus = 0;
			result.psqtUnd = 0;
		}

		return result;
	}

	std::array<DetTrace, 5> get_det_trace(const Position& pos) {
		std::array<DetTrace, 5> result{};

		result.at(0) = get_single_det_trace<Player::D1>(pos);
		result.at(1) = get_single_det_trace<Player::D2>(pos);
		result.at(2) = get_single_det_trace<Player::D3>(pos);
		result.at(3) = get_single_det_trace<Player::D4>(pos);
		result.at(4) = get_single_det_trace<Player::D5>(pos);

		std::stable_sort(result.begin(), result.end());

		return result;
	}

	std::array<float, 4> get_dist_trace(const Position& pos) {
		std::array<float, 4> result{};

		{
			std::int32_t realSum{ 0 };
			std::int32_t realMin{ 255 };

			const std::int32_t d1{ get_dist<Player::D1>(pos) };
			const std::int32_t d2{ get_dist<Player::D2>(pos) };
			const std::int32_t d3{ get_dist<Player::D3>(pos) };
			const std::int32_t d4{ get_dist<Player::D4>(pos) };
			const std::int32_t d5{ get_dist<Player::D4>(pos) };

			realSum += d1;
			realMin = std::min(realMin, d1);

			realSum += d2;
			realMin = std::min(realMin, d2);

			realSum += d3;
			realMin = std::min(realMin, d3);

			realSum += d4;
			realMin = std::min(realMin, d4);

			realSum += d5;
			realMin = std::min(realMin, d5);

			realSum %= 255;
			realMin %= 255;

			result.at(0) = realSum * 1.0f;
			result.at(1) = realMin * 1.0f;
		}

		float altAvgSum{ 0 };
		float altAvgMin{ 0 };
		std::int32_t cnt{ 0 };
		for (const std::uint8_t altPos : pos.alt_pos()) {
			std::int32_t altSum{ 0 };
			std::int32_t altMin{ 255 };

			const std::int32_t d1{ get_dist<Player::D1>(pos, altPos) };
			const std::int32_t d2{ get_dist<Player::D2>(pos, altPos) };
			const std::int32_t d3{ get_dist<Player::D3>(pos, altPos) };
			const std::int32_t d4{ get_dist<Player::D4>(pos, altPos) };
			const std::int32_t d5{ get_dist<Player::D4>(pos, altPos) };

			altSum += d1;
			altMin = std::min(altMin, d1);

			altSum += d2;
			altMin = std::min(altMin, d2);

			altSum += d3;
			altMin = std::min(altMin, d3);

			altSum += d4;
			altMin = std::min(altMin, d4);

			altSum += d5;
			altMin = std::min(altMin, d5);

			altSum %= 255;
			altMin %= 255;

			altAvgSum += altSum;
			altAvgMin += altMin;

			++cnt;
		}

		altAvgSum /= cnt;
		altAvgMin /= cnt;

		result.at(2) = altAvgSum;
		result.at(3) = altAvgMin;

		return result;
	}
}
*/

struct DetTrace {
public:
	bool exists = false;

	std::uint8_t staticDist = 0;
	bool canReach = false;
	std::uint8_t cardDist = 0;

	std::uint8_t taxCards = 0;
	std::uint8_t busCards = 0;
	std::uint8_t undCards = 0;

	bool hasMoves = false;

	std::uint8_t psqt = 0;
	std::uint8_t psqtTax = 0;
	std::uint8_t psqtBus = 0;
	std::uint8_t psqtUnd = 0;
};

static constexpr bool operator<(const DetTrace& left, const DetTrace& right) noexcept {
	if (left.exists and right.exists) {
		return left.staticDist < right.staticDist;
	}
	return left.exists;
}

template <Player Det>
struct DetIndex;

template <>
struct DetIndex <Player::D1> {
public:
	static constexpr std::size_t value = 0;
};

template <>
struct DetIndex <Player::D2> {
public:
	static constexpr std::size_t value = 1;
};

template <>
struct DetIndex <Player::D3> {
public:
	static constexpr std::size_t value = 2;
};

template <>
struct DetIndex <Player::D4> {
public:
	static constexpr std::size_t value = 3;
};

template <>
struct DetIndex <Player::D5> {
public:
	static constexpr std::size_t value = 4;
};

namespace {
	int random_walk_result_fug(EvaluationAuxiliary& aux, const Position& pos, bool invert, int d = 50);
	int random_walk_result_det(EvaluationAuxiliary& aux, const Position& pos, bool invert, int d = 50);

	int random_walk_result_fug(EvaluationAuxiliary& aux, const Position& pos, bool invert, int d) {
		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				return 1 * (1 - 2 * (invert ? 1 : 0));
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				return -1 * (1 - 2 * (invert ? 1 : 0));
			default:
				Exceptions::logic_error();
			}
		}
		if (d <= 0) {
			return 0;
		}
		Position child{};
		{
			std::vector<Move> moves{ MoveGen::moves(pos) };
			check(not moves.empty(), __FILE__, __LINE__);
			std::uniform_int_distribution<std::size_t> distr{ 0, moves.size() - 1 };
			const Move move{ moves.at(distr(aux.re)) };
			child = pos.do_move(move);
		}
		return random_walk_result_det(aux, child, not invert, d - 1);
	}

	int random_walk_result_det(EvaluationAuxiliary& aux, const Position& pos, bool invert, int d) {
		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				return -1 * (1 - 2 * (invert ? 1 : 0));
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				return 1 * (1 - 2 * (invert ? 1 : 0));
			default:
				Exceptions::logic_error();
			}
		}
		if (d <= 0) {
			return 0;
		}
		Position child{};
		{
			std::vector<Move> moves{ MoveGen::moves(pos) };
			check(not moves.empty(), __FILE__, __LINE__);
			std::uniform_int_distribution<std::size_t> distr{ 0, moves.size() - 1 };
			const Move move{ moves.at(distr(aux.re)) };
			child = pos.do_move(move);
		}
		return random_walk_result_fug(aux, child, not invert, d - 1);
	}

	/// @brief evaluate a position by random playout
	/// @param pos position to evaluate
	/// @return how good the position is for fug
	Value evaluate_playout(EvaluationAuxiliary& aux, const Position& pos) {
		check(not pos.is_finished(), __FILE__, __LINE__);

		constexpr int FastDepth = 10;
		constexpr int Samples = 2000;
		constexpr int DeepSamples = Samples / 2;
		constexpr int FastSamples = Samples - DeepSamples;

		int score{ 0 };
		for (int i{ 0 }; i < DeepSamples; ++i) {
			score += pos.is_tf() ? random_walk_result_fug(aux, pos, false) : random_walk_result_det(aux, pos, true);
		}
		for (int i{ 0 }; i < FastSamples; ++i) {
			score += pos.is_tf() ? random_walk_result_fug(aux, pos, false, FastDepth) : random_walk_result_det(aux, pos, true, FastDepth);
		}

		double percentage{};
		if (score == -Samples) {
			percentage = 1.0 / (10 * Samples);
		} else if (score == Samples) {
			percentage = (10 * Samples - 1.0) / (10 * Samples);
		} else {
			percentage = ((static_cast<double>(score) + Samples) / 2) / Samples;
		}
		const double evalD{ std::log(percentage / (1 - percentage)) };
		const std::int64_t eval{ std::llround(10000 * evalD) };
		return eval;
	}

	int targeted_walk_result_fug(const Evaluation& eval, EvaluationAuxiliary& aux, const Position& pos, bool invert, int d, bool random);
	int targeted_walk_result_det(const Evaluation& eval, EvaluationAuxiliary& aux, const Position& pos, bool invert, int d, bool random);

	int targeted_walk_result_fug(const Evaluation& eval, EvaluationAuxiliary& aux, const Position& pos, bool invert, int d, bool random) {
		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				return 1 * (1 - 2 * (invert ? 1 : 0));
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				return -1 * (1 - 2 * (invert ? 1 : 0));
			default:
				Exceptions::logic_error();
			}
		}

		if (d == 0) {
			random = not random;
		}

		Position child{};

		{
			const std::vector<Move> moves{ MoveGen::moves(pos) };
			check(not moves.empty(), __FILE__, __LINE__);

			if (random) {
				std::uniform_int_distribution<std::size_t> distr{ 0, moves.size() - 1 };
				const Move move{ moves.at(distr(aux.re)) };
				child = pos.do_move(move);
			} else {
				const Move move{ *std::min_element(moves.begin(), moves.end(), [&] (const Move& l, const Move& r) noexcept {
					return eval.dist_after(pos, l) > eval.dist_after(pos, r);
				}) };
				child = pos.do_move(move);
			}
		}

		return targeted_walk_result_det(eval, aux, child, not invert, d - 1, random);
	}

	int targeted_walk_result_det(const Evaluation& eval, EvaluationAuxiliary& aux, const Position& pos, bool invert, int d, bool random) {
		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				return -1 * (1 - 2 * (invert ? 1 : 0));
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				return 1 * (1 - 2 * (invert ? 1 : 0));
			default:
				Exceptions::logic_error();
			}
		}

		if (d == 0) {
			random = not random;
		}

		Position child{};

		{
			const std::vector<Move> moves{ MoveGen::moves(pos) };
			check(not moves.empty(), __FILE__, __LINE__);

			if (random) {
				std::uniform_int_distribution<std::size_t> distr{ 0, moves.size() - 1 };
				const Move move{ moves.at(distr(aux.re)) };
				child = pos.do_move(move);
			} else {
				const Move move{ *std::min_element(moves.begin(), moves.end(), [&] (const Move& l, const Move& r) noexcept {
					return eval.dist_after(pos, l) < eval.dist_after(pos, r);
				}) };
				child = pos.do_move(move);
			}
		}

		return targeted_walk_result_fug(eval, aux, child, not invert, d - 1, random);
	}

	Value evaluate_targeted(const Evaluation& eval, EvaluationAuxiliary& aux, const Position& pos) {
		check(not pos.is_finished(), __FILE__, __LINE__);

		constexpr int Samples = 10;
		constexpr int RandomDepth = 5;
		constexpr int RandomLaterSamples = Samples / 4;
		constexpr int RandomFirstSamples = Samples - RandomLaterSamples;

		int score{ 0 };
		for (int i{ 0 }; i < RandomFirstSamples; ++i) {
			score += pos.is_tf() ? targeted_walk_result_fug(eval, aux, pos, false, RandomDepth, true) : targeted_walk_result_det(eval, aux, pos, true, RandomDepth, true);
		}
		for (int i{ 0 }; i < RandomLaterSamples; ++i) {
			score += pos.is_tf() ? targeted_walk_result_fug(eval, aux, pos, false, RandomDepth, false) : targeted_walk_result_det(eval, aux, pos, true, RandomDepth, false);
		}

		double percentage{};
		if (score == -Samples) {
			percentage = 1.0 / (10 * Samples);
		} else if (score == Samples) {
			percentage = (10 * Samples - 1.0) / (10 * Samples);
		} else {
			percentage = ((static_cast<double>(score) + Samples) / 2) / Samples;
		}
		const double evalD{ std::log(percentage / (1 - percentage)) + std::normal_distribution<double>{ 0.0, 0.01 }(aux.re) };
		const std::int64_t evalValue{ std::llround(10000 * evalD) };
		Value result{ evalValue };
		result += pos.card<Player::F, Card::Double>() * 1000ui64;
		result += pos.card<Player::F, Card::Black>() * 1000ui64;
		return result;
	}

	[[maybe_unused]]
	Value evaluate_random(EvaluationAuxiliary& aux, const Position&) {
		std::int64_t val{ std::llround(1000 * std::normal_distribution<double>{}(aux.re)) };
		val = std::clamp(val, static_cast<std::int64_t>(-Values::KnownWin + 1), static_cast<std::int64_t>(Values::KnownWin - 1));
		return val;
	}

#ifdef POSITION_ALTERNATIVES
	Value evaluate_avg_dist(const Evaluation& eval, const Position& pos) noexcept {
		std::int64_t distSum{ 0 };

		/*for (const std::uint8_t altPos : AltPosHelper{ pos }) {
			distSum += eval.dist_under_fpos(pos, altPos);
		}*/

		distSum += eval.current_dist(pos) * 50i64;

		distSum += pos.card<Player::F, Card::Double>() * 1275i64 * 50i64;
		distSum += pos.card<Player::F, Card::Black>() * 1020i64 * 50i64;

		distSum += pos.amount_possible_flocations();

		distSum += (pos.det_amount() - MoveGen::Det::amount_dets_with_moves(pos)) * 1275i64 * 50i64 * 50i64;

		distSum += pos.get_ply() * pos.get_ply();

		Value result{};
		result += distSum - 1275i64 * 50i64;

		return result;
	}
#endif

#ifdef POSITION_OMNISCIENT
	Value evaluate_avg_dist(const Evaluation& eval, const Position& pos) noexcept {
		std::int64_t distSum{ 0 };

		distSum += eval.current_dist(pos);

		distSum += pos.card<Player::F, Card::Double>() * 1275i64 * 50i64;
		distSum += pos.card<Player::F, Card::Black>() * 1020i64 * 50i64;

		distSum += (pos.det_amount() - MoveGen::Det::amount_dets_with_moves(pos)) * 1275i64 * 50i64;

		distSum += pos.get_ply() * pos.get_ply();

		Value result{};
		result += distSum - 1275i64 * 50i64;

		return result;
	}
#endif
}

float Evaluation::value_to_winprobability(Value value) noexcept {
	if (value >= Values::KnownWin) {
		return 1;
	}
	if (value <= -Values::KnownWin) {
		return 0;
	}
	return (std::tanh(static_cast<std::int64_t>(value) / 10000.0f / 2) + 1) / 2;
}

Evaluation::Evaluation(const Board& board) noexcept : board{ board } {}

Value Evaluation::evaluate_random_walk(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return pos.is_tf() ? eval_random_walk_f(aux, pos) : eval_random_walk_d(aux, pos);
}

Value Evaluation::eval_random_walk_f(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return evaluate_playout(aux, pos);
}

Value Evaluation::eval_random_walk_d(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return -evaluate_playout(aux, pos);
}

Value Evaluation::evaluate_targeted_walk(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return pos.is_tf() ? eval_targeted_walk_f(aux, pos) : eval_targeted_walk_d(aux, pos);
}

Value Evaluation::eval_targeted_walk_f(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return evaluate_targeted(*this, aux, pos);
}

Value Evaluation::eval_targeted_walk_d(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return -evaluate_targeted(*this, aux, pos);
}

Value Evaluation::evaluate_random(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return pos.is_tf() ? eval_random_f(aux, pos) : eval_random_d(aux, pos);
}

Value Evaluation::eval_random_f(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return evaluate_random(aux, pos);
}

Value Evaluation::eval_random_d(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return -evaluate_random(aux, pos);
}

Value Evaluation::evaluate_avg_dist(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	return pos.is_tf() ? eval_avg_dist_f(aux, pos) : eval_avg_dist_d(aux, pos);
}

Value Evaluation::eval_avg_dist_f(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	std::ignore = aux;
	return ::evaluate_avg_dist(*this, pos);
}

Value Evaluation::eval_avg_dist_d(EvaluationAuxiliary& aux, const Position& pos) const {
	check(not pos.is_finished(), __FILE__, __LINE__);
	std::ignore = aux;
	return -::evaluate_avg_dist(*this, pos);
}

unsigned Evaluation::current_dist(const Position& pos) const noexcept {
	const unsigned d1{ get_fast_dist<Player::D1>(pos) };
	const unsigned d2{ get_fast_dist<Player::D2>(pos) };
	const unsigned d3{ get_fast_dist<Player::D3>(pos) };
	const unsigned d4{ get_fast_dist<Player::D4>(pos) };
	const unsigned d5{ get_fast_dist<Player::D5>(pos) };
	return d1 + d2 + d3 + d4 + d5;
}

unsigned Evaluation::dist_after(const Position& pos, Move m) const noexcept {
	const unsigned d1{ get_fast_dist<Player::D1>(pos, m) };
	const unsigned d2{ get_fast_dist<Player::D2>(pos, m) };
	const unsigned d3{ get_fast_dist<Player::D3>(pos, m) };
	const unsigned d4{ get_fast_dist<Player::D4>(pos, m) };
	const unsigned d5{ get_fast_dist<Player::D5>(pos, m) };
	return d1 + d2 + d3 + d4 + d5;
}

unsigned Evaluation::dist_under_fpos(const Position& pos, std::uint8_t fPos) const noexcept {
	const unsigned d1{ get_fast_dist<Player::D1>(pos, fPos) };
	const unsigned d2{ get_fast_dist<Player::D2>(pos, fPos) };
	const unsigned d3{ get_fast_dist<Player::D3>(pos, fPos) };
	const unsigned d4{ get_fast_dist<Player::D4>(pos, fPos) };
	const unsigned d5{ get_fast_dist<Player::D5>(pos, fPos) };
	return d1 + d2 + d3 + d4 + d5;
}

unsigned Evaluation::current_min_dist(const Position& pos) const noexcept {
	const unsigned d1{ get_fast_dist<Player::D1>(pos) };
	const unsigned d2{ get_fast_dist<Player::D2>(pos) };
	const unsigned d3{ get_fast_dist<Player::D3>(pos) };
	const unsigned d4{ get_fast_dist<Player::D4>(pos) };
	const unsigned d5{ get_fast_dist<Player::D5>(pos) };
	return std::min(std::min(d1, d2), std::min(std::min(d3, d4), d5));
}

unsigned Evaluation::min_dist_after(const Position& pos, Move m) const noexcept {
	std::uint8_t fPos{ pos.pos<Player::F>() };
	std::array<std::uint8_t, 5> dPos{ { pos.pos<Player::D1>(), pos.pos<Player::D2>(), pos.pos<Player::D3>(), pos.pos<Player::D4>(), pos.pos<Player::D5>() } };
	
	if (m.is_fug_move()) {
		fPos = m.fug_is_double() ? m.fug_to2() : m.fug_to1();
	} else {
		dPos[0] = m.to<Player::D1>();

		dPos[1] = m.to<Player::D2>();

		dPos[2] = m.to<Player::D3>();

		dPos[3] = m.to<Player::D4>();

		dPos[4] = m.to<Player::D5>();
	}

	const std::array<std::uint8_t, 5> dists{ board.group_distance(fPos, dPos) };

	return std::min(std::min(dists[0], dists[1]), std::min(std::min(dists[2], dists[3]), dists[4]));
}

unsigned Evaluation::min_dist_under_fpos(const Position& pos, std::uint8_t fPos) const noexcept {
	const unsigned d1{ get_fast_dist<Player::D1>(pos, fPos) };
	const unsigned d2{ get_fast_dist<Player::D2>(pos, fPos) };
	const unsigned d3{ get_fast_dist<Player::D3>(pos, fPos) };
	const unsigned d4{ get_fast_dist<Player::D4>(pos, fPos) };
	const unsigned d5{ get_fast_dist<Player::D5>(pos, fPos) };
	return std::min(std::min(d1, d2), std::min(std::min(d3, d4), d5));
}

Evaluation::DistInfo Evaluation::exact_dist_info_after(const Position& pos, Move m) const {
	check(m.is_fug_move(), __FILE__, __LINE__);
	const std::uint8_t fPos{ m.fug_is_double() ? m.fug_to2() : m.fug_to1() };
	const unsigned d1{ get_dist<Player::D1>(pos, fPos) };
	const unsigned d2{ get_dist<Player::D2>(pos, fPos) };
	const unsigned d3{ get_dist<Player::D3>(pos, fPos) };
	const unsigned d4{ get_dist<Player::D4>(pos, fPos) };
	const unsigned d5{ get_dist<Player::D5>(pos, fPos) };
	const unsigned minimum{ std::min(std::min(d1, d2), std::min(std::min(d3, d4), d5)) };
	const unsigned sum{ d1 + d2 + d3 + d4 + d5 };
	return { minimum, sum };
}

#ifdef POSITION_ALTERNATIVES
Evaluation::DistInfo Evaluation::altpos_dist_info_after(const Position& pos, Move m) const {
	check(not m.is_fug_move(), __FILE__, __LINE__);

	//normally we maximize over alternative positions, but for the minimum we don't
	//since we want MovePick to generate and then check these moves in the search tree

	unsigned runningMin{ 0xFFFFFFFFU };
	unsigned runningSum{ 0 };
	for (const std::uint8_t fPos : pos.alt_pos()) {
		const unsigned d1{ get_dist<Player::D1>(pos, fPos) };
		const unsigned d2{ get_dist<Player::D2>(pos, fPos) };
		const unsigned d3{ get_dist<Player::D3>(pos, fPos) };
		const unsigned d4{ get_dist<Player::D4>(pos, fPos) };
		const unsigned d5{ get_dist<Player::D5>(pos, fPos) };
		const unsigned minimum{ std::min(std::min(d1, d2), std::min(std::min(d3, d4), d5)) };
		const unsigned sum{ d1 + d2 + (d3 + d4 + d5) };
		if (minimum < runningMin) {
			runningMin = minimum;
			runningSum = sum;
		} else if (minimum == runningMin) {
			runningSum = std::max(runningSum, sum);
		}
	}
	return { runningMin, runningSum };
}
#endif

Evaluation::Trace Evaluation::trace_full(const Position& pos) const {
	Trace result{};

	//dist fug det
	{
		std::array<float, 4> distTrace{ get_dist_trace(pos) };
		result.distRealSum = distTrace.at(0);
		result.distRealMin = distTrace.at(1);
		result.distAvgSum = distTrace.at(2);
		result.distAvgMin = distTrace.at(3);
	}

	//det trace
	{
		const std::array<DetTrace, 5> detTraces{ get_det_trace(pos) };

		for (int i{ 0 }; i < 5; ++i) {
			result.detStandingDist.at(i) = detTraces.at(i).staticDist;
			result.detCanReach.at(i) = detTraces.at(i).canReach;
			result.detCardDist.at(i) = detTraces.at(i).cardDist;
			result.detTaxCards.at(i) = detTraces.at(i).taxCards;
			result.detBusCards.at(i) = detTraces.at(i).busCards;
			result.detUndCards.at(i) = detTraces.at(i).undCards;
			result.detHasMoves.at(i) = detTraces.at(i).hasMoves;
			result.psqtDet.at(i) = detTraces.at(i).psqt;
			result.psqtDetTax.at(i) = detTraces.at(i).psqtTax;
			result.psqtDetBus.at(i) = detTraces.at(i).psqtBus;
			result.psqtDetUnd.at(i) = detTraces.at(i).psqtUnd;
		}
	}

	//dist det det
	{
		std::int32_t distSum{ 0 };
		std::int32_t distMin{ 255 };

		const std::int32_t d12{ board.get_distance(pos.pos<Player::D1>(), pos.pos<Player::D2>()) };
		const std::int32_t d13{ board.get_distance(pos.pos<Player::D1>(), pos.pos<Player::D3>()) };
		const std::int32_t d14{ board.get_distance(pos.pos<Player::D1>(), pos.pos<Player::D4>()) };
		const std::int32_t d15{ board.get_distance(pos.pos<Player::D1>(), pos.pos<Player::D5>()) };
		const std::int32_t d23{ board.get_distance(pos.pos<Player::D2>(), pos.pos<Player::D3>()) };
		const std::int32_t d24{ board.get_distance(pos.pos<Player::D2>(), pos.pos<Player::D4>()) };
		const std::int32_t d25{ board.get_distance(pos.pos<Player::D2>(), pos.pos<Player::D5>()) };
		const std::int32_t d34{ board.get_distance(pos.pos<Player::D3>(), pos.pos<Player::D4>()) };
		const std::int32_t d35{ board.get_distance(pos.pos<Player::D3>(), pos.pos<Player::D5>()) };
		const std::int32_t d45{ board.get_distance(pos.pos<Player::D4>(), pos.pos<Player::D5>()) };

		distSum += d12 % 255;
		distMin = std::min(distMin, d12);

		distSum += d13 % 255;
		distMin = std::min(distMin, d13);

		distSum += d14 % 255;
		distMin = std::min(distMin, d14);

		distSum += d15 % 255;
		distMin = std::min(distMin, d15);

		distSum += d23 % 255;
		distMin = std::min(distMin, d23);

		distSum += d24 % 255;
		distMin = std::min(distMin, d24);

		distSum += d25 % 255;
		distMin = std::min(distMin, d25);

		distSum += d34 % 255;
		distMin = std::min(distMin, d34);

		distSum += d35 % 255;
		distMin = std::min(distMin, d35);

		distSum += d45 % 255;
		distMin = std::min(distMin, d45);

		if (distSum > 255) {
			throw OmegaException{ "distSum too large, was:", distSum };
		}

		result.sumDetDetDist = static_cast<std::uint8_t>(distSum);
		result.minDetDetDist = static_cast<std::uint8_t>(distMin % 255);
	}

	//other data
	{
		result.fugTaxCards = pos.card<Player::F, Card::Taxi>();
		result.fugBusCards = pos.card<Player::F, Card::Bus>();
		result.fugUndCards = pos.card<Player::F, Card::Underground>();
		result.fugBlaCards = pos.card<Player::F, Card::Black>();
		result.fugDouCards = pos.card<Player::F, Card::Double>();

#ifdef POSITION_ALTERNATIVES
		result.amountAltFugPos = static_cast<std::uint8_t>(pos.amount_possible_flocations());
#endif

		result.ply = pos.get_ply();

		result.psqtFug = util::narrow<std::uint8_t>(f_psqt_val(pos.pos<Player::F>(), pos.card<Player::F, Card::Taxi>(),
													pos.card<Player::F, Card::Bus>(), pos.card<Player::F, Card::Underground>(),
													pos.card<Player::F, Card::Black>(), pos.card<Player::F, Card::Double>()) / 2);
		result.psqtFugTax = util::narrow<std::uint8_t>(f_psqt_val(pos.pos<Player::F>(), pos.card<Player::F, Card::Taxi>(), 0, 0, pos.card<Player::F, Card::Black>(), 0));
		result.psqtFugBus = util::narrow<std::uint8_t>(f_psqt_val(pos.pos<Player::F>(), 0, pos.card<Player::F, Card::Bus>(), 0, pos.card<Player::F, Card::Black>(), 0));
		result.psqtFugUnd = util::narrow<std::uint8_t>(f_psqt_val(pos.pos<Player::F>(), 0, 0, pos.card<Player::F, Card::Underground>(), pos.card<Player::F, Card::Black>(), 0));
	}

	return result;
}

template<Player Det>
std::uint8_t Evaluation::get_dist(const Position& pos) const noexcept {
	const std::uint8_t fPos{ pos.pos<Player::F>() };
	const std::uint8_t dPos{ pos.pos<Det>() };
	const std::uint8_t dTax{ pos.card<Det, Card::Taxi>() };
	const std::uint8_t dBus{ pos.card<Det, Card::Bus>() };
	const std::uint8_t dUnd{ pos.card<Det, Card::Underground>() };
	return board.get_distance(dPos, fPos, dTax, dBus, dUnd);
}

template <Player Det>
std::uint8_t Evaluation::get_dist(const Position& pos, Move m) const {
	std::uint8_t fPos{ pos.pos<Player::F>() };
	std::uint8_t dPos{ pos.pos<Det>() };
	std::uint8_t dTax{ pos.card<Det, Card::Taxi>() };
	std::uint8_t dBus{ pos.card<Det, Card::Bus>() };
	std::uint8_t dUnd{ pos.card<Det, Card::Underground>() };
	if (m.is_fug_move()) {
		fPos = m.fug_is_double() ? m.fug_to2() : m.fug_to1();
	} else {
		dPos = m.to<Det>();
		switch (m.card<Det>()) {
		case Card::None:
			break;
		case Card::Taxi:
			--dTax;
			break;
		case Card::Bus:
			--dBus;
			break;
		case Card::Underground:
			--dUnd;
			break;
		case Card::Black:
		case Card::Double:
		default:
			Exceptions::logic_error();
		}
	}
	return board.get_distance(dPos, fPos, dTax, dBus, dUnd);
}

template <Player Det>
std::uint8_t Evaluation::get_dist(const Position& pos, std::uint8_t fPos) const noexcept {
	const std::uint8_t dPos{ pos.pos<Det>() };
	const std::uint8_t dTax{ pos.card<Det, Card::Taxi>() };
	const std::uint8_t dBus{ pos.card<Det, Card::Bus>() };
	const std::uint8_t dUnd{ pos.card<Det, Card::Underground>() };
	return board.get_distance(dPos, fPos, dTax, dBus, dUnd);
}

template <Player Det>
std::uint8_t Evaluation::get_fast_dist(const Position& pos) const noexcept {
	const std::uint8_t fPos{ pos.pos<Player::F>() };
	const std::uint8_t dPos{ pos.pos<Det>() };
	return board.get_distance(dPos, fPos);
}

template <Player Det>
std::uint8_t Evaluation::get_fast_dist(const Position& pos, Move m) const noexcept {
	std::uint8_t fPos{ pos.pos<Player::F>() };
	std::uint8_t dPos{ pos.pos<Det>() };
	if (m.is_fug_move()) {
		fPos = m.fug_is_double() ? m.fug_to2() : m.fug_to1();
	} else {
		dPos = m.to<Det>();
	}
	return board.get_distance(dPos, fPos);
}

template <Player Det>
std::uint8_t Evaluation::get_fast_dist(const Position& pos, std::uint8_t fPos) const noexcept {
	const std::uint8_t dPos{ pos.pos<Det>() };
	return board.get_distance(dPos, fPos);
}

template <Player Det>
DetTrace Evaluation::get_single_det_trace(const Position& pos) const {
	DetTrace result{};

	result.exists = DetIndex<Det>::value < pos.det_amount();

	if (result.exists) {
		result.staticDist = board.get_distance(pos.pos<Player::F>(), pos.pos<Det>());
		const std::uint8_t cardDist{ board.get_distance(pos.pos<Player::F>(), pos.pos<Det>(), pos.card<Det, Card::Taxi>(), pos.card<Det, Card::Bus>(), pos.card<Det, Card::Underground>()) };
		result.canReach = cardDist != 255;
		result.cardDist = cardDist % 255;

		result.taxCards = pos.card<Det, Card::Taxi>();
		result.busCards = pos.card<Det, Card::Bus>();
		result.undCards = pos.card<Det, Card::Underground>();

		result.hasMoves = MoveGen::Det::has_moves(pos, DetIndex<Det>::value);

		result.psqt = util::narrow<std::uint8_t>(d_psqt_val(pos.pos<Player::D1>(), pos.card<Player::D1, Card::Taxi>(), pos.card<Player::D1, Card::Bus>(), pos.card<Player::D1, Card::Underground>()));
		result.psqtTax = util::narrow<std::uint8_t>(d_psqt_val(pos.pos<Player::D1>(), pos.card<Player::D1, Card::Taxi>(), 0, 0));
		result.psqtBus = util::narrow<std::uint8_t>(d_psqt_val(pos.pos<Player::D1>(), 0, pos.card<Player::D1, Card::Bus>(), 0));
		result.psqtUnd = util::narrow<std::uint8_t>(d_psqt_val(pos.pos<Player::D1>(), 0, 0, pos.card<Player::D1, Card::Underground>()));
	} else {
		result.staticDist = 0;
		result.canReach = false;
		result.cardDist = 0;

		result.taxCards = 0;
		result.busCards = 0;
		result.undCards = 0;

		result.hasMoves = false;

		result.psqt = 0;
		result.psqtTax = 0;
		result.psqtBus = 0;
		result.psqtUnd = 0;
	}

	return result;
}

std::array<DetTrace, 5> Evaluation::get_det_trace(const Position& pos) const {
	std::array<DetTrace, 5> result{};

	result.at(0) = get_single_det_trace<Player::D1>(pos);
	result.at(1) = get_single_det_trace<Player::D2>(pos);
	result.at(2) = get_single_det_trace<Player::D3>(pos);
	result.at(3) = get_single_det_trace<Player::D4>(pos);
	result.at(4) = get_single_det_trace<Player::D5>(pos);

	std::stable_sort(result.begin(), result.end());

	return result;
}

std::array<float, 4> Evaluation::get_dist_trace(const Position& pos) const {
	std::array<float, 4> result{};

	{
		std::int32_t realSum{ 0 };
		std::int32_t realMin{ 255 };

		const std::int32_t d1{ get_dist<Player::D1>(pos) };
		const std::int32_t d2{ get_dist<Player::D2>(pos) };
		const std::int32_t d3{ get_dist<Player::D3>(pos) };
		const std::int32_t d4{ get_dist<Player::D4>(pos) };
		const std::int32_t d5{ get_dist<Player::D4>(pos) };

		realSum += d1;
		realMin = std::min(realMin, d1);

		realSum += d2;
		realMin = std::min(realMin, d2);

		realSum += d3;
		realMin = std::min(realMin, d3);

		realSum += d4;
		realMin = std::min(realMin, d4);

		realSum += d5;
		realMin = std::min(realMin, d5);

		realSum %= 255;
		realMin %= 255;

		result.at(0) = realSum * 1.0f;
		result.at(1) = realMin * 1.0f;
	}

	float altAvgSum{ 0 };
	float altAvgMin{ 0 };
#ifdef POSITION_ALTERNATIVES
	std::int32_t cnt{ 0 };
	for (const std::uint8_t altPos : pos.alt_pos()) {
		std::int32_t altSum{ 0 };
		std::int32_t altMin{ 255 };

		const std::int32_t d1{ get_dist<Player::D1>(pos, altPos) };
		const std::int32_t d2{ get_dist<Player::D2>(pos, altPos) };
		const std::int32_t d3{ get_dist<Player::D3>(pos, altPos) };
		const std::int32_t d4{ get_dist<Player::D4>(pos, altPos) };
		const std::int32_t d5{ get_dist<Player::D4>(pos, altPos) };

		altSum += d1;
		altMin = std::min(altMin, d1);

		altSum += d2;
		altMin = std::min(altMin, d2);

		altSum += d3;
		altMin = std::min(altMin, d3);

		altSum += d4;
		altMin = std::min(altMin, d4);

		altSum += d5;
		altMin = std::min(altMin, d5);

		altSum %= 255;
		altMin %= 255;

		altAvgSum += altSum;
		altAvgMin += altMin;

		++cnt;
	}

	altAvgSum /= cnt;
	altAvgMin /= cnt;
#endif

	result.at(2) = altAvgSum;
	result.at(3) = altAvgMin;

	return result;
}


std::ostream& operator<<(std::ostream& os, const Evaluation::Trace& trace) {
	os << trace.distRealSum << ' '
		<< trace.distRealMin << ' '
		<< trace.distAvgSum << ' '
		<< trace.distAvgMin << ' '
		<< +trace.detStandingDist.at(0) << ' '
		<< +trace.detStandingDist.at(1) << ' '
		<< +trace.detStandingDist.at(2) << ' '
		<< +trace.detStandingDist.at(3) << ' '
		<< +trace.detStandingDist.at(4) << ' '
		<< trace.detCanReach.at(0) << ' '
		<< trace.detCanReach.at(1) << ' '
		<< trace.detCanReach.at(2) << ' '
		<< trace.detCanReach.at(3) << ' '
		<< trace.detCanReach.at(4) << ' '
		<< +trace.detCardDist.at(0) << ' '
		<< +trace.detCardDist.at(1) << ' '
		<< +trace.detCardDist.at(2) << ' '
		<< +trace.detCardDist.at(3) << ' '
		<< +trace.detCardDist.at(4) << ' '

		<< +trace.sumDetDetDist << ' '
		<< +trace.minDetDetDist << ' '

		<< +trace.fugTaxCards << ' '
		<< +trace.fugBusCards << ' '
		<< +trace.fugUndCards << ' '
		<< +trace.fugBlaCards << ' '
		<< +trace.fugDouCards << ' '

		<< +trace.detTaxCards.at(0) << ' '
		<< +trace.detTaxCards.at(1) << ' '
		<< +trace.detTaxCards.at(2) << ' '
		<< +trace.detTaxCards.at(3) << ' '
		<< +trace.detTaxCards.at(4) << ' '
		<< +trace.detBusCards.at(0) << ' '
		<< +trace.detBusCards.at(1) << ' '
		<< +trace.detBusCards.at(2) << ' '
		<< +trace.detBusCards.at(3) << ' '
		<< +trace.detBusCards.at(4) << ' '
		<< +trace.detUndCards.at(0) << ' '
		<< +trace.detUndCards.at(1) << ' '
		<< +trace.detUndCards.at(2) << ' '
		<< +trace.detUndCards.at(3) << ' '
		<< +trace.detUndCards.at(4) << ' '

		<< trace.detHasMoves.at(0) << ' '
		<< trace.detHasMoves.at(1) << ' '
		<< trace.detHasMoves.at(2) << ' '
		<< trace.detHasMoves.at(3) << ' '
		<< trace.detHasMoves.at(4) << ' '

#ifdef POSITION_ALTERNATIVES
		<< +trace.amountAltFugPos << ' '
#endif

		<< +trace.ply << ' '

		<< +trace.psqtFug << ' '
		<< +trace.psqtFugTax << ' '
		<< +trace.psqtFugBus << ' '
		<< +trace.psqtFugUnd << ' '

		<< +trace.psqtDet.at(0) << ' '
		<< +trace.psqtDet.at(1) << ' '
		<< +trace.psqtDet.at(2) << ' '
		<< +trace.psqtDet.at(3) << ' '
		<< +trace.psqtDet.at(4) << ' '
		<< +trace.psqtDetTax.at(0) << ' '
		<< +trace.psqtDetTax.at(1) << ' '
		<< +trace.psqtDetTax.at(2) << ' '
		<< +trace.psqtDetTax.at(3) << ' '
		<< +trace.psqtDetTax.at(4) << ' '
		<< +trace.psqtDetBus.at(0) << ' '
		<< +trace.psqtDetBus.at(1) << ' '
		<< +trace.psqtDetBus.at(2) << ' '
		<< +trace.psqtDetBus.at(3) << ' '
		<< +trace.psqtDetBus.at(4) << ' '
		<< +trace.psqtDetUnd.at(0) << ' '
		<< +trace.psqtDetUnd.at(1) << ' '
		<< +trace.psqtDetUnd.at(2) << ' '
		<< +trace.psqtDetUnd.at(3) << ' '
		<< +trace.psqtDetUnd.at(4);

	return os;
}

std::istream& operator>>(std::istream& is, Evaluation::Trace& trace) {
	std::array<int, 5> detStandingDist{};
	std::array<int, 5> detCardDist{};

	int sumDetDetDist{};
	int minDetDetDist{};

	int fugTaxCards{};
	int fugBusCards{};
	int fugUndCards{};
	int fugBlaCards{};
	int fugDouCards{};

	std::array<int, 5> detTaxCards{};
	std::array<int, 5> detBusCards{};
	std::array<int, 5> detUndCards{};

	int amountAltFugPos{};

	int ply{};

	int psqtFug{};
	int psqtFugTax{};
	int psqtFugBus{};
	int psqtFugUnd{};

	std::array<int, 5> psqtDet = {};
	std::array<int, 5> psqtDetTax = {};
	std::array<int, 5> psqtDetBus = {};
	std::array<int, 5> psqtDetUnd = {};

	is >> trace.distRealSum
		>> trace.distRealMin
		>> trace.distAvgSum
		>> trace.distAvgMin
		>> detStandingDist.at(0)
		>> detStandingDist.at(1)
		>> detStandingDist.at(2)
		>> detStandingDist.at(3)
		>> detStandingDist.at(4)
		>> trace.detCanReach.at(0)
		>> trace.detCanReach.at(1)
		>> trace.detCanReach.at(2)
		>> trace.detCanReach.at(3)
		>> trace.detCanReach.at(4)
		>> detCardDist.at(0)
		>> detCardDist.at(1)
		>> detCardDist.at(2)
		>> detCardDist.at(3)
		>> detCardDist.at(4)

		>> sumDetDetDist
		>> minDetDetDist

		>> fugTaxCards
		>> fugBusCards
		>> fugUndCards
		>> fugBlaCards
		>> fugDouCards

		>> detTaxCards.at(0)
		>> detTaxCards.at(1)
		>> detTaxCards.at(2)
		>> detTaxCards.at(3)
		>> detTaxCards.at(4)
		>> detBusCards.at(0)
		>> detBusCards.at(1)
		>> detBusCards.at(2)
		>> detBusCards.at(3)
		>> detBusCards.at(4)
		>> detUndCards.at(0)
		>> detUndCards.at(1)
		>> detUndCards.at(2)
		>> detUndCards.at(3)
		>> detUndCards.at(4)

		>> trace.detHasMoves.at(0)
		>> trace.detHasMoves.at(1)
		>> trace.detHasMoves.at(2)
		>> trace.detHasMoves.at(3)
		>> trace.detHasMoves.at(4)

		>> amountAltFugPos

		>> ply

		>> psqtFug
		>> psqtFugTax
		>> psqtFugBus
		>> psqtFugUnd

		>> psqtDet.at(0)
		>> psqtDet.at(1)
		>> psqtDet.at(2)
		>> psqtDet.at(3)
		>> psqtDet.at(4)
		>> psqtDetTax.at(0)
		>> psqtDetTax.at(1)
		>> psqtDetTax.at(2)
		>> psqtDetTax.at(3)
		>> psqtDetTax.at(4)
		>> psqtDetBus.at(0)
		>> psqtDetBus.at(1)
		>> psqtDetBus.at(2)
		>> psqtDetBus.at(3)
		>> psqtDetBus.at(4)
		>> psqtDetUnd.at(0)
		>> psqtDetUnd.at(1)
		>> psqtDetUnd.at(2)
		>> psqtDetUnd.at(3)
		>> psqtDetUnd.at(4);

	trace.detStandingDist.at(0) = static_cast<std::uint8_t>(detStandingDist.at(0));
	trace.detStandingDist.at(1) = static_cast<std::uint8_t>(detStandingDist.at(1));
	trace.detStandingDist.at(2) = static_cast<std::uint8_t>(detStandingDist.at(2));
	trace.detStandingDist.at(3) = static_cast<std::uint8_t>(detStandingDist.at(3));
	trace.detStandingDist.at(4) = static_cast<std::uint8_t>(detStandingDist.at(4));
	trace.detCardDist.at(0) = static_cast<std::uint8_t>(detCardDist.at(0));
	trace.detCardDist.at(1) = static_cast<std::uint8_t>(detCardDist.at(1));
	trace.detCardDist.at(2) = static_cast<std::uint8_t>(detCardDist.at(2));
	trace.detCardDist.at(3) = static_cast<std::uint8_t>(detCardDist.at(3));
	trace.detCardDist.at(4) = static_cast<std::uint8_t>(detCardDist.at(4));

	trace.sumDetDetDist = static_cast<std::uint8_t>(sumDetDetDist);
	trace.minDetDetDist = static_cast<std::uint8_t>(minDetDetDist);

	trace.fugTaxCards = static_cast<std::uint8_t>(fugTaxCards);
	trace.fugBusCards = static_cast<std::uint8_t>(fugBusCards);
	trace.fugUndCards = static_cast<std::uint8_t>(fugUndCards);
	trace.fugBlaCards = static_cast<std::uint8_t>(fugBlaCards);
	trace.fugDouCards = static_cast<std::uint8_t>(fugDouCards);

	trace.detTaxCards.at(0) = static_cast<std::uint8_t>(detTaxCards.at(0));
	trace.detTaxCards.at(1) = static_cast<std::uint8_t>(detTaxCards.at(1));
	trace.detTaxCards.at(2) = static_cast<std::uint8_t>(detTaxCards.at(2));
	trace.detTaxCards.at(3) = static_cast<std::uint8_t>(detTaxCards.at(3));
	trace.detTaxCards.at(4) = static_cast<std::uint8_t>(detTaxCards.at(4));
	trace.detBusCards.at(0) = static_cast<std::uint8_t>(detBusCards.at(0));
	trace.detBusCards.at(1) = static_cast<std::uint8_t>(detBusCards.at(1));
	trace.detBusCards.at(2) = static_cast<std::uint8_t>(detBusCards.at(2));
	trace.detBusCards.at(3) = static_cast<std::uint8_t>(detBusCards.at(3));
	trace.detBusCards.at(4) = static_cast<std::uint8_t>(detBusCards.at(4));
	trace.detUndCards.at(0) = static_cast<std::uint8_t>(detUndCards.at(0));
	trace.detUndCards.at(1) = static_cast<std::uint8_t>(detUndCards.at(1));
	trace.detUndCards.at(2) = static_cast<std::uint8_t>(detUndCards.at(2));
	trace.detUndCards.at(3) = static_cast<std::uint8_t>(detUndCards.at(3));
	trace.detUndCards.at(4) = static_cast<std::uint8_t>(detUndCards.at(4));

#ifdef POSITION_ALTERNATIVES
	trace.amountAltFugPos = static_cast<std::uint8_t>(amountAltFugPos);
#endif

	trace.ply = static_cast<std::uint8_t>(ply);

	trace.psqtFug = static_cast<std::uint8_t>(psqtFug);
	trace.psqtFugTax = static_cast<std::uint8_t>(psqtFugTax);
	trace.psqtFugBus = static_cast<std::uint8_t>(psqtFugBus);
	trace.psqtFugUnd = static_cast<std::uint8_t>(psqtFugUnd);

	trace.psqtDet.at(0) = static_cast<std::uint8_t>(psqtDet.at(0));
	trace.psqtDet.at(1) = static_cast<std::uint8_t>(psqtDet.at(1));
	trace.psqtDet.at(2) = static_cast<std::uint8_t>(psqtDet.at(2));
	trace.psqtDet.at(3) = static_cast<std::uint8_t>(psqtDet.at(3));
	trace.psqtDet.at(4) = static_cast<std::uint8_t>(psqtDet.at(4));
	trace.psqtDetTax.at(0) = static_cast<std::uint8_t>(psqtDetTax.at(0));
	trace.psqtDetTax.at(1) = static_cast<std::uint8_t>(psqtDetTax.at(1));
	trace.psqtDetTax.at(2) = static_cast<std::uint8_t>(psqtDetTax.at(2));
	trace.psqtDetTax.at(3) = static_cast<std::uint8_t>(psqtDetTax.at(3));
	trace.psqtDetTax.at(4) = static_cast<std::uint8_t>(psqtDetTax.at(4));
	trace.psqtDetBus.at(0) = static_cast<std::uint8_t>(psqtDetBus.at(0));
	trace.psqtDetBus.at(1) = static_cast<std::uint8_t>(psqtDetBus.at(1));
	trace.psqtDetBus.at(2) = static_cast<std::uint8_t>(psqtDetBus.at(2));
	trace.psqtDetBus.at(3) = static_cast<std::uint8_t>(psqtDetBus.at(3));
	trace.psqtDetBus.at(4) = static_cast<std::uint8_t>(psqtDetBus.at(4));
	trace.psqtDetUnd.at(0) = static_cast<std::uint8_t>(psqtDetUnd.at(0));
	trace.psqtDetUnd.at(1) = static_cast<std::uint8_t>(psqtDetUnd.at(1));
	trace.psqtDetUnd.at(2) = static_cast<std::uint8_t>(psqtDetUnd.at(2));
	trace.psqtDetUnd.at(3) = static_cast<std::uint8_t>(psqtDetUnd.at(3));
	trace.psqtDetUnd.at(4) = static_cast<std::uint8_t>(psqtDetUnd.at(4));

	return is;
}


EvaluationAuxiliary::EvaluationAuxiliary() noexcept(false) : re{ std::random_device{}() } {}

std::size_t EvaluationAuxiliary::choose_from_size(std::size_t size) {
	check(size != 0, __FILE__, __LINE__);
	std::uniform_int_distribution<std::size_t> distr{ 0, size - 1 };
	return distr(re);
}
