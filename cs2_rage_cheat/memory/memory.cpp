#include"memory.h"

std::optional<MEM::Pattern> MEM::ParsePattern(std::string_view text)
{
    Pattern pat;
    std::size_t i = 0;

    auto is_space = [](char c) {
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
        };
    auto hex_val = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
        };

    while (i < text.size()) {
        while (i < text.size() && is_space(text[i])) ++i;
        if (i >= text.size()) break;

        if (text[i] == '?') {
            // 吞掉 "?" 或 "??"
            ++i;
            if (i < text.size() && text[i] == '?') ++i;
            pat.bytes.push_back(0);
            pat.mask.push_back(false);
        }
        else {
            const int hi = hex_val(text[i]);
            if (hi < 0 || i + 1 >= text.size()) return std::nullopt;
            const int lo = hex_val(text[i + 1]);
            if (lo < 0) return std::nullopt;
            pat.bytes.push_back(static_cast<std::uint8_t>((hi << 4) | lo));
            pat.mask.push_back(true);
            i += 2;
        }
    }

    if (pat.bytes.empty()) return std::nullopt;
    return pat;
}

std::optional<MEM::ModuleRange> MEM::GetModuleRange(const wchar_t* name)
{
    const HMODULE mod = GetModuleHandleW(name);
    if (!mod) return std::nullopt;

    const auto base = reinterpret_cast<const std::uint8_t*>(mod);
    const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return std::nullopt;

    const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return std::nullopt;

    return ModuleRange{ base, nt->OptionalHeader.SizeOfImage };
}

void* MEM::GetModuleBaseHandle(const wchar_t* wszModuleName)
{
    const _PEB* pPEB = reinterpret_cast<_PEB*>(__readgsqword(0x60));

    if (wszModuleName == nullptr)
        return pPEB->ImageBaseAddress;

    void* pModuleBase = nullptr;
    for (LIST_ENTRY* pListEntry = pPEB->Ldr->InMemoryOrderModuleList.Flink; pListEntry != &pPEB->Ldr->InMemoryOrderModuleList; pListEntry = pListEntry->Flink)
    {
        const _LDR_DATA_TABLE_ENTRY* pEntry = CONTAINING_RECORD(pListEntry, _LDR_DATA_TABLE_ENTRY, InMemoryOrderLinks);

        if (pEntry->FullDllName.Buffer != nullptr && CRT::StringCompare(wszModuleName, pEntry->BaseDllName.Buffer) == 0)
        {
            pModuleBase = pEntry->DllBase;
            break;
        }
    }


    return pModuleBase;
}

std::uint8_t* MEM::ScanRange(const std::uint8_t* start, std::size_t size, const Pattern& pat)
{
    if (!start || pat.bytes.empty() || size < pat.bytes.size())
        return nullptr;

    const std::size_t n = pat.bytes.size();
    const std::size_t last = size - n;   // 最后一个可能的起始位置
    const std::uint8_t first = pat.bytes[0];

    for (std::size_t i = 0; i <= last; ++i) {
        // 快速跳过：首字节必须匹配（如果首字节是通配则跳过这个优化）
        if (pat.mask[0] && start[i] != first)
            continue;

        std::size_t j = 1;
        for (; j < n; ++j) {
            if (pat.mask[j] && start[i + j] != pat.bytes[j])
                break;
        }
        if (j == n)
            return const_cast<std::uint8_t*>(start + i);
    }
    return nullptr;
}

std::uint8_t* MEM::FindPattern(const wchar_t* module, std::string_view pattern)
{
    const auto pat = ParsePattern(pattern);
    if (!pat) {
        OutputDebugStringA("[FindPattern] invalid pattern\n");
        return nullptr;
    }

    const auto range = GetModuleRange(module);
    if (!range) {
        OutputDebugStringA("[FindPattern] module not found\n");
        return nullptr;
    }

    return ScanRange(range->base, range->size, *pat);
}

void* MEM::GetExportAddress(HMODULE hModule, const char* name)
{
    if (!hModule || !name) return nullptr;

    const auto base = reinterpret_cast<const std::uint8_t*>(hModule);
    const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;

    const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return nullptr;

    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (dir.VirtualAddress == 0 || dir.Size == 0) return nullptr;

    const auto exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(base + dir.VirtualAddress);
    const auto names = reinterpret_cast<const DWORD*>(base + exports->AddressOfNames);
    const auto funcs = reinterpret_cast<const DWORD*>(base + exports->AddressOfFunctions);
    const auto ords = reinterpret_cast<const WORD*>(base + exports->AddressOfNameOrdinals);

    for (DWORD i = 0; i < exports->NumberOfNames; ++i) {
        const char* export_name = reinterpret_cast<const char*>(base + names[i]);
        if (std::strcmp(export_name, name) == 0) {
            const DWORD func_rva = funcs[ords[i]];
            // 转发导出：RVA 落在导出目录范围内，说明是转发字符串
            if (func_rva >= dir.VirtualAddress && func_rva < dir.VirtualAddress + dir.Size)
                return nullptr;  // 或解析转发字符串，这里简化
            return const_cast<std::uint8_t*>(base + func_rva);
        }
    }
    return nullptr;
}

