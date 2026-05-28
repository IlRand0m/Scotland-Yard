#include "pch.h"
#include "Cards.h"

#include <cstdint>

#include <array>
#include <fstream>
#include <iosfwd>
#include <utility>


namespace Cards {
	namespace {
		constexpr std::size_t FTaxMax{ 55 };
		constexpr std::size_t FBusMax{ 44 };
		constexpr std::size_t FUndMax{ 24 };
		constexpr std::size_t FBlaMax{ 6 };
		constexpr std::size_t FDouMax{ 3 };

		constexpr std::array<std::int8_t, FTaxMax> fTaxVals{ []() {
			std::array<std::int8_t, FTaxMax> result{};
			result[1] = 32;
			for (std::size_t i{ 2 }; i < FTaxMax; ++i) {
				result[i] = std::max<std::int8_t>(1, result[i - 1] >> 1);
			}
			result[0] = -result[1] + (result[2] >> 1);
			//-> { -24, 32, 16, 8, 4, 2, 1, 1, ... }
			return result;
		}() };

		constexpr std::array<std::int8_t, FBusMax> fBusVals{ []() {
			std::array<std::int8_t, FBusMax> result{};
			for (std::uint32_t i{ 1 }; i < 5; ++i) {
				std::int64_t tmp{ i };
				tmp -= 6;
				tmp *= tmp;
				result.at(i) = static_cast<std::int8_t>(tmp);
			}
			for (std::uint32_t i{ 5 }; i < FBusMax; ++i) {
				result.at(i) = 1;
			}
			result.at(0) = -result.at(1) + (result.at(2) >> 1);
			//-> { -17, 25, 16, 9, 4, 1, 1, ... }
			return result;
		}() };

		constexpr std::array<std::int8_t, FUndMax> fUndVals{ []() {
			std::array<std::int8_t, FUndMax> result{};
			result[1] = 32;
			result[2] = 23;
			result[3] = 16;
			result[4] = 11;
			result[5] = 8;
			result[6] = 6;
			result[7] = 4;
			result[8] = 3;
			result[9] = 2;
			//for (std::uint32_t i{ 1 }; i < 12; ++i) {
				//result.at(i) = std::lround(std::pow(2, -0.5 * i + 5.5));
			//}
			for (std::uint32_t i{ 10 }; i < FUndMax; ++i) {
				result.at(i) = 1;
			}
			result.at(0) = -result.at(1) + (result.at(2) >> 1);
			//-> { -21, 32, 23, 16, 11, 8, 6, 4, 3, 2, 1, 1, ... }
			return result;
		}() };

		constexpr std::array<std::int8_t, FBlaMax> fBlaVals{ []() {
			std::array<std::int8_t, FBlaMax> result{};
			for (std::uint32_t i{ 1 }; i < 6; ++i) {
				result.at(i) = static_cast<std::int8_t>(25 - (static_cast<std::int32_t>(i) - 1) * 5);
			}
			result.at(0) = -result.at(1) + (result.at(2) >> 1);
			//-> { -15, 25, 20, 15, 10, 5 }
			return result;
		}() };

		constexpr std::array<std::int16_t, FDouMax> fDouVals{ []() {
			std::array<std::int16_t, FDouMax> result{};
			for (std::uint32_t i{ 1 }; i < 3; ++i) {
				result.at(i) = 1 << (14 - i);
			}
			result.at(0) = -result.at(1) + (result.at(2) >> 1);
			//-> { -6144, 8192, 4096 }
			return result;
		}() };

		constexpr std::int16_t f_cards_acc_val(std::uint8_t tax, std::uint8_t bus, std::uint8_t und, std::uint8_t bla, std::uint8_t dou) {
			std::int32_t result{ 0 };
			for (std::uint8_t i{ 0ui8 }; i <= tax; ++i) {
				result += fTaxVals.at(i);
			}
			for (std::uint8_t i{ 0ui8 }; i <= bus; ++i) {
				result += fBusVals.at(i);
			}
			for (std::uint8_t i{ 0ui8 }; i <= und; ++i) {
				result += fUndVals.at(i);
			}
			for (std::uint8_t i{ 0ui8 }; i <= bla; ++i) {
				result += fBlaVals.at(i);
			}
			for (std::uint8_t i{ 0ui8 }; i <= dou; ++i) {
				result += fDouVals.at(i);
			}
			return static_cast<std::int16_t>(result);
		}

		constexpr std::size_t bus_idx_mul{ FTaxMax };
		constexpr std::size_t und_idx_mul{ bus_idx_mul * FBusMax };
		constexpr std::size_t bla_idx_mul{ und_idx_mul * FUndMax };
		constexpr std::size_t dou_idx_mul{ bla_idx_mul * FBlaMax };
		constexpr std::size_t all_idx_mul{ dou_idx_mul * FDouMax };
		constexpr std::size_t f_cards_idx(std::uint8_t tax, std::uint8_t bus, std::uint8_t und, std::uint8_t bla, std::uint8_t dou) {
			const std::size_t tax_val{ tax };
			const std::size_t bus_val{ bus_idx_mul * bus };
			const std::size_t und_val{ und_idx_mul * und };
			const std::size_t bla_val{ bla_idx_mul * bla };
			const std::size_t dou_val{ dou_idx_mul * dou };
			const std::size_t result{ tax_val + bus_val + und_val + bla_val + dou_val };
			return result;
		}

