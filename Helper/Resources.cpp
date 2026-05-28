#include "pch.h"

#include "Resources.h"

#include <cassert>
#include <cstdint>

#include <array>
#include <exception>
#define WIN32_LEAN_AND_MEAN
#define NOATOM
#define NOGDI
#define NOGDICAPMASKS
#define NOMETAFILE
#define NOMINMAX
#define NOMSG
#define NOOPENFILE
#define NORASTEROPS
#define NOSCROLL
#define NOSOUND
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOWH
#define NOCOMM
#define NOKANJI
#define NOCRYPT
#define NOMCX
#define NOIME
#include <Windows.h>

#include <gsl/span>

#include "resource.h"


namespace {
	template <class T, std::size_t L>
	gsl::span<T, L> get_resource(int src) {
		const HRSRC res{ FindResource(nullptr, MAKEINTRESOURCE(src), RT_RCDATA) };
		if (!res) {
			throw std::exception{};
		}
		const HGLOBAL res_handle{ LoadResource(nullptr, res) };
		if (!res_handle) {
			throw std::exception{};
		}
		T* ptr{ static_cast<T*>(LockResource(res_handle)) };
		const std::size_t len{ SizeofResource(nullptr, res) / sizeof(T) };
		assert(L == len);
		return gsl::span<T, L>{ ptr, len };
	}
}

namespace Resources {
	gsl::span<const std::array<std::uint8_t, 19701>, 406> distdata() {
		throw std::exception{};
	}
}
