#pragma once
#include <any>


namespace Exceptions {
	[[noreturn]] void findresource_returned_null();
	[[noreturn]] void loadresource_returned_null();
	[[noreturn]] void resource_wrong_length();

	[[noreturn]] void bad_variant_access();

	[[noreturn]] void unimplemented();
	[[noreturn]] void noinput();
	[[noreturn]] void wronginput();
	[[noreturn]] void different_value(const char* fromType, const char* toType, std::any fromVal);
	[[noreturn]] void different_signedness(const char* fromType, const char* toType, std::any fromVal);
	[[noreturn]] void rdrand_failed();
	[[noreturn]] void hash_too_big();
	[[noreturn]] void logic_error();
	[[noreturn]] void bad_array_new_length();
	[[noreturn]] void not_null_given_nullptr();
	[[noreturn]] void illegal_move();
}
