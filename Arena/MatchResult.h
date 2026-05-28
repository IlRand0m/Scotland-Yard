#pragma once
enum class MatchResult {
	Ongoing,
	FugEscaped,
	DetNoMoves,
	DetCaughtFug,
	FugNoMoves
};

MatchResult operator-(MatchResult mr) noexcept;
