#include "pch.h"

#include "Resources.h"

#include <cstdint>

#include <array>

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
#include "resource.h"

#include <gsl/span>

#include "Exceptions.h"


namespace {
	template <class T, std::size_t L>
	gsl::span<T, L> get_resource(int src) {
		const HRSRC res{ FindResource(nullptr, MAKEINTRESOURCE(src), RT_RCDATA) };
		if (!res) {
			Exceptions::findresource_returned_null();
		}
		const HGLOBAL res_handle{ LoadResource(nullptr, res) };
		if (!res_handle) {
			Exceptions::loadresource_returned_null();
		}
		T* ptr{ static_cast<T*>(LockResource(res_handle)) };
		const std::size_t len{ SizeofResource(nullptr, res) };
		if (sizeof(T) * L != len) {
			Exceptions::resource_wrong_length();
		}
		return gsl::span<T, L>{ ptr, len / sizeof(T) };
	}
}

namespace Resources {
	gsl::span<const std::array<std::uint8_t, 19701>, 406> distdata() {
		return get_resource<const std::array<std::uint8_t, 19701>, 406>(IDR_RCDATA1);
	}
}

#undef WIN32_LEAN_AND_MEAN
#undef NOATOM
#undef NOGDI
#undef NOGDICAPMASKS
#undef NOMETAFILE
#undef NOMINMAX
#undef NOMSG
#undef NOOPENFILE
#undef NORASTEROPS
#undef NOSCROLL
#undef NOSOUND
#undef NOSYSMETRICS
#undef NOTEXTMETRIC
#undef NOWH
#undef NOCOMM
#undef NOKANJI
#undef NOCRYPT
#undef NOMCX
#undef NOIME
