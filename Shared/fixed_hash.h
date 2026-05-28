#pragma once
#include <cstddef>


namespace fixed_hash {
	namespace detail {
		template <std::size_t Len>
		std::size_t hash_impl(const void* ptr) noexcept;
	}

	template <class T>
	std::size_t hash(const T& t) noexcept {
		return detail::hash_impl<sizeof(T)>(&t);
	}
}
