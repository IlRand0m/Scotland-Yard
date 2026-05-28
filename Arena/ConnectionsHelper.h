#pragma once
#include <cstdint>
#include <array>

namespace Board {
	class ConnectionsHelper {
	public:
		ConnectionsHelper() = delete;
		ConnectionsHelper(const ConnectionsHelper&) noexcept;
		ConnectionsHelper(ConnectionsHelper&&) noexcept;
		ConnectionsHelper& operator=(const ConnectionsHelper&) noexcept;
		ConnectionsHelper& operator=(ConnectionsHelper&&) noexcept;
		~ConnectionsHelper() noexcept;

		ConnectionsHelper(std::uint16_t nbeg, std::uint16_t nend) noexcept;

		std::array<std::uint8_t, 1792>::const_iterator begin() const noexcept;
		std::array<std::uint8_t, 1792>::const_iterator end() const noexcept;

	private:
		std::uint16_t m_beg;
		std::uint16_t m_end;
	};
}
