#pragma once
#include <gsl/span>


class CommandLine {
public:
	CommandLine(gsl::span<const char* const> args) noexcept;

	bool any_args() const noexcept;

	gsl::span<const char* const>::iterator begin();
	gsl::span<const char* const>::iterator end() noexcept;
	gsl::span<const char* const>::iterator cbegin() const;
	gsl::span<const char* const>::iterator cend() const noexcept;
	gsl::span<const char* const>::iterator begin() const;
	gsl::span<const char* const>::iterator end() const noexcept;

private:
	gsl::span<const char* const> args;
};
