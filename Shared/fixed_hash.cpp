#include "pch.h"

#include <fixed_hash.h>

#include <cstdint>

#include <type_traits>


namespace fixed_hash::detail {
	constexpr std::size_t Base{ std::conditional_t<std::is_same_v<std::size_t, std::uint64_t>, std::integral_constant<std::uint64_t, 14695981039346656037ULL>, std::integral_constant<std::uint32_t, 2166136261U>>::value };
	constexpr std::size_t Mult{ std::conditional_t<std::is_same_v<std::size_t, std::uint64_t>, std::integral_constant<std::uint64_t, 1099511628211ULL>, std::integral_constant<std::uint32_t, 16777619U>>::value };

	template <std::size_t Len>
	std::size_t hash_impl(const void* ptr) noexcept {
		const unsigned char* p{ static_cast<const unsigned char*>(ptr) };
		std::size_t val{ Base };
		for (const unsigned char* end{ p + Len }; p != end; ++p) {
			val ^= static_cast<std::size_t>(*p);
			val *= Mult;
		}
		return val;
	}
}

template std::size_t fixed_hash::detail::hash_impl<54>(const void* ptr) noexcept;
template std::size_t fixed_hash::detail::hash_impl<52>(const void* ptr) noexcept;
template std::size_t fixed_hash::detail::hash_impl<51>(const void* ptr) noexcept;
template std::size_t fixed_hash::detail::hash_impl<29>(const void* ptr) noexcept;
template std::size_t fixed_hash::detail::hash_impl<27>(const void* ptr) noexcept;
template std::size_t fixed_hash::detail::hash_impl<26>(const void* ptr) noexcept;
