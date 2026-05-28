#include "pch.h"

#include "OmegaException.h"

#include <sstream>


OmegaExceptionBase::OmegaExceptionBase(std::string string, std::source_location location, std::stacktrace trace)
	: string{ std::move(string) }, location{ std::move(location) }, trace{ std::move(trace) } {}

OmegaExceptionBase::~OmegaExceptionBase() noexcept = default;

const char* OmegaExceptionBase::what() const noexcept {
	return string.c_str();
}

std::string& OmegaExceptionBase::str() noexcept {
	return string;
}

const std::string& OmegaExceptionBase::str() const noexcept {
	return string;
}

OmegaException<void>::OmegaException(std::string str) : OmegaExceptionBase{ std::move(str) } {
	init_str();
}

OmegaException<void>::~OmegaException() noexcept = default;

void OmegaException<void>::init_str() {
	std::stringstream ss{};

	if (!string.empty()) {
		ss << string << '\n';
	}

	ss << location.file_name()
		<< ':'
		<< location.function_name()
		<< ':'
		<< location.line()
		<< ':'
		<< location.column();

	for (const std::stacktrace_entry& e : trace) {
		ss << "\n\t" << e.source_file() << ':' << e.source_line() << " : " << e.description();
	}
	ss << '\n';

	string = ss.str();
}
