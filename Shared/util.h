#pragma once
#include <concepts>
#include <type_traits>
#include <typeinfo>

#include <gsl/span>

#include "Exceptions.h"


enum class Hint {
	NTA,
	T0,
	T1,
	T2
};

namespace util {
	namespace {
		template <std::integral T, std::integral U>
		using different_signedness = std::bool_constant<std::is_signed<T>::value != std::is_signed<U>::value>;

		template <std::integral T, std::integral U>
		static inline constexpr bool different_signedness_v{ different_signedness<T, U>::value };
	}

	template <std::integral T, std::integral U>
	constexpr T narrow_cast(U u) {
#pragma warning(suppress: 26472)
		return static_cast<T>(u);
	}

	template <std::integral T, std::integral U>
	constexpr T narrow(U u) {
#pragma warning(suppress: 26472)
		T t{ static_cast<T>(u) };
#pragma warning(suppress: 26472)
		if (static_cast<U>(t) != u) {
			Exceptions::different_value(typeid(U).name(), typeid(T).name(), u);
		}
		if constexpr (different_signedness_v<T, U>) {
			if ((t < T{}) != (u < U{})) {
				Exceptions::different_signedness(typeid(U).name(), typeid(T).name(), u);
			}
		}
		return t;
	}


	template <class T>
	decltype(auto) at(T& cont, std::size_t i, std::size_t size) {
		if (!(i < size)) {
			Exceptions::logic_error();
		}
#pragma warning(suppress: 26458 26823)
		return cont[i];
	}


	template <class T>
	requires(std::is_pointer_v<T>)
	class not_null {
		public:
			not_null() = delete;
			constexpr not_null(const not_null&) noexcept = default;
			constexpr not_null(not_null&&) noexcept = default;
			constexpr not_null& operator=(const not_null&) noexcept = default;
			constexpr not_null& operator=(not_null&&) noexcept = default;
			~not_null() noexcept = default;
			/*implicit*/ constexpr not_null(T p) : ptr{ p } {
				if (p == nullptr) {
					Exceptions::not_null_given_nullptr();
				}
			}
			constexpr not_null& operator=(T p) noexcept {
				if (p == nullptr) {
					Exceptions::not_null_given_nullptr();
				}
				ptr = p;
				return *this;
			}
			not_null(std::nullptr_t) = delete;

			operator T() const noexcept { return ptr; }
			T operator->() const noexcept { return ptr; }
			decltype(auto) operator*() const noexcept { return *ptr; }
		private:
			T ptr;
	};


	template <Hint Type>
	void prefetch(const void*) noexcept = delete;

	template <>
	void prefetch<Hint::NTA>(const void* ptr) noexcept;

	template <>
	void prefetch<Hint::T0>(const void* ptr) noexcept;
	template <>
	void prefetch<Hint::T1>(const void* ptr) noexcept;
	template <>
	void prefetch<Hint::T2>(const void* ptr) noexcept;


	void tolower(gsl::span<char> str);
}
