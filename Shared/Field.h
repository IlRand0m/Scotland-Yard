#pragma once
#include <cstdint>


enum class Card : std::uint8_t;
class ConnectionsHelper;

class Field {
public:
	Field(const Field&) noexcept;
	Field(Field&&) noexcept;
	Field& operator=(const Field&) noexcept;
	Field& operator=(Field&&) noexcept;
	~Field() noexcept;

	explicit Field(unsigned id) noexcept;
	explicit operator unsigned() const noexcept;

	template <Card card>
	ConnectionsHelper connections() const;

	ConnectionsHelper connections(Card card) const;

private:
	unsigned m_id;
};