bool MEM::GetSectionInfo(const void* hModuleBase, const char* szSectionName, std::uint8_t** ppSectionStart, std::size_t* pnSectionSize)
{
    const auto pBaseAddress = static_cast<const std::uint8_t*>(hModuleBase);

    const auto pIDH = static_cast<const IMAGE_DOS_HEADER*>(hModuleBase);
    if (pIDH->e_magic != IMAGE_DOS_SIGNATURE)
        return false;

    const auto pINH = reinterpret_cast<const IMAGE_NT_HEADERS*>(pBaseAddress + pIDH->e_lfanew);
    if (pINH->Signature != IMAGE_NT_SIGNATURE)
        return false;

    const IMAGE_SECTION_HEADER* pISH = IMAGE_FIRST_SECTION(pINH);

    // go through all code sections
    for (WORD i = 0U; i < pINH->FileHeader.NumberOfSections; i++, pISH++)
    {
        // @test: use case insensitive comparison instead?
        if (CRT::StringCompareN(szSectionName, reinterpret_cast<const char*>(pISH->Name), IMAGE_SIZEOF_SHORT_NAME) == 0)
        {
            if (ppSectionStart != nullptr)
                *ppSectionStart = const_cast<std::uint8_t*>(pBaseAddress) + pISH->VirtualAddress;

            if (pnSectionSize != nullptr)
                *pnSectionSize = pISH->SizeOfRawData;

            return true;
        }
    }

    return false;
}


std::size_t MEM::PatternToBytes(const char* szPattern, std::uint8_t* pOutByteBuffer, char* szOutMaskBuffer)
{
    std::uint8_t* pCurrentByte = pOutByteBuffer;

    while (*szPattern != '\0')
    {
        // check is a wildcard
        if (*szPattern == '?')
        {
            ++szPattern;
#ifdef CS_PARANOID
            CS_ASSERT(*szPattern == '\0' || *szPattern == ' ' || *szPattern == '?'); 
#endif

            // ignore that
            * pCurrentByte++ = 0U;
            *szOutMaskBuffer++ = '?';
        }
        // check is not space
        else if (*szPattern != ' ')
        {
            // convert two consistent numbers in a row to byte value
            std::uint8_t uByte = static_cast<std::uint8_t>(CRT::CharToHexInt(*szPattern) << 4);

            ++szPattern;
#ifdef CS_PARANOID
            CS_ASSERT(*szPattern != '\0' && *szPattern != '?' && *szPattern != ' '); // we're expect that byte always represented by two numbers in a row
#endif

            uByte |= static_cast<std::uint8_t>(CRT::CharToHexInt(*szPattern));

            *pCurrentByte++ = uByte;
            *szOutMaskBuffer++ = 'x';
        }

        ++szPattern;
    }

    // zero terminate both buffers
    *pCurrentByte = 0U;
    *szOutMaskBuffer = '\0';

    return pCurrentByte - pOutByteBuffer;
}

std::vector<std::uint8_t*> MEM::FindPatternAllOccurrencesEx(const std::uint8_t* pRegionStart, const std::size_t nRegionSize, const std::uint8_t* arrByteBuffer, const std::size_t nByteCount, const char* szByteMask)
{
    std::vector<std::uint8_t*> vecOccurrences = {};
    if (!pRegionStart || !arrByteBuffer || nByteCount == 0 || nByteCount > nRegionSize)
        return vecOccurrences;
    // Advance one byte: skipping a matched prefix can miss overlapping matches.
    for (std::size_t offset = 0; offset <= nRegionSize - nByteCount; ++offset)
    {
        std::size_t i = 0;
        for (; i < nByteCount; ++i)
            if ((!szByteMask || szByteMask[i] != '?') && pRegionStart[offset + i] != arrByteBuffer[i])
                break;
        if (i == nByteCount)
            vecOccurrences.push_back(const_cast<std::uint8_t*>(pRegionStart + offset));
    }

    return vecOccurrences;
}
