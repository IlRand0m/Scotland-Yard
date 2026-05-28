#include "pch.h"

#include "ConditionCheck.h"

#include <ostream>

#include <gsl/pointers>

#include "OmegaException.h"


namespace {
	struct CheckData {
	public:
		gsl::not_null<const char*> file;
		int line;
	};

	std::ostream& operator<<(std::ostream& os, CheckData data) {
		return os << data.file << ':' << data.line;
	}
}

void check(bool cond, const char* file, int line) {
	if (not cond) {
		throw OmegaException{ "Condition was violated!", CheckData{ file, line } };
	}
}
