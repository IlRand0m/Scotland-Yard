#pragma once
#include <cstdint>
#include "Card.h"

namespace Board {
	class ConnectionsHelper;

	class Field {
	public:
		Field() noexcept;
		Field(const Field&) noexcept;
		Field(Field&&) noexcept;
		Field& operator=(const Field&) noexcept;
		Field& operator=(Field&&) noexcept;
		~Field() noexcept;

		explicit Field(std::uint8_t id) noexcept;
		operator std::uint8_t() const noexcept;

		template <Card card>
		ConnectionsHelper connections() const noexcept = delete;

		template <>
		ConnectionsHelper connections<Card::Taxi>() const noexcept;
		template <>
		ConnectionsHelper connections<Card::Bus>() const noexcept;
		template <>
		ConnectionsHelper connections<Card::Underground>() const noexcept;
		template <>
		ConnectionsHelper connections<Card::Black>() const noexcept;

		bool operator==(Field o) const noexcept;
		bool operator!=(Field o) const noexcept;

	private:
		std::uint8_t m_id;
	};
}
