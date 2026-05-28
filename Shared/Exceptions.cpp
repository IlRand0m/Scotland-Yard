#include "pch.h"
#include "Exceptions.h"

#include <cstdint>

#include <any>
#include <ostream>

#include "OmegaException.h"


namespace {
	struct NarrowData {
	public:
		const char* fromType{};
		const char* toType{};
		std::any fromVal{};
	};

	std::ostream& operator<<(std::ostream& os, const NarrowData& data) {
		os << data.fromType << '\n'
			<< data.toType << '\n';
		if (data.fromVal.has_value()) {
			if (data.fromVal.type() == typeid(std::int64_t)) {
				os << std::any_cast<std::int64_t>(data.fromVal);
			} else if (data.fromVal.type() == typeid(std::size_t)) {
				os << std::any_cast<std::size_t>(data.fromVal);
			} else {
				os << "unknown type";
			}
		}
		return os;
	}
}

namespace Exceptions {
	void findresource_returned_null() {
		throw OmegaException{ "FindResource returned null value" };
	}

	void loadresource_returned_null() {
		throw OmegaException{ "LoadResource returned null value" };
	}

	void resource_wrong_length() {
		throw OmegaException{ "SizeofResource returned value inconsistent with expected result" };
	}

	void bad_variant_access() {
		throw OmegaException{ "Attempted to get a type from a variant that it did not hold" };
	}

	void unimplemented() {
		throw OmegaException{ "Attempted to use functionality that is currently unimplemented" };
	}

	void noinput() {
		throw OmegaException{ "No input received when some is required" };
	}

	void wronginput() {
		throw OmegaException{ "Input was incorrect while in a context with trusted source" };
	}

	void different_value(const char* fromType, const char* toType, std::any fromVal) {
		throw OmegaException{ "Narrowing of type produced different value", NarrowData{ fromType, toType, fromVal } };
	}

	void different_signedness(const char* fromType, const char* toType, std::any fromVal) {
		throw OmegaException{ "Narrowing of type produced different sign", NarrowData{ fromType, toType, fromVal } };
	}

	void rdrand_failed() {
		throw OmegaException{ "RDRAND has failed" };
	}

	void hash_too_big() {
		throw OmegaException{ "Transposition table allocation was too big" };
	}

	void logic_error() {
		throw OmegaException{ "A logically guaranteed condition has been violated" };//memory corruption???
	}

	void bad_array_new_length() {
		throw OmegaException{ "Bad array new length" };
	}

	void not_null_given_nullptr() {
		throw OmegaException{ "A not_null pointer wrapper was given a nullptr" };
	}

    void illegal_move() {
		throw OmegaException{ "Position was to make a move while checking for legality, provided move was invalid" };
	}
}
