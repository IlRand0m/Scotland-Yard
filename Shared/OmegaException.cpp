#include <pch.h>
#include "OmegaException.h"

#include <source_location>
#include <sstream>
#include <stacktrace>
#include <string>
#include <utility>


OmegaExceptionBase::OmegaExceptionBase(std::string string, std::source_location location, std::stacktrace trace)
	: string{ std::move(string) }, location{ std::move(location) }, trace{ std::move(trace) } {}

OmegaExceptionBase::OmegaExceptionBase(const OmegaExceptionBase&) = default;
OmegaExceptionBase::OmegaExceptionBase(OmegaExceptionBase&&) noexcept = default;
OmegaExceptionBase& OmegaExceptionBase::operator=(const OmegaExceptionBase&) = default;
OmegaExceptionBase& OmegaExceptionBase::operator=(OmegaExceptionBase&&) noexcept = default;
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

OmegaException<void>::OmegaException(const OmegaException&) = default;
OmegaException<void>::OmegaException(OmegaException&&) noexcept = default;
OmegaException<void>& OmegaException<void>::operator=(const OmegaException&) = default;
OmegaException<void>& OmegaException<void>::operator=(OmegaException&&) noexcept = default;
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
