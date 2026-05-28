#include "pch.h"

#include "CommandLine.h"

#include <gsl/span>


CommandLine::CommandLine(gsl::span<const char* const> args) noexcept : args{ args } {}

bool CommandLine::any_args() const noexcept {
    return args.size() > 1;//first argument (executable location) does not count
}

gsl::span<const char* const>::iterator CommandLine::begin() {
	return std::next(args.begin());
}

gsl::span<const char* const>::iterator CommandLine::end() noexcept {
	return args.end();
}

gsl::span<const char* const>::iterator CommandLine::cbegin() const {
	return std::next(args.begin());
}

gsl::span<const char* const>::iterator CommandLine::cend() const noexcept {
	return args.end();
}

gsl::span<const char* const>::iterator CommandLine::begin() const {
	return std::next(args.begin());
}

gsl::span<const char* const>::iterator CommandLine::end() const noexcept {
	return args.end();
}
