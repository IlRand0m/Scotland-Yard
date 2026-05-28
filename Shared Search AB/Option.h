#pragma once
#include <cstdint>

#include <functional>
#include <iosfwd>
#include <variant>


class OptionsMap;
class Option;




class BooleanOption {
public:
	using OnChange = std::function<void(const BooleanOption&)>;

	BooleanOption(OnChange onChange = nullptr) noexcept;
	BooleanOption(bool val, OnChange onChange = nullptr);

	operator bool() const noexcept;

	friend std::istream& operator>>(std::istream& is, BooleanOption& opt);

private:
	OnChange on_change;
	bool val;
};

class IntegralRangeOption {
public:
	using OnChange = std::function<void(const IntegralRangeOption&)>;

	IntegralRangeOption(OnChange onChange = nullptr) noexcept;
	IntegralRangeOption(std::int64_t val, std::int64_t min, std::int64_t max, OnChange onChange = nullptr);

	operator std::int64_t() const noexcept;

	friend std::istream& operator>>(std::istream& is, IntegralRangeOption& opt);

private:
	OnChange on_change;
	std::int64_t val;
	std::int64_t min;
	std::int64_t max;
};

class Option {
public:
	using OnChange = std::function<void(const Option&)>;

	Option() noexcept;

	Option& operator=(BooleanOption opt);
	Option& operator=(IntegralRangeOption opt);

	operator BooleanOption&();
	operator IntegralRangeOption&();

	operator BooleanOption() const;
	operator IntegralRangeOption() const;

	operator bool() const;
	operator std::int64_t() const;

	friend class OptionsMap;
	friend std::istream& operator>>(std::istream& is, Option& opt);

private:
	OptionsMap* parent;
	std::variant<BooleanOption, IntegralRangeOption> variant;
};
