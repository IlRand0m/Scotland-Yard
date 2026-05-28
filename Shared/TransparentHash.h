#pragma once
#include <functional>
#include <type_traits>

class TransparentHash {
public:
	template <class T>
	std::size_t operator()(T&& v) const noexcept(noexcept(std::hash<std::decay_t<T>>{}(v))) {
		return std::hash<std::decay_t<T>>{}(v);
	}
};
