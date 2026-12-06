#pragma once

// used: memory api
#include <memory>
// used: std::vector
#include <vector>
#include <windows.h>
#include<optional>
#include "common.h"
#include"../include/patterns/patterns.hpp"
#include "keyvalue3.h"
#include"crt.h"
#include"pe64.h"
#pragma region memory_definitions
#pragma warning(push)
#pragma warning(disable: 6255) // '_alloca' indicates failure by raising a stack overflow exception. consider using '_malloca' instead
#define MEM_STACKALLOC(SIZE) _malloca(SIZE)
#pragma warning(pop)
#define MEM_STACKFREE(MEMORY) static_cast<void>(0)

#define MEM_PAD(SIZE)										\
private:												\
	char CS_CONCATENATE(pad_0, __COUNTER__)[SIZE]; \
public:
#pragma endregion

namespace MEM
{
	struct ModuleRange {
		const std::uint8_t* base = nullptr;
		std::size_t         size = 0;
	};
	struct Pattern {
		std::vector<std::uint8_t> bytes;   // 固定字节（通配位置填 0）
		std::vector<bool>         mask;    // true = 必须匹配，false = 通配
	};
	inline std::optional<Pattern> ParsePattern(std::string_view text);
	inline std::optional<ModuleRange> GetModuleRange(const wchar_t* name);
	[[nodiscard]] void* GetModuleBaseHandle(const wchar_t* wszModuleName);
	inline std::uint8_t* ScanRange(
		const std::uint8_t* start,
		std::size_t         size,
		const Pattern& pat);
	std::uint8_t* FindPattern(const wchar_t* module, std::string_view pattern);
    void* GetExportAddress(HMODULE hModule, const char* name);
	[[nodiscard]] bool GetSectionInfo(const void* hModuleBase, const char* szSectionName, std::uint8_t** ppSectionStart, std::size_t* pnSectionSize);
	/// 文本 → 字节数组 + 掩码
	/// @param[in]  szPattern       以 '\0' 结尾的文本特征码。每个字节必须是两位十六进制，
	///                             通配符只能是 '?' 或 '??'，且不能与十六进制字符相邻
	///                             （如 "?A"、"4?" 非法）。空字符串合法，返回 0。
	/// @returns 写入了多少个字节/掩码
	std::size_t PatternToBytes(const char* szPattern, std::uint8_t* pOutByteBuffer, char* szOutMaskBuffer);
	[[nodiscard]] std::vector<std::uint8_t*> FindPatternAllOccurrencesEx(const std::uint8_t* pRegionStart, const std::size_t nRegionSize, const std::uint8_t* arrByteBuffer, const std::size_t nByteCount, const char* szByteMask = nullptr);
	template <typename T, std::size_t nIndex, class CBaseClass, typename... Args_t>
	static   T CallVFunc(CBaseClass* thisptr, Args_t... argList)
	{
		using VirtualFn_t = T(*)(const void*, decltype(argList)...);
		return (*reinterpret_cast<VirtualFn_t* const*>(reinterpret_cast<std::uintptr_t>(thisptr)))[nIndex](thisptr, argList...);
	}
	// NL 原版：一次减法 + 一次无符号比较，同时查上下界
	__forceinline bool Valid(const void* p) noexcept
	{
		const auto v = reinterpret_cast<std::uintptr_t>(p);
		return (v - 0x10000) <= 0x7FFFFFFEFFFEULL;
	}
}