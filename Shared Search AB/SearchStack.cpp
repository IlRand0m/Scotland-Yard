#include "pch.h"

#include "SearchStack.h"


namespace Search {
	Stack::Stack() noexcept = default;
	Stack::Stack(const Stack&) noexcept = default;
	Stack::Stack(Stack&&) noexcept = default;
	Stack& Stack::operator=(const Stack&) noexcept = default;
	Stack& Stack::operator=(Stack&&) noexcept = default;
	Stack::~Stack() noexcept = default;
}
