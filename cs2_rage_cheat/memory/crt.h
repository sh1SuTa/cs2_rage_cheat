#pragma once
#include <type_traits>
namespace CRT {
	template <typename C> requires (std::is_same_v<C, char> || std::is_same_v<C, wchar_t>)
		constexpr int StringCompareN(const C* tszLeft, const C* tszRight, std::size_t nCount)
	{
		using ComparisonType_t = std::conditional_t<std::is_same_v<C, char>, std::uint8_t, std::conditional_t<sizeof(wchar_t) == 2U, std::int16_t, std::int32_t>>;

		ComparisonType_t nLeft, nRight;
		while (nCount--)
		{
			nLeft = static_cast<ComparisonType_t>(*tszLeft++);
			nRight = static_cast<ComparisonType_t>(*tszRight++);

			if (nLeft != nRight)
				return nLeft - nRight;

			if (nLeft == C('\0'))
				break;
		}

		return 0;
	}
	[[nodiscard]] constexpr bool IsDigit(const std::uint8_t uChar)
	{
		return (uChar >= '0' && uChar <= '9');
	}
	[[nodiscard]] constexpr std::uint32_t CharToHexInt(const std::uint8_t uChar)
	{
		const std::uint8_t uCharLower = (uChar | ('a' ^ 'A'));
		return ((uCharLower >= 'a' && uCharLower <= 'f') ? (uCharLower - 'a' + 0xA) : (IsDigit(uChar) ? (uChar - '0') : 0x0));
	}
	template <typename C> requires (std::is_same_v<C, char> || std::is_same_v<C, wchar_t>)
		constexpr int StringCompare(const C* tszLeft, const C* tszRight)
	{
		if (tszLeft == nullptr)
			return -1;

		if (tszRight == nullptr)
			return 1;

		using ComparisonType_t = std::conditional_t<std::is_same_v<C, char>, std::uint8_t, std::conditional_t<sizeof(wchar_t) == 2U, std::int16_t, std::int32_t>>;

		ComparisonType_t nLeft, nRight;
		do
		{
			nLeft = static_cast<ComparisonType_t>(*tszLeft++);
			nRight = static_cast<ComparisonType_t>(*tszRight++);

			if (nLeft == C('\0'))
				break;
		} while (nLeft == nRight);

		return nLeft - nRight;
	}
}