		std::array<std::int16_t, all_idx_mul> fCardVals{};
	}

	void print_f_cards_arr() {
		for (uint8_t tax{ 0ui8 }; tax < FTaxMax; ++tax) {
			for (uint8_t bus{ 0ui8 }; bus < FBusMax; ++bus) {
				for (uint8_t und{ 0ui8 }; und < FUndMax; ++und) {
					for (uint8_t bla{ 0ui8 }; bla < FBlaMax; ++bla) {
						for (uint8_t dou{ 0ui8 }; dou < FDouMax; ++dou) {
							fCardVals.at(f_cards_idx(tax, bus, und, bla, dou)) = f_cards_acc_val(tax, bus, und, bla, dou);
						}
					}
				}
			}
		}

		{
			std::ofstream o{ "cards_text_f.txt" };
			o << "constexpr std::array<std::int16_t, " << all_idx_mul << "> fCardVals = { {\n";
			int ctr{ 0 };
			for (const auto v : fCardVals) {
				o << v << ',';
				++ctr;
				if (ctr == all_idx_mul / 1024) {
					o << '\n';
					ctr = 0;
				}
			}
			o << "} };";
		}
		{
			std::ofstream o{ "cards_text_f.bin", std::ios::binary };
			for (const auto v : fCardVals) {
				o.write(reinterpret_cast<const char*>(&v), sizeof(v));
			}
		}
	}

	namespace {
		constexpr std::size_t DTaxMax{ 11 };
		constexpr std::size_t DBusMax{ 9 };
		constexpr std::size_t DUndMax{ 5 };

		constexpr std::array<std::int16_t, DTaxMax> dTaxVals{ []() {
			std::array<std::int16_t, DTaxMax> result{};
			result.at(1) = 1024;
			for (std::uint32_t i{ 2 }; i < 11; ++i) {
				result.at(i) = std::max<std::int16_t>(1, result.at(i - 1i64) >> 1);
			}
			result.at(0) = static_cast<std::int16_t>(-result.at(1) + (result.at(2) >> 1));
			return result;
		}() };

		constexpr std::array<std::int8_t, DBusMax> dBusVals{ []() {
			std::array<std::int8_t, DBusMax> result{};
			for (std::uint32_t i{ 1 }; i < 9; ++i) {
				std::int64_t tmp{ i };
				tmp -= 10;
				tmp *= tmp;
				result.at(i) = static_cast<std::int8_t>(tmp);
			}
			result.at(0) = -result.at(1) + (result.at(2) >> 1);
			//-> { -17, 25, 16, 9, 4, 1, 1, ... }
			return result;
		}() };

		constexpr std::array<std::int8_t, DUndMax> dUndVals{ []() {
			std::array<std::int8_t, DUndMax> result{};
			result[1] = 32;
			result[2] = 23;
			result[3] = 16;
			result[4] = 11;
			result.at(0) = -result.at(1) + (result.at(2) >> 1);
			//-> { -21, 32, 23, 16, 11, 8, 6, 4, 3, 2, 1, 1, ... }
			return result;
		}() };

		constexpr std::int16_t d_cards_acc_val(std::uint8_t tax, std::uint8_t bus, std::uint8_t und) {
			std::int32_t result{ 0 };
			for (uint8_t i{ 0 }; i <= tax; ++i) {
				result += dTaxVals.at(i);
			}
			for (uint8_t i{ 0 }; i <= bus; ++i) {
				result += dBusVals.at(i);
			}
			for (uint8_t i{ 0 }; i <= und; ++i) {
				result += dUndVals.at(i);
			}
			return static_cast<std::int16_t>(result);
		}

		constexpr std::size_t dbus_idx_mul{ DTaxMax };
		constexpr std::size_t dund_idx_mul{ dbus_idx_mul * DBusMax };
		constexpr std::size_t dall_idx_mul{ dund_idx_mul * DUndMax };
		constexpr std::size_t d_cards_idx(std::uint8_t tax, std::uint8_t bus, std::uint8_t und) {
			const std::size_t tax_val{ tax };
			const std::size_t bus_val{ dbus_idx_mul * bus };
			const std::size_t und_val{ dund_idx_mul * und };
			const std::size_t result{ tax_val + bus_val + und_val };
			return result;
		}

		std::array<std::int16_t, dall_idx_mul> dCardVals{};
	}

	void print_d_cards_arr() {
		for (uint8_t tax{ 0ui8 }; tax <= 10ui8; ++tax) {
			for (uint8_t bus{ 0ui8 }; bus <= 8ui8; ++bus) {
				for (uint8_t und{ 0ui8 }; und <= 4ui8; ++und) {
					dCardVals.at(d_cards_idx(tax, bus, und)) = d_cards_acc_val(tax, bus, und);
				}
			}
		}

		{
			std::ofstream o{ "cards_text_d.txt" };
			o << "constexpr std::array<std::int16_t, " << dall_idx_mul << "> dCardVals = { {\n";
			int ctr{ 0 };
			for (const auto v : dCardVals) {
				o << v << ',';
				++ctr;
				if (ctr == dall_idx_mul / 25) {
					o << '\n';
					ctr = 0;
				}
			}
			o << "\n} };";
		}
		{
			std::ofstream o{ "cards_text_d.bin", std::ios::binary };
			for (const auto v : dCardVals) {
				o.write(reinterpret_cast<const char*>(&v), sizeof(v));
			}
		}
	}
}
