#include "pch.h"
#include "ConnectionsHelper.h"

namespace Board {
	ConnectionsHelper::ConnectionsHelper(const ConnectionsHelper&) noexcept = default;
	ConnectionsHelper::ConnectionsHelper(ConnectionsHelper&&) noexcept = default;
	ConnectionsHelper& ConnectionsHelper::operator=(const ConnectionsHelper&) noexcept = default;
	ConnectionsHelper& ConnectionsHelper::operator=(ConnectionsHelper&&) noexcept = default;
	ConnectionsHelper::~ConnectionsHelper() noexcept = default;

	ConnectionsHelper::ConnectionsHelper(std::uint16_t nbeg, std::uint16_t nend) noexcept : m_beg{ nbeg }, m_end{ nend } {}
}
