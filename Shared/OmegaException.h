#pragma once
#include <exception>
#include <source_location>
#include <sstream>
#include <stacktrace>
#include <string>
#include <utility>


class OmegaExceptionBase : public std::exception {
public:
	OmegaExceptionBase(std::string string = {}, std::source_location location = std::source_location::current(), std::stacktrace trace = std::stacktrace::current());

	OmegaExceptionBase(const OmegaExceptionBase&);
	OmegaExceptionBase(OmegaExceptionBase&&) noexcept;
	OmegaExceptionBase& operator=(const OmegaExceptionBase&);
	OmegaExceptionBase& operator=(OmegaExceptionBase&&) noexcept;
	~OmegaExceptionBase() noexcept override;

	const char* what() const noexcept override;

	virtual std::string& str() noexcept;

	virtual const std::string& str() const noexcept;

protected:
	std::string string;
	std::source_location location;
	std::stacktrace trace;
};

template <class Data = void>
class OmegaException final : public OmegaExceptionBase {
public:
	OmegaException(std::string str, Data data) : OmegaExceptionBase{ std::move(str) }, data{ std::move(data) } {
		init_str();
	}

	using OmegaExceptionBase::OmegaExceptionBase;

	OmegaException(const OmegaException&) = default;
	OmegaException(OmegaException&&) noexcept = default;
	OmegaException& operator=(const OmegaException&) = default;
	OmegaException& operator=(OmegaException&&) noexcept = default;
	~OmegaException() noexcept override = default;

private:
	Data data;

	void init_str() {
		std::stringstream ss{};

		if (!string.empty()) {
			ss << string << '\n';
		}

		ss << data
			<< '\n'
			<< location.file_name()
			<< ':'
			<< location.function_name()
			<< ':'
			<< location.line()
			<< ':'
			<< location.column();

		for (const std::stacktrace_entry& e : trace) {
			ss << '\n' << e.source_file() << ':' << e.source_line() << ':' << e.description();
		}
		ss << '\n';

		string = ss.str();
	}
};

template <>
class OmegaException <void> final : public OmegaExceptionBase {
public:
	OmegaException(std::string str = {});

	using OmegaExceptionBase::OmegaExceptionBase;

	OmegaException(const OmegaException&);
	OmegaException(OmegaException&&) noexcept;
	OmegaException& operator=(const OmegaException&);
	OmegaException& operator=(OmegaException&&) noexcept;
	~OmegaException() noexcept override;

private:
	void init_str();
};

OmegaException(const char*) -> OmegaException<void>;
